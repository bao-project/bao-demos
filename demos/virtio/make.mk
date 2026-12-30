virtio_backend_overlay:=$(wrkdir_demo_imgs)/backend-overlay
linux_extra_overlay:=$(virtio_backend_overlay)

include $(bao_demos)/guests/linux/make.mk
include $(bao_demos)/guests/freertos/make.mk

linux_frontend1_image=$(wrkdir_demo_imgs)/linux_frontend1.bin
linux_frontend2_image=$(wrkdir_demo_imgs)/linux_frontend2.bin

linux_frontend1_dts=$(bao_demos)/demos/$(DEMO)/devicetrees/$(PLATFORM)/linux-frontend1.dts
linux_frontend2_dts=$(bao_demos)/demos/$(DEMO)/devicetrees/$(PLATFORM)/linux-frontend2.dts

export PATH:=$(BAO_DEMOS_BUILDROOT)/output/host/bin/:${PATH}

$(eval $(call build-linux, $(linux_frontend1_image), $(linux_frontend1_dts)))
$(eval $(call build-linux, $(linux_frontend2_image), $(linux_frontend2_dts)))

freertos_image:=$(wrkdir_demo_imgs)/freertos.bin
make_args:=APP_SRC_DIR=$(bao_demos)/demos/virtio/freertos-app
ifeq ($(PLATFORM),rpi5)
# The RPi5 runtime is linked at PLAT_MEM_BASE (0x200000), matching the VM
# image base and entry in configs/rpi5.c. STD_ADDR_SPACE would relink it at
# zero; after the guest enables its MMU, execution at 0x200000 aborts.
make_args+=SHMEM_BASE=0xD0000000 SHMEM_SIZE=0x1000000
else
make_args+=STD_ADDR_SPACE=y SHMEM_BASE=0xD0000000 SHMEM_SIZE=0x1000000
endif

DEMO_FILE := $(bao_demos)/demos/virtio/freertos-app/demo.c

$(eval $(call build-freertos, $(freertos_image), $(make_args)))

export BAO_DEMOS_BUILDROOT_POST_BUILD_SCRIPT=$(bao_demos)/demos/$(DEMO)/setup/post-build.sh
export BAO_DEMOS_PLATFORM=$(PLATFORM)

bao_virtio_setup_files:=$(bao_demos)/demos/$(DEMO)/setup
bao_virtio_frontend1_image:=$(wrkdir_demo_imgs)/ext4_frontend_vm1_image.img
bao_virtio_frontend2_image:=$(wrkdir_demo_imgs)/ext4_frontend_vm2_image.img
bao_virtio_frontend1_root:=$(wrkdir_demo_imgs)/ext4_frontend_vm1-root
bao_virtio_frontend2_root:=$(wrkdir_demo_imgs)/ext4_frontend_vm2-root
bao_virtio_setup_sources:=$(wildcard $(bao_virtio_setup_files)/*.sh \
	$(bao_virtio_setup_files)/*.yaml)
bao_virtio_prepared:=$(virtio_backend_overlay)/.prepared

export BAO_DEMOS_FRONTEND1_IMG=$(bao_virtio_frontend1_image)
export BAO_DEMOS_FRONTEND2_IMG=$(bao_virtio_frontend2_image)
# Target to prepare Linux frontend disk images & backend overlay
prepare-virtio: $(bao_virtio_prepared)

$(bao_virtio_prepared): $(bao_virtio_setup_sources) \
	$(bao_demos)/demos/virtio/make.mk
	mkdir -p $(bao_virtio_frontend1_root) $(bao_virtio_frontend2_root)
	printf '%s\n' 'Hello from VM1' > $(bao_virtio_frontend1_root)/hello.txt
	printf '%s\n' 'Hello from VM2' > $(bao_virtio_frontend2_root)/hello.txt
	truncate -s 8M $(bao_virtio_frontend1_image)
	truncate -s 8M $(bao_virtio_frontend2_image)
	mkfs.ext4 -q -F -d $(bao_virtio_frontend1_root) $(bao_virtio_frontend1_image)
	mkfs.ext4 -q -F -d $(bao_virtio_frontend2_root) $(bao_virtio_frontend2_image)
	mkdir -p $(virtio_backend_overlay)/etc
	cp $(bao_virtio_frontend1_image) $(bao_virtio_frontend2_image) \
		$(virtio_backend_overlay)/etc
	cp $(bao_virtio_setup_files)/*.sh $(bao_virtio_setup_files)/*.yaml \
		$(virtio_backend_overlay)/etc
	chmod +x $(virtio_backend_overlay)/etc/*.sh
	touch $@
	@echo "VirtIO disk images and backend overlay prepared."

linux_backend_dts=$(bao_demos)/demos/$(DEMO)/devicetrees/$(PLATFORM)/linux-backend.dts
linux_backend_image=$(wrkdir_demo_imgs)/linux_backend.bin

$(buildroot_image): $(bao_virtio_prepared)
$(linux_backend_image): $(bao_virtio_prepared)

$(eval $(call build-linux, $(linux_backend_image), $(linux_backend_dts)))

guest_images:=prepare-virtio $(linux_frontend1_image) $(linux_frontend2_image) $(freertos_image) $(linux_backend_image)

.PHONY: prepare-virtio
