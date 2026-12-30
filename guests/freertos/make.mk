freertos_repo:=https://github.com/bao-project/freertos-over-bao.git
freertos_branch:=demo

ifeq ($(PLATFORM),rpi5)
freertos_src:=$(wrkdir_src)/freertos-rpi5-port-v2
freertos_revision:=a4787e224ac20ab2fc4601d1a7f6bbe7ada84b9b
freertos_runtime_patch:=$(bao_demos)/guests/baremetal/patches/rpi5.patch
else
freertos_src:=$(wrkdir_src)/freertos
endif

$(freertos_src):
	git clone --recursive --shallow-submodules --branch $(freertos_branch) \
		$(freertos_repo) $(freertos_src)
ifeq ($(PLATFORM),rpi5)
	git -C $@ checkout --detach $(freertos_revision)
	git -C $@ submodule update --init --recursive
	git -C $@/src/baremetal-runtime apply --check $(freertos_runtime_patch)
	git -C $@/src/baremetal-runtime apply $(freertos_runtime_patch)
endif

freertos_build_dir:=$(wrkdir_demo_imgs)/freertos-build
freertos_build_inputs:=$(wildcard $(demo_dir)/freertos-app/*) \
	$(demo_dir)/make.mk $(bao_demos)/guests/freertos/make.mk

define build-freertos
$(strip $1): $(freertos_src) $(freertos_build_inputs)
		$(MAKE) -C $(freertos_src) PLATFORM=$(PLATFORM) \
			BUILD_DIR=$(freertos_build_dir) clean
		$(MAKE) -C $(freertos_src) PLATFORM=$(PLATFORM) \
			BUILD_DIR=$(freertos_build_dir) $(strip $2)
		cp $(freertos_build_dir)/freertos.bin $$@
endef
