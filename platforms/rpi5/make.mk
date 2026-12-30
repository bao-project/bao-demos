ARCH:=aarch64

# RP1 Ethernet support landed upstream after v6.15. Keep this platform pinned
# to the first release used to validate the complete PCIe/RP1 path.
linux_version:=v6.18

# Use the Bao branch with the Raspberry Pi 5 port until it is in a release.
ifndef BAO_SRC_DEFINED
bao_version:=plat/rpi5
bao_src:=$(wrkdir_src)/bao-plat-rpi5
endif

atf_repo:=https://github.com/TrustedFirmware-A/trusted-firmware-a.git
atf_version:=v2.15.0
atf_image:=$(wrkdir_plat_imgs)/bl31.bin
atf_plat:=rpi5
include $(bao_demos)/platforms/atf.mk
$(eval $(call build-atf, $(atf_image), $(atf_plat)))

rpi5_config:=$(wrkdir_plat_imgs)/config.txt
$(rpi5_config): $(bao_demos)/platforms/$(PLATFORM)/config.txt
	cp $< $@

instructions:=$(bao_demos)/platforms/$(PLATFORM)/README.md

platform: $(bao_image) $(atf_image) $(rpi5_config)
	$(call print-instructions, $(instructions), 1, true)
