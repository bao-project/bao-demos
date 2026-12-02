# Demos may select a different NuttX repository, revision (a tag, a branch or a
# commit) and source directories by defining these variables before including
# this file.
nuttx_src?=$(wrkdir_src)/nuttx
nuttx_repo?=https://github.com/apache/nuttx.git
nuttx_version?=nuttx-12.12.0
nuttx_patches:=$(wildcard $(bao_demos)/guests/nuttx/patches/nuttx/$(nuttx_version)/*.patch)

nuttx_apps_src?=$(wrkdir_src)/apps
nuttx_apps_repo?=https://github.com/apache/nuttx-apps.git
nuttx_apps_version?=nuttx-12.12.0
nuttx_apps_patches:=$(wildcard $(bao_demos)/guests/nuttx/patches/apps/$(nuttx_apps_version)/*.patch)

# We use out-of-tree board configurations from guests/nuttx
nuttx_board_src:=$(bao_demos)/guests/nuttx/boards/$(PLATFORM)
nuttx_kconfig_dir:=$(wrkdir_bin)/nuttx-kconfig
nuttx_kconfig_bin:=$(nuttx_kconfig_dir)/bin
nuttx_kconfig_stamp:=$(nuttx_kconfig_dir)/.installed

nuttx_build_dir:=$(wrkdir_demo_imgs)/nuttx_build
nuttx_board_profile:=bao_guest
# Demos may provide a configuration of their own (a directory holding a
# defconfig) and a directory of applications to build along with the ones in
# the apps repository, by defining these variables before including this file.
nuttx_board_config?=$(nuttx_board_src)/configs/$(nuttx_board_profile)
nuttx_external_apps?=

nuttx_bin:=$(nuttx_build_dir)/nuttx.bin

nuttx_cc_name:=$(CROSS_COMPILE)gcc
nuttx_cxx_name:=$(CROSS_COMPILE)g++
nuttx_cc_path:=$(strip $(shell command -v $(nuttx_cc_name) 2>/dev/null))
nuttx_cxx_path:=$(strip $(shell command -v $(nuttx_cxx_name) 2>/dev/null))
nuttx_toolchain_bindir:=$(patsubst %/,%,$(dir $(nuttx_cc_path)))

ifeq ($(nuttx_cc_path),)
$(error Could not find $(nuttx_cc_name) in PATH. Please install the toolchain or export PATH to include it)
endif

ifeq ($(nuttx_cxx_path),)
$(error Could not find $(nuttx_cxx_name) in PATH. Please install the toolchain or export PATH to include it)
endif

$(nuttx_src):
	git init -q $@
	git -C $@ remote add origin $(nuttx_repo)
	git -C $@ fetch --depth 1 origin $(nuttx_version)
	git -C $@ checkout -q FETCH_HEAD
ifneq ($(strip $(nuttx_patches)),)
	git -C $@ apply $(nuttx_patches)
endif

$(nuttx_apps_src):
	git init -q $@
	git -C $@ remote add origin $(nuttx_apps_repo)
	git -C $@ fetch --depth 1 origin $(nuttx_apps_version)
	git -C $@ checkout -q FETCH_HEAD
ifneq ($(strip $(nuttx_apps_patches)),)
	git -C $@ apply $(nuttx_apps_patches)
endif

$(nuttx_kconfig_stamp):
	python3 -m venv $(nuttx_kconfig_dir)
	$(nuttx_kconfig_bin)/pip install --quiet kconfiglib
	touch $@

# The OpenAMP libraries NuttX fetches for its VirtIO drivers declare a minimum
# CMake version that CMake 4 no longer accepts without this setting.
nuttx_cmake_flags:=-DCMAKE_POLICY_VERSION_MINIMUM=3.5

# The apps build picks up the applications in its "external" directory
ifneq ($(strip $(nuttx_external_apps)),)
define link-nuttx-external-apps
	ln -sfn $(nuttx_external_apps) $(nuttx_apps_src)/external
endef
endif

define configure-nuttx
	$(link-nuttx-external-apps)
	mkdir -p $(nuttx_build_dir)
	env PATH="$(nuttx_kconfig_bin):$(nuttx_toolchain_bindir):$${PATH}" \
		cmake -S $(nuttx_src) -B $(nuttx_build_dir) \
		-DBOARD_CONFIG:STRING="$(nuttx_board_config)" \
		-DCMAKE_C_COMPILER=$(nuttx_cc_path) \
		-DCMAKE_CXX_COMPILER=$(nuttx_cxx_path) \
		-DCMAKE_ASM_COMPILER=$(nuttx_cc_path) \
		-DNUTTX_APPS_DIR=$(nuttx_apps_src) \
		$(nuttx_cmake_flags)
endef

$(nuttx_build_dir): $(nuttx_src) $(nuttx_apps_src) $(nuttx_kconfig_stamp)
	$(call configure-nuttx)

define build-nuttx
$(strip $1): $(nuttx_build_dir)
	env PATH="$(nuttx_kconfig_bin):$(nuttx_toolchain_bindir):$${PATH}" cmake --build $(nuttx_build_dir)
	cp $(nuttx_bin) $$@
endef
