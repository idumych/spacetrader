# SpaceTrader — builds on Haiku, VitruvianOS (V\OS, a BeOS-like OS based on Linux) and Linux
# with Cosmoe
# from the same sources. Generic beos-app-platforms template: fill in SRCS, the extra
# LIBS, and the test target; keep the platform branches as they are.
#
#   make          -> ./SpaceTrader
#   make test     -> host-side unit tests (any OS, no BeAPI needed)
#   make install  -> copies the app to your apps folder
#
# Contract the packaging scripts rely on:
#   - `make` leaves the binary at ./$(NAME) and the compiled resources at
#     obj/$(NAME).rsrc (V\OS, Haiku) or obj/$(NAME).rsrc.o (Cosmoe);
#   - CXXFLAGS/LDFLAGS from the command line ADD to ours (override +=);
#   - COSMOE_ROOT selects the Cosmoe install;
#   - HAIKU_CROSS=1 (with tools/haiku-cross's env.sh sourced) cross-compiles for
#     Renku OS x86_64 or arm64.

NAME     := SpaceTrader
RDEF     := SpaceTrader.rdef
CXX      ?= g++
CXXFLAGS ?= -O2 -g
override CXXFLAGS += -std=c++17 -Wall -Wno-multichar
UNAME    := $(shell uname -s)
COSMOE_ROOT ?= /usr

# All .cpp files, with their directories. Header dirs go in INCLUDES.
SRCS     := $(wildcard src/haiku/*.cpp)
INCLUDES := src/haiku src/core src/core/palm
# The game itself: Space Trader 1.2.2's C code on a small Palm OS shim
CORE_SRCS := $(addprefix src/core/,Global.c Math.c Money.c Fuel.c Skill.c ShipPrice.c \
             Bank.c Shipyard.c BuyShipEvent.c Cargo.c Encounter.c Traveler.c \
             SystemInfoEvent.c SpecialEvent.c QuestEvent.c CmdrStatusEvent.c ShipEvent.c \
             OtherEvent.c Merchant.c Draw.c \
             PalmShim.c Resources.c)
CC       ?= gcc
CFLAGS   ?= -O2 -g
# The original's own style (char subscripts, 16-bit seeds) is kept as it is
override CFLAGS += -std=gnu99 -fno-builtin -Isrc/core/palm -Isrc/core -Wall \
             -Wno-unused -Wno-pointer-sign -Wno-char-subscripts -Wno-dangling-else \
             -Wno-misleading-indentation -Wno-overflow -Werror=implicit-function-declaration
# Libraries beyond the BeAPI (same on every platform), e.g. -lsqlite3 -lcrypto.
# An app that uses B_TRANSLATE needs -llocalestub (Haiku and Hokku both ship it).
APP_LIBS :=
# Files the .rdef imports (icons, PNG resources), so changing one rebuilds
RSRC_DEPS := icon.rdef

# Header dirs for V\OS builds only, e.g. src/vos with a copy of V\OS's private
# AboutWindow.h (references/vitruvianos.md § About window). V\OS builds define APP_VOS.
VOS_INCLUDES := src/vos

override CXXFLAGS += $(addprefix -I,$(INCLUDES))

ifneq ($(HAIKU_CROSS),)
  # Renku OS x86_64 or arm64, cross-compiled on Linux: . <work>/env.sh from
  # tools/haiku-cross/make-sysroot.sh, then make HAIKU_CROSS=1
  PLATFORM     := Haiku
  # (and tools/haiku-arm64/build-deps.sh's static libraries, if the app needs any)
  override CXXFLAGS += $(HAIKU_CROSS_CFLAGS) -I$(HAIKU_ARM64)/deps/include
  override CFLAGS   += $(HAIKU_CROSS_CFLAGS)
  override LDFLAGS  += $(HAIKU_CROSS_LDFLAGS) -L$(HAIKU_ARM64)/deps/lib
  LIBS         := -lbe -ltracker -ltranslation -lnetwork $(APP_LIBS)
  RESOURCES     = rc -o obj/$(NAME).rsrc $(RDEF) && xres -o $@ obj/$(NAME).rsrc
else ifeq ($(UNAME),Haiku)
  PLATFORM     := Haiku
  LIBS         := -lbe -ltracker -ltranslation -lnetwork $(APP_LIBS)
  INSTALL_DIR  := $(shell finddir B_USER_NONPACKAGED_DIRECTORY)/apps
  RESOURCES     = rc -o obj/$(NAME).rsrc $(RDEF) && xres -o $@ obj/$(NAME).rsrc
else
  ifeq ($(shell pkg-config --exists vos 2>/dev/null && echo yes),yes)
    # VitruvianOS 0.7 with vos-dev (pkg-config), or tools/vos-sdk's env.sh
    PLATFORM    := VitruvianOS
    override CXXFLAGS += $(shell pkg-config --cflags vos) -fPIC -DAPP_VOS \
                   -I$(shell pkg-config --variable=includedir vos)/os/be_apps/Tracker \
                   $(addprefix -I,$(VOS_INCLUDES))
    LIBS        := $(shell pkg-config --libs vos) -ltracker -ltranslation $(APP_LIBS)
  else ifneq ($(wildcard $(COSMOE_ROOT)/include/os/app/Application.h),)
    # Plain Linux with Cosmoe (the BeAPI as a library on X11/Wayland)
    PLATFORM    := Cosmoe
    # Haiku's compiler also searches os/add-ons/graphics (Accelerant.h)
    COSMOE_DIRS := config os os/add-ons/graphics os/app os/game os/interface \
                   os/kernel os/locale \
                   os/media os/net os/storage os/support os/translation \
                   os/be_apps/Tracker private/interface private/shared \
                   private/support posix
    override CXXFLAGS += -I$(COSMOE_ROOT)/include \
                   $(addprefix -I$(COSMOE_ROOT)/include/,$(COSMOE_DIRS)) \
                   -DAPP_COSMOE -fPIC
    # libbe finds Cosmoe's add-ons and data next to itself, so the AppImage
    # (bin/App + lib/) works wherever it is mounted.
    COSMOE_RPATH ?= $$ORIGIN/../lib
    # --export-dynamic, as Haiku links apps: archived objects (replicants)
    # are instantiated by looking up Class::Instantiate() in the app.
    LIBS        := -L$(COSMOE_ROOT)/lib -lbe -ltracker $(APP_LIBS) \
                   -Wl,-rpath,'$(COSMOE_RPATH)' -Wl,--export-dynamic
    INSTALL_DIR := $(HOME)/.local/bin
    # Cosmoe reads resources from a .cosmoe_rsrc section linked into the app
    EXTRA_OBJS  := obj/$(NAME).rsrc.o
    RESOURCES    = true
  else
    PLATFORM    := none
  endif
  ifeq ($(PLATFORM),VitruvianOS)
    INSTALL_DIR := $(or $(shell finddir B_USER_NONPACKAGED_DIRECTORY 2>/dev/null),$(HOME)/config/non-packaged)/apps
    # V\OS keeps the signature both as resources and as attributes; the
    # host-built xres/resattr need absolute paths.
    RESOURCES    = rc -o $(CURDIR)/obj/$(NAME).rsrc $(CURDIR)/$(RDEF) \
                   && xres -o $(CURDIR)/$@ $(CURDIR)/obj/$(NAME).rsrc \
                   && resattr -O -o $(CURDIR)/$@ $(CURDIR)/obj/$(NAME).rsrc
  endif
endif

OBJS := $(patsubst %.cpp,obj/%.o,$(SRCS)) $(patsubst %.c,obj/%.o,$(CORE_SRCS))

all: check-platform $(NAME)

check-platform:
ifeq ($(PLATFORM),none)
	@echo "$(NAME) needs Haiku, VitruvianOS, or Linux with Cosmoe."
	@echo "V\OS: pkg-config vos (vos-dev, or tools/vos-sdk's env.sh)."
	@echo "Linux: Cosmoe installed under COSMOE_ROOT=$(COSMOE_ROOT)."
	@false
endif

obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Header dependencies, so editing a header rebuilds what includes it
-include $(OBJS:.o=.d)

obj/$(NAME).rsrc.o: $(RDEF) $(RSRC_DEPS)
	@mkdir -p obj
	LD_LIBRARY_PATH=$(COSMOE_ROOT)/lib $(COSMOE_ROOT)/bin/rc -o obj/$(NAME).rsrc $(RDEF)
	cd obj && ld -r -b binary $(NAME).rsrc -o $(NAME).rsrc.o
	objcopy --rename-section .data=.cosmoe_rsrc \
		--add-section .note.GNU-stack=/dev/null \
		--set-section-flags .note.GNU-stack=noload,readonly obj/$(NAME).rsrc.o

$(NAME): $(OBJS) $(EXTRA_OBJS) $(RDEF) $(RSRC_DEPS)
	@mkdir -p obj
	$(CXX) $(LDFLAGS) $(OBJS) $(EXTRA_OBJS) -o $@ $(LIBS)
	$(RESOURCES)
	@if [ -z "$(HAIKU_CROSS)" ] && command -v mimeset >/dev/null 2>&1; then mimeset -f $@; fi

deb: all
	sh packaging/build-deb.sh

hpkg:
	sh packaging/build-hpkg.sh

# Host-side tests: only portable code, no Haiku headers. The bot plays
# random games against the core under the address and UB sanitizers.
SANITIZE := -fsanitize=address,undefined -fno-sanitize-recover=undefined
ifeq ($(UNAME),Haiku)
  # Renku's libasan doesn't load (no dl_iterate_phdr), so build-hpkg.sh runs it plain
  SANITIZE :=
endif
obj/test/bot: tests/bot.c $(CORE_SRCS) $(wildcard src/core/*.h)
	@mkdir -p obj/test
	$(CC) $(CFLAGS) -O1 $(SANITIZE) tests/bot.c $(CORE_SRCS) -o $@

obj/test/make-save: tests/make-save.c $(CORE_SRCS) $(wildcard src/core/*.h)
	@mkdir -p obj/test
	$(CC) $(CFLAGS) tests/make-save.c $(CORE_SRCS) -o $@

test: obj/test/bot
	obj/test/bot 200 1000 1
	obj/test/bot 200 1000 2

install: all
	mkdir -p "$(INSTALL_DIR)"
	cp $(NAME) "$(INSTALL_DIR)/"
	@if command -v mimeset >/dev/null 2>&1; then mimeset -f "$(INSTALL_DIR)/$(NAME)"; fi

clean:
	rm -rf obj $(NAME)

.PHONY: all check-platform test install clean deb hpkg
