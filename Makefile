# Keep this list in alphabetical order for ease of reference.
.PHONY:           \
	all           \
	check         \
	clean         \
	configure     \
	distclean     \
	debug         \
	format        \
	meson         \
	purge         \
	release       \
	rom           \
	setup_debug   \
	setup_release \
	skrew         \
	skrewrm       \
	skrewup       \
	target        \
	update

ROM_REVISION ?= 1

SUBPROJ_DIR := subprojects

MESON_VER := 1.12.0
MESON_DIR := $(SUBPROJ_DIR)/meson-$(MESON_VER)

MESON ?= $(MESON_DIR)/meson.py
NINJA ?= ninja
GIT ?= git

BUILD ?= build

UNAME_R := $(shell uname -r)
UNAME_S := $(shell uname -s)
CWD := $(shell pwd)

# Check for Windows-drive access
ifneq (,$(findstring Microsoft,$(UNAME_R)))
  ifneq (,$(filter /mnt/%,$(realpath $(CWD))))
    WSL_ACCESSING_WINDOWS := 0
  else
    WSL_ACCESSING_WINDOWS := 1
  endif
else
  WSL_ACCESSING_WINDOWS := 1
endif

# Set up the compiler toolchain dependency
SKREW_GET := tools/devtools/get_metroskrew.sh
SKREW_VER := 0.1.3
SKREW_DIR := tools/metroskrew

ifneq (,$(findstring Linux,$(UNAME_S)))
  ifeq (0,$(WSL_ACCESSING_WINDOWS))
    NATIVE := native.ini
    CROSS := cross.ini
    SKREW_SYS := windows
    SKREW_EXE := $(SKREW_DIR)/bin/skrewrap.exe
  else
    NATIVE := native.ini
    CROSS := cross_unix.ini
    SKREW_SYS := linux
    SKREW_EXE := $(SKREW_DIR)/bin/skrewrap
  endif
else
  ifneq (,$(findstring Darwin,$(UNAME_S)))
    NATIVE := native_macos.ini
    CROSS := cross_unix.ini
    SKREW_SYS := wine
    SKREW_EXE := $(SKREW_DIR)/bin/skrewrap
  else
    ifneq (,$(findstring BSD, $(UNAME_S)))
      NATIVE := native.ini
      CROSS := cross_unix.ini
      SKREW_SYS := linux
      SKREW_EXE := $(SKREW_DIR)/bin/skrewrap
    else
      NATIVE := native.ini
      CROSS := cross.ini
      SKREW_SYS := windows
      SKREW_EXE := $(SKREW_DIR)/bin/skrewrap.exe
    endif
  endif
endif

export NINJA_STATUS := [%p %f/%t] 

PYTHON ?= python3
LSF_IN := platinum.us/main.lsf.in
LSFGEN := tools/scripts/lsfgen.py
LSFGEN_OUT := platinum.us/main.lsf src/meson.build

# Modders can delete the `check` dependency here after their first build.
all: release check

.NOTPARALLEL: release
release: setup_release rom

.NOTPARALLEL: debug
debug: setup_debug rom
	$(NINJA) -C $(BUILD) debug.nef overlay.map

check: rom
	$(MESON) test -C $(BUILD)

rom: $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) pokeplatinum.us.nds

format: $(BUILD)/build.ninja
	$(NINJA) -C $(BUILD) clang-format

target: $(BUILD)/build.ninja
	$(MESON) compile -C $(BUILD) $(MESON_TARGET)

clean: $(BUILD)/build.ninja
	$(MESON) compile -C $(BUILD) --clean
	rm -rf $(BUILD)/res

distclean:
	rm -rf $(BUILD)

purge: distclean
	rm -rf $(SKREW_DIR)
	! test -f $(MESON) || $(MESON) subprojects purge --confirm
	rm -rf $(MESON_DIR)

update: meson skrewup
	$(MESON) subprojects update || true

setup_release: $(BUILD)/build.ninja
	$(MESON) configure $(BUILD) -Dgdb_debugging=false -Dlogging_enabled=false

setup_debug: $(BUILD)/build.ninja
	$(MESON) configure $(BUILD) -Dgdb_debugging=true -Dlogging_enabled=true

configure: $(BUILD)/build.ninja

$(BUILD)/build.ninja: | $(BUILD) $(SKREW_EXE) meson $(LSFGEN_OUT)
	$(MESON) setup \
		-Drevision=$(ROM_REVISION) $(PROFILE_OPTIONS) \
		--wrap-mode=nopromote \
		--native-file=meson/$(NATIVE) \
		--cross-file=meson/$(CROSS) \
		-- $(BUILD)

# macOS's default Make does not support grouped targets, so we have to generate
# a stamp file as a stand-in.
$(LSFGEN_OUT): $(BUILD)/lsfgen.stamp ;

$(BUILD)/lsfgen.stamp: $(LSF_IN) $(LSFGEN) | $(BUILD)
	$(PYTHON) $(LSFGEN) $(LSF_IN) --prefix-dir main.nef.p/ \
		--dest-lsf platinum.us/main.lsf \
		--dest-c src/meson.build
	@touch $@

$(BUILD):
	mkdir -p -- $(BUILD)

meson: $(MESON)

$(MESON):
	$(GIT) clone --depth=1 -b $(MESON_VER) https://github.com/mesonbuild/meson $(@D)

skrew: $(SKREW_EXE)

skrewrm:
	rm -rf $(SKREW_DIR)

skrewup: skrewrm skrew

$(SKREW_EXE):
	SKREW_SYS=$(SKREW_SYS) SKREW_VER=$(SKREW_VER) SKREW_DIR=$(SKREW_DIR) $(SKREW_GET)

.PHONY: cfru cfru-unbound extra-enhanced check-first-battle check-poketools
cfru:
	$(MAKE) BUILD=build-cfru PROFILE_OPTIONS="-Dcfru=true -Dcfru_followers=true" rom

cfru-unbound:
	$(MAKE) BUILD=build-cfru-unbound PROFILE_OPTIONS="-Dcfru=true -Dcfru_unbound=true -Dcfru_followers=true" rom

extra-enhanced:
	$(MAKE) BUILD=build-extra-enhanced PROFILE_OPTIONS="-Dcfru=true -Dcfru_followers=true -Dextra-enhanced=true" rom

check-first-battle: check cfru cfru-unbound extra-enhanced
	$(PYTHON) tools/cfru/test_starter_abilities.py $(BUILD)
	$(PYTHON) tools/cfru/test_battle_music.py $(BUILD)
	@set -e; for profile in build-cfru build-cfru-unbound build-extra-enhanced; do \
		echo "Checking the first rival battle in $$profile"; \
		$(PYTHON) tools/cfru/test_rival_intro.py $$profile $(BUILD); \
		$(PYTHON) tools/cfru/test_starter_abilities.py $$profile; \
		$(PYTHON) tools/cfru/test_battle_music.py $$profile; \
	done

check-poketools: cfru cfru-unbound extra-enhanced
	$(CC) -std=c99 -O2 -Wall -Wextra -Werror backport/creator/test_editor.c -o build-extra-enhanced/creator-input-test
	build-extra-enhanced/creator-input-test
	@set -e; for profile in build-cfru build-cfru-unbound build-extra-enhanced; do \
		echo "Checking Pokémon Creator, Storage and Battle Shop in $$profile"; \
		$(PYTHON) backport/creator/test_backend.py $$profile; \
		$(PYTHON) tools/cfru/test_creator_portraits.py $$profile; \
		$(PYTHON) tools/cfru/test_storage_menu.py $$profile; \
		$(PYTHON) tools/cfru/test_battle_shop.py $$profile; \
	done

.PHONY: check-animations
check-animations: cfru cfru-unbound extra-enhanced
	@set -e; for profile in build-cfru build-cfru-unbound build-extra-enhanced; do \
		echo "Checking expanded move animations in $$profile"; \
		$(PYTHON) tools/cfru/test_bulk_animations.py $$profile; \
		$(PYTHON) tools/cfru/test_animation_motion.py $$profile; \
	done
