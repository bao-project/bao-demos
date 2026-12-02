#include <config.h>

VM_IMAGE(linux_backend_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux_backend.bin))
VM_IMAGE(nuttx_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/nuttx.bin))

struct config config = {

    CONFIG_HEADER

    /* Shared memory used by the Remote I/O (VirtIO) devices, one region per
     * device as each one is mapped along with its device: they only hold the
     * virtqueues and the bounce buffers, so 64 KiB is plenty for the console,
     * 1 MiB for the network device and its packets, and 256 KiB for the block
     * device */
    .shmemlist_size = 3,
    .shmemlist = (struct shmem[]) {
        [0] = { .size = 0x00010000, },
        [1] = { .size = 0x00100000, },
        [2] = { .size = 0x00040000, },
    },

    .vmlist_size = 2,
    .vmlist = (struct vm_config[]) {
        {
            /* Linux: VirtIO backend */
            .image = {
                .base_addr = 0x90200000,
                .load_addr = VM_IMAGE_OFFSET(linux_backend_image),
                .size = VM_IMAGE_SIZE(linux_backend_image)
            },

            .entry = 0x90200000,
            .cpu_affinity = 0x1,

            .platform = {
                .cpu_num = 1,

                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x90000000,
                        .size = 0x40000000,
                        .place_phys = true,
                        .phys = 0x90000000,
                    },
                },

                .remio_dev_num = 3,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 36,
                        .shmem = {
                            .base = 0xD0000000,
                            .size = 0x00010000,
                            .shmem_id = 0,
                        }
                    },
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 37,
                        .shmem = {
                            .base = 0xD1000000,
                            .size = 0x00100000,
                            .shmem_id = 1,
                        }
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 38,
                        .shmem = {
                            .base = 0xD2000000,
                            .size = 0x00040000,
                            .shmem_id = 2,
                        }
                    },
                },

                .dev_num = 1,
                .devs =  (struct vm_dev_region[])
                {
                    {
                        /* QEMU virtio-mmio devices (network and console) */
                        .pa = 0x10001000,
                        .va = 0x10001000,
                        .size = 0x8000,
                        .interrupt_num = 8,
                        .interrupts = (irqid_t[]) {1, 2, 3, 4, 5, 6, 7, 8}
                    },
                },

                .arch = {
                    .irqc.aia = {
                        .aplic.base = 0xD000000,
                        .imsic.base = 0x28000000,
                    }
                }
            },
        },
        {
            /* NuttX: VirtIO console frontend */
            .image = {
                .base_addr = 0x80000000,
                .load_addr = VM_IMAGE_OFFSET(nuttx_image),
                .size = VM_IMAGE_SIZE(nuttx_image)
            },

            .entry = 0x80000000,
            .cpu_affinity = 0x2,

            .platform = {
                .cpu_num = 1,

                /*
                 * NuttX's image and all of its RAM live in this private
                 * region. Only the virtqueues and the VirtIO buffers are
                 * placed in the shared memory region below.
                 */
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x80000000,
                        .size = 0x02000000,
                    }
                },

                .remio_dev_num = 3,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003e00,
                        .interrupt = 8,
                        .shmem = {
                            .base = 0xD0000000,
                            .size = 0x00010000,
                            .shmem_id = 0,
                        }
                    },
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003c00,
                        .interrupt = 9,
                        .shmem = {
                            .base = 0xD1000000,
                            .size = 0x00100000,
                            .shmem_id = 1,
                        }
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003a00,
                        .interrupt = 7,
                        .shmem = {
                            .base = 0xD2000000,
                            .size = 0x00040000,
                            .shmem_id = 2,
                        }
                    },
                },

                .dev_num = 1,
                .devs =  (struct vm_dev_region[]) {
                    {
                        /* UART (ns16550) */
                        .pa = 0x10000000,
                        .va = 0x10000000,
                        .size = 0x1000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {10}
                    },
                },

                .arch = {
                    .irqc.aia = {
                        .aplic.base = 0xD000000,
                        .imsic.base = 0x28000000,
                    }
                }
            },
        },
    },
};
