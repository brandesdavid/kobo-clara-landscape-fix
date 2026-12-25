# Kobo Clara landscape fix

Fixes landscape mode on the Kobo Clara BW, where touches land on the opposite
side of the screen (rotated by 180 degrees).

This is the problem described in
[NickelMenu issue #164](https://github.com/pgaskin/NickelMenu/issues/164).

## Tested on

| Device | Firmware | Status |
|---|---|---|
| Kobo Clara BW (model ID ending in `395`) | 4.46.23852 | works on a real device |
| Kobo Clara Colour | 4.46.23852 | has the same bug in the firmware, **not tested on a real device** |

On other Kobo models the fix does nothing, because it checks the model first.

**Use at your own risk.** The risk should be small: no Kobo files are changed, the
fix is only applied in memory at startup, and it does nothing if the firmware
doesn't look as expected. It also has the same failsafe as NickelMenu, which
removes it if the Kobo crashes while starting. Still, there is no warranty.

## Install

You need something that turns the screen, for example
[NickelMenu](https://pgaskin.net/NickelMenu/).

1. Download `KoboRoot.tgz` from the
   [latest release](https://github.com/brandesdavid/kobo-clara-landscape-fix/releases/latest).
   Don't unpack it. Safari may do this by itself, so use another browser if you
   end up with a `.tar` file or a folder.
2. Connect the Kobo and copy the file into the hidden `.kobo` folder.
   (macOS: press <kbd>Cmd</kbd>+<kbd>Shift</kbd>+<kbd>.</kbd> in Finder to show
   hidden folders.)
3. Eject the Kobo and unplug it. It installs the file and restarts. Leave it on for
   at least 30 seconds after that, or the failsafe may remove the fix again.

To rotate the screen from the menu inside a book, add these lines to a NickelMenu
config file, such as `.adds/nm/config`:

```
menu_item :reader :Rotate Portrait/Landscape :nickel_orientation :swap
menu_item :reader :Flip 180° :nickel_orientation :invert
menu_item :reader :Portrait (Reset) :nickel_orientation :portrait
```

If nothing happens when you rotate, you may also need `ForceAllowLandscape=true`
under `[DeveloperSettings]` in `.kobo/Kobo/Kobo eReader.conf`. It wasn't needed on
the tested device.

## Uninstall

Create an empty file named `claralandscapefix_uninstall` in the `.adds` folder and
restart the Kobo.

## What goes wrong

The touch input is fine, the picture is upside down. `libkobo.so` has a table for
each model that maps the screen orientation to a framebuffer rotation:

| Orientation | Condor (correct) | Clara BW/Colour | Clara with this fix |
|---|---|---|---|
| Portrait | 1 | 3 | 3 |
| Landscape | 2 | 2 | **0** |
| Inverted portrait | 3 | 1 | 1 |
| Inverted landscape | 0 | 0 | **2** |

Each step is a turn by 90 degrees. The Clara starts at 3 instead of 1, but its two
landscape values were not adjusted, so both are off by 180 degrees. Qt rotates the
touch input the same way on every model, so picture and touch don't match.

The fix swaps the two landscape values. If a later firmware corrects the table, the
fix notices this and does nothing.

## Build

With Docker and [NickelTC](https://github.com/pgaskin/NickelTC):

```sh
git clone --recursive https://github.com/brandesdavid/kobo-clara-landscape-fix.git
cd kobo-clara-landscape-fix
docker run --rm --platform linux/amd64 -v "$PWD:$PWD" -w "$PWD" \
  -u "$(id -u):$(id -g)" -e HOME=/tmp --entrypoint=make \
  ghcr.io/pgaskin/nickeltc:1.0 VERSION="$(git describe --tags --always)" \
  clean all koboroot
```

This creates `KoboRoot.tgz`.

## Credits

Built with [NickelHook](https://github.com/pgaskin/NickelHook) by Patrick Gaskin
(MIT). Not affiliated with Rakuten Kobo.
