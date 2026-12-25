include NickelHook/NickelHook.mk

override LIBRARY  := libclaralandscapefix.so
override SOURCES  += src/claralandscapefix.cc
override CFLAGS   += -Wall -Wextra -Werror -fvisibility=hidden
override CXXFLAGS += -Wall -Wextra -Werror -Wno-missing-field-initializers -fvisibility=hidden -fvisibility-inlines-hidden

include NickelHook/NickelHook.mk
