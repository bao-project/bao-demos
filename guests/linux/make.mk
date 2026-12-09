linux_repo?=https://github.com/torvalds/linux.git
linux_version?=v6.15
linux_src:=$(wrkdir_src)/linux-$(linux_version)
linux_cfg_frag:=$(wildcard $(bao_demos)/guests/linux/configs/base.config\
	$(bao_demos)/guests/linux/configs/$(ARCH).config\
	$(bao_demos)/guests/linux/configs/$(PLATFORM).config)

buildroot_repo:=https://github.com/buildroot/buildroot.git
buildroot_version:=2025.05
buildroot_src:=$(wrkdir_src)/buildroot-$(ARCH)-$(linux_version)
buildroot_output:=$(wrkdir)/buildroot/$(ARCH)-$(linux_version)/$(PLATFORM)/$(DEMO)
buildroot_base_defcfg:=$(bao_demos)/guests/linux/buildroot/$(ARCH).config
buildroot_defcfg:=$(buildroot_base_defcfg)
buildroot_external:=$(bao_demos)/guests/linux/buildroot/external
buildroot_overlay:=$(bao_demos)/guests/linux/buildroot/overlay

ifeq ($(DEMO),virtio)
linux_cfg_frag+=$(bao_demos)/guests/linux/configs/virtio.config
buildroot_defcfg:=$(buildroot_output)/bao_defconfig
buildroot_virtio_cfg:=$(bao_demos)/guests/linux/buildroot/virtio.config

$(buildroot_defcfg): $(buildroot_base_defcfg) $(buildroot_virtio_cfg) | $(buildroot_src)
	mkdir -p "$(@D)"
	set -e; \
	config=$$(mktemp "$@.XXXXXX"); \
	trap 'rm -f -- "$$config"' EXIT; \
	CONFIG_=BR2_ KCONFIG_CONFIG="$$config" \
		"$(buildroot_src)/support/kconfig/merge_config.sh" -m "$<" "$(buildroot_virtio_cfg)"; \
	test -s "$$config"; \
	mv -- "$$config" "$@"
endif

linux_patches:=$(wildcard $(bao_demos)/guests/linux/patches/$(linux_version)/*.patch)

$(linux_src):
	git clone --depth 1 --branch $(linux_version) $(linux_repo) $(linux_src)
ifneq ($(strip $(linux_patches)),)
	git -C $(linux_src) apply $(linux_patches)
endif

$(buildroot_src):
	git clone --depth 1 --branch $(buildroot_version) $(buildroot_repo)\
		$(buildroot_src)

buildroot_image:=$(buildroot_output)/images/Image-$(PLATFORM)
export LINUX_OVERRIDE_SRCDIR=$(linux_src) 
export BAO_DEMOS_LINUX_CFG_FRAG=$(linux_cfg_frag)
export BAO_DEMOS_BUILDROOT_OVERLAY:=$(buildroot_overlay)
export BR2_EXTERNAL=$(buildroot_external)

linux $(buildroot_image): $(linux_patches) $(linux_cfg_frag) $(buildroot_defcfg) | $(linux_src) $(buildroot_src) 
	$(MAKE) -C $(buildroot_src) O=$(buildroot_output) defconfig BR2_DEFCONFIG=$(buildroot_defcfg)
	$(MAKE) -C $(buildroot_src) O=$(buildroot_output) linux-reconfigure all
	mv $(buildroot_output)/images/*Image $(buildroot_image)

lloader_dir:=$(bao_demos)/guests/linux/lloader

define build-linux
$(wrkdir_demo_imgs)/$(basename $(notdir $2)).dtb: $(strip $2)
	dtc $$< > $$@
$(strip $1): $(buildroot_image) $(wrkdir_demo_imgs)/$(basename $(notdir $2)).dtb
	$(MAKE) -C $(lloader_dir) ARCH=$(ARCH) IMAGE=$(buildroot_image)\
		DTB=$(wrkdir_demo_imgs)/$(basename $(notdir $2)).dtb TARGET=$$(basename $$@)
endef
