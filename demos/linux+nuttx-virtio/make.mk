# NuttX's VirtIO MMIO transport and virtio-net driver need fixes to work with
# the Bao VirtIO device model (VIRTIO_F_VERSION_1 and the virtio-net header
# that comes with it). Until they are upstream, the demo builds the
# bao/virtio-fixes branch of the Bao fork of NuttX, which carries them on top
# of a snapshot of NuttX master. The image is configured by this demo's
# defconfig and runs this demo's application.
nuttx_repo:=https://github.com/bao-project/nuttx.git
nuttx_version:=e35ac57c26f0a2aa69192fb256efa779e01d2a0d
nuttx_src:=$(wrkdir_src)/nuttx-bao-virtio-fixes
nuttx_apps_version:=9451ceeef8d4c0de205170cfb437c9eafc4b26f8
nuttx_apps_src:=$(wrkdir_src)/nuttx-apps-virtio
nuttx_board_config:=$(bao_demos)/demos/$(DEMO)/nuttx/configs/$(PLATFORM)
nuttx_external_apps:=$(bao_demos)/demos/$(DEMO)/nuttx/app

# Linux is the VirtIO backend: build the I/O dispatcher driver and the
# VirtIO device model, and add the demo files to the root filesystem.
linux_virtio_backend:=y
buildroot_overlay_extra:=$(bao_demos)/demos/$(DEMO)/overlay

include $(bao_demos)/guests/linux/make.mk
include $(bao_demos)/guests/nuttx/make.mk

linux_backend_image:=$(wrkdir_demo_imgs)/linux_backend.bin
linux_backend_dts:=$(bao_demos)/demos/$(DEMO)/devicetrees/$(PLATFORM)/linux-backend.dts
$(eval $(call build-linux, $(linux_backend_image), $(linux_backend_dts)))

nuttx_image:=$(wrkdir_demo_imgs)/nuttx.bin
$(eval $(call build-nuttx, $(nuttx_image)))

guest_images:=$(linux_backend_image) $(nuttx_image)
