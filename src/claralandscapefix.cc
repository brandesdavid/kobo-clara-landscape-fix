// ClaraLandscapeFix: corrects the landscape rotation on the Kobo Clara BW/Colour.
//
// In libkobo.so, every MTK device has a table which maps a Qt::ScreenOrientation
// to a framebuffer rotation:
//
//                          Condor/Monza    Spa (Clara BW/Colour)
//     Portrait           -> 1               3
//     Landscape          -> 2               2
//     InvertedPortrait   -> 3               1
//     InvertedLandscape  -> 0               0
//
// The Spa table should be the Condor one rotated by 180 degrees (3, 0, 1, 2), but
// only the portrait entries are. The picture is therefore upside down in landscape,
// while the touch input (which Qt rotates the same way on every device) is right.
//
// We replace the vtable entry with a wrapper which swaps the two landscapes.

#include <cstddef>
#include <cstdint>
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>

#include <NickelHook.h>

#define LIBKOBO "/usr/local/Kobo/platforms/libkobo.so"

// values of Qt::ScreenOrientation
enum { Portrait = 1, Landscape = 2, InvertedPortrait = 4, InvertedLandscape = 8 };

typedef int (*orientation_fn)(void *_this, int orientation);
static orientation_fn orig;

static int fixed(void *_this, int o) {
    if (o == Landscape)              o = InvertedLandscape;
    else if (o == InvertedLandscape) o = Landscape;
    return orig(_this, o);
}

static int clf_init() {
    // the platform plugin is always loaded before any image plugin
    void *lib = dlopen(LIBKOBO, RTLD_LAZY | RTLD_NOLOAD);
    if (!lib) {
        nh_log("libkobo is not loaded, doing nothing");
        return 0;
    }

    void **vtable = reinterpret_cast<void**>(dlsym(lib, "_ZTV28KoboScreenMTKDeviceConfigSpa"));
    void  *fn     = dlsym(lib, "_ZNK28KoboScreenMTKDeviceConfigSpa30screenOrientationToFramebufferEN2Qt17ScreenOrientationE");
    void ***devp  = reinterpret_cast<void***>(dlsym(lib, "_ZN13KoboScreenMTK7_deviceE"));
    if (!vtable || !fn || !devp) {
        nh_log("symbols not found (unsupported firmware), doing nothing");
        return 0;
    }

    // vtable: offset to top, typeinfo, dpi, geometryForOrientation, screenOrientationToFramebuffer, IsColour
    void **dev = *devp, **slot = &vtable[4];
    if (!dev || *dev != &vtable[2]) {
        nh_log("not a Clara BW/Colour, doing nothing");
        return 0;
    }
    if (*slot != fn) {
        nh_log("unexpected vtable layout, doing nothing");
        return 0;
    }

    orientation_fn f = reinterpret_cast<orientation_fn>(fn);
    if (f(dev, Portrait) != 3 || f(dev, Landscape) != 2 || f(dev, InvertedPortrait) != 1 || f(dev, InvertedLandscape) != 0) {
        nh_log("rotation table is not the known broken one (fixed by Kobo?), doing nothing");
        return 0;
    }

    uintptr_t page = reinterpret_cast<uintptr_t>(slot) & ~static_cast<uintptr_t>(sysconf(_SC_PAGESIZE) - 1);
    if (mprotect(reinterpret_cast<void*>(page), sysconf(_SC_PAGESIZE), PROT_READ | PROT_WRITE)) {
        nh_log("could not make the vtable writable, doing nothing");
        return 0;
    }

    orig  = f;
    *slot = reinterpret_cast<void*>(&fixed);
    nh_log("landscape rotation fixed");
    return 0;
}

static struct nh_info ClaraLandscapeFix = {
    .name            = "ClaraLandscapeFix",
    .desc            = "Fixes upside-down landscape on the Clara BW/Colour.",
    .uninstall_flag  = "/mnt/onboard/.adds/claralandscapefix_uninstall",
    .uninstall_xflag = NULL,
    .failsafe_delay  = 3,
};

static struct nh_hook  ClaraLandscapeFixHook[]  = { {0} };
static struct nh_dlsym ClaraLandscapeFixDlsym[] = { {0} };

NickelHook(
    .init  = &clf_init,
    .info  = &ClaraLandscapeFix,
    .hook  = ClaraLandscapeFixHook,
    .dlsym = ClaraLandscapeFixDlsym,
)
