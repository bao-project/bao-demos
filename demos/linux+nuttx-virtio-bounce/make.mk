# NuttX's VirtIO MMIO transport assumes the device can access all memory. This
# demo builds the bao/virtio-bounce branch of the Bao fork of NuttX: the
# snapshot of NuttX master and the fixes of the linux+nuttx-virtio demo, with
# two more changes on top, the restricted memory pool this demo is about (a
# VirtIO MMIO device takes its virtqueues and buffers from the memory shared
# with the backend, and bounces the other buffers through it) and a virtio-net
# driver that maps its packets.
nuttx_repo:=https://github.com/bao-project/nuttx.git
nuttx_version:=ac650a0529eca05b5c2b74091a53a8be79c19b75
nuttx_src:=$(wrkdir_src)/nuttx-bao-virtio-bounce
nuttx_apps_version:=9451ceeef8d4c0de205170cfb437c9eafc4b26f8
nuttx_apps_src:=$(wrkdir_src)/nuttx-apps-virtio

# The application is the one of the linux+nuttx-virtio demo, unchanged. Only
# the configuration is specific to this demo.
nuttx_board_config:=$(bao_demos)/demos/$(DEMO)/nuttx/configs/$(PLATFORM)
nuttx_external_apps:=$(bao_demos)/demos/linux+nuttx-virtio/nuttx/app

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
