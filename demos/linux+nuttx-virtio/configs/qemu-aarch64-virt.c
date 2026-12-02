#include <config.h>

VM_IMAGE(linux_backend_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux_backend.bin))
VM_IMAGE(nuttx_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/nuttx.bin))

struct config config = {

    CONFIG_HEADER

    /* Shared memory used by the Remote I/O (VirtIO) devices. The first
     * region holds the heap of NuttX, so the buffers of every device are in
     * it. Bao maps one region along with each device and two devices of a VM
     * cannot name the same one, so the network and block devices name
     * placeholder regions: their backends reach the first region through the
     * device tree of the backend VM */
    .shmemlist_size = 3,
    .shmemlist = (struct shmem[]) {
        [0] = { .size = 0x01000000, },
        [1] = { .size = 0x00001000, },
        [2] = { .size = 0x00001000, },
    },

    .vmlist_size = 2,
    .vmlist = (struct vm_config[]) {
        {
            /* Linux: VirtIO backend */
            .image = {
                .base_addr = 0x80000000,
                .load_addr = VM_IMAGE_OFFSET(linux_backend_image),
                .size = VM_IMAGE_SIZE(linux_backend_image)
            },

            .entry = 0x80000000,
            .cpu_affinity = 0x1,

            .platform = {
                .cpu_num = 1,

                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x80000000,
                        .size = 0x40000000,
                        .place_phys = true,
                        .phys = 0x80000000,
                    },
                },

                .remio_dev_num = 3,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 40,
                        .shmem = {
                            .base = 0x44000000,
                            .size = 0x01000000,
                            .shmem_id = 0,
                        }
                    },
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 41,
                        .shmem = {
                            .base = 0x45000000,
                            .size = 0x00001000,
                            .shmem_id = 1,
                        }
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 42,
                        .shmem = {
                            .base = 0x45001000,
                            .size = 0x00001000,
                            .shmem_id = 2,
                        }
                    },
                },

                .dev_num = 2,
                .devs =  (struct vm_dev_region[])
                {
                    {
                        /* QEMU virtio-mmio devices (network and console) */
                        .pa = 0xa003000,
                        .va = 0xa003000,
                        .size = 0x1000,
                        .interrupt_num = 8,
                        .interrupts = (irqid_t[]) {72, 73, 74, 75, 76, 77, 78, 79}
                    },
                    {
                        /* Arch timer interrupt */
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {27}
                    }
                },

                .arch = {
                    .gic = {
                        .gicd_addr = 0x8000000,
                        .gicr_addr = 0x80A0000,
                    }
                }
            },
        },
        {
            /* NuttX: VirtIO console frontend */
            .image = {
                .base_addr = 0x40000000,
                .load_addr = VM_IMAGE_OFFSET(nuttx_image),
                .size = VM_IMAGE_SIZE(nuttx_image)
            },

            .entry = 0x40000000,
            .cpu_affinity = 0x2,

            .platform = {
                .cpu_num = 1,

                /*
                 * NuttX's image (code and data) lives in this private
                 * region. Its bss, stacks and heap, from which the
                 * virtqueues and the console buffers are allocated, are
                 * placed in the shared memory region below, so the backend
                 * can access the VirtIO buffers. Both are in the RAM range
                 * NuttX maps on this platform (128 MiB from 0x40000000).
                 */
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x40000000,
                        .size = 0x00200000,
                    }
                },

                .remio_dev_num = 3,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003e00,
                        .interrupt = 52,
                        .shmem = {
                            .base = 0x44000000,
                            .size = 0x01000000,
                            .shmem_id = 0,
                        }
                    },
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003c00,
                        .interrupt = 51,
                        .shmem = {
                            .base = 0x45000000,
                            .size = 0x00001000,
                            .shmem_id = 1,
                        }
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0xa003a00,
                        .interrupt = 50,
                        .shmem = {
                            .base = 0x45001000,
                            .size = 0x00001000,
                            .shmem_id = 2,
                        }
                    },
                },

                .dev_num = 2,
                .devs =  (struct vm_dev_region[]) {
                    {
                        /* UART (PL011) */
                        .pa = 0x9000000,
                        .va = 0x9000000,
                        .size = 0x10000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {33}
                    },
                    {
                        /* Arch timer interrupt */
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {27}
                    }
                },

                .arch = {
                    .gic = {
                        .gicd_addr = 0x8000000,
                        .gicr_addr = 0x80A0000,
                    }
                }
            },
        },
    },
};
