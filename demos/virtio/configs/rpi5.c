#include <config.h>

VM_IMAGE(linux_backend_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux_backend.bin))
VM_IMAGE(freertos_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/freertos.bin))
VM_IMAGE(linux_frontend1_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux_frontend1.bin))
VM_IMAGE(linux_frontend2_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux_frontend2.bin))

#define RPI5_GICD       0x08000000
#define RPI5_GICC       0x08010000
#define LINUX_SIZE      0x0c000000
#define FREERTOS_SIZE   0x04000000
#define SHMEM_SIZE      0x01000000

struct config config = {
    CONFIG_HEADER

    .shmemlist_size = 5,
    .shmemlist = (struct shmem[]) {
        [0] = { .size = SHMEM_SIZE },
        [1] = { .size = SHMEM_SIZE },
        [2] = { .size = SHMEM_SIZE },
        [3] = { .size = SHMEM_SIZE },
        [4] = { .size = SHMEM_SIZE },
    },

    .vmlist_size = 4,
    .vmlist = (struct vm_config[]) {
        {
            /* Linux backend: physical Ethernet and all three VirtIO DMs. */
            .image = {
                .base_addr = 0x10000000,
                .load_addr = VM_IMAGE_OFFSET(linux_backend_image),
                .size = VM_IMAGE_SIZE(linux_backend_image),
            },
            .entry = 0x10000000,
            .cpu_affinity = 0x1,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x10000000,
                        .size = LINUX_SIZE,
                        .place_phys = true,
                        .phys = 0x10000000,
                    },
                },

                .remio_dev_num = 5,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 40,
                        .shmem = {
                            .base = 0xd0000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 0,
                        },
                    },
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 41,
                        .shmem = {
                            .base = 0xd1000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 1,
                        },
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 42,
                        .shmem = {
                            .base = 0xd2000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 2,
                        },
                    },
                    {
                        .bind_key = 3,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 43,
                        .shmem = {
                            .base = 0xd3000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 3,
                        },
                    },
                    {
                        .bind_key = 4,
                        .type = REMIO_DEV_BACKEND,
                        .interrupt = 44,
                        .shmem = {
                            .base = 0xd4000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 4,
                        },
                    },
                },

                .dev_num = 6,
                .devs = (struct vm_dev_region[]) {
                    {
                        /* BCM2712 PCIe2 root complex used by RP1. */
                        .pa = 0x1000120000,
                        .va = 0x1000120000,
                        .size = 0x10000,
                        /*
                         * GIC interrupt IDs (device tree SPI number + 32). Only the
                         * interrupts Linux takes from RP1 are assigned:
                         *  - 166: MIP0 MSI-X vector 6 (SPI 128 + 6), RP1 Ethernet;
                         *  - 261: PCIe2 INTA (SPI 229), root port PME/AER.
                         * RP1 vector n is ID 160 + n: add the vector of any other
                         * RP1 peripheral enabled in the Linux device tree.
                         */
                        .interrupt_num = 2,
                        .interrupts = (irqid_t[]) { 166, 261 },
                    },
                    {
                        .pa = 0x1000130000,
                        .va = 0x1000130000,
                        .size = 0x1000,
                    },
                    {
                        .pa = 0x107c119000,
                        .va = 0x107c119000,
                        .size = 0x1000,
                    },
                    {
                        .pa = 0x107d504000,
                        .va = 0x107d504000,
                        .size = 0x1000,
                    },
                    {
                        .pa = 0x1f00000000,
                        .va = 0x1f00000000,
                        .size = 0x00800000,
                    },
                    {
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },
                .arch = {
                    .gic = {
                        .gicd_addr = RPI5_GICD,
                        .gicc_addr = RPI5_GICC,
                    },
                },
            },
        },
        {
            /* FreeRTOS VirtIO-console frontend on the debug UART. */
            .image = {
                .base_addr = 0x200000,
                .load_addr = VM_IMAGE_OFFSET(freertos_image),
                .size = VM_IMAGE_SIZE(freertos_image),
            },
            .entry = 0x200000,
            .cpu_affinity = 0x2,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x200000,
                        .size = FREERTOS_SIZE,
                        .place_phys = true,
                        .phys = 0x34000000,
                    },
                },
                .remio_dev_num = 1,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 0,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0x0a003e00,
                        .interrupt = 52,
                        .shmem = {
                            .base = 0xd0000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 0,
                        },
                    },
                },
                .dev_num = 2,
                .devs = (struct vm_dev_region[]) {
                    {
                        .pa = 0x107d001000,
                        .va = 0x09000000,
                        .size = 0x1000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 153 },
                    },
                    {
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },
                .arch = {
                    .gic = {
                        .gicd_addr = RPI5_GICD,
                        .gicc_addr = RPI5_GICC,
                    },
                },
            },
        },
        {
            /* Linux VirtIO network/block frontend 1. */
            .image = {
                .base_addr = 0x20000000,
                .load_addr = VM_IMAGE_OFFSET(linux_frontend1_image),
                .size = VM_IMAGE_SIZE(linux_frontend1_image),
            },
            .entry = 0x20000000,
            .cpu_affinity = 0x4,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x20000000,
                        .size = LINUX_SIZE,
                        .place_phys = true,
                        .phys = 0x1c000000,
                    },
                },
                .remio_dev_num = 2,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 1,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0x0a003e00,
                        .interrupt = 79,
                        .shmem = {
                            .base = 0xd1000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 1,
                        },
                    },
                    {
                        .bind_key = 2,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0x0a003c00,
                        .interrupt = 78,
                        .shmem = {
                            .base = 0xd2000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 2,
                        },
                    },
                },
                .dev_num = 1,
                .devs = (struct vm_dev_region[]) {
                    {
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },
                .arch = {
                    .gic = {
                        .gicd_addr = RPI5_GICD,
                        .gicc_addr = RPI5_GICC,
                    },
                },
            },
        },
        {
            /* Linux VirtIO network/block frontend 2. */
            .image = {
                .base_addr = 0x20000000,
                .load_addr = VM_IMAGE_OFFSET(linux_frontend2_image),
                .size = VM_IMAGE_SIZE(linux_frontend2_image),
            },
            .entry = 0x20000000,
            .cpu_affinity = 0x8,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x20000000,
                        .size = LINUX_SIZE,
                        .place_phys = true,
                        .phys = 0x28000000,
                    },
                },
                .remio_dev_num = 2,
                .remio_devs = (struct remio_dev[]) {
                    {
                        .bind_key = 3,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0x0a003e00,
                        .interrupt = 79,
                        .shmem = {
                            .base = 0xd3000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 3,
                        },
                    },
                    {
                        .bind_key = 4,
                        .type = REMIO_DEV_FRONTEND,
                        .size = 0x200,
                        .va = 0x0a003c00,
                        .interrupt = 78,
                        .shmem = {
                            .base = 0xd4000000,
                            .size = SHMEM_SIZE,
                            .shmem_id = 4,
                        },
                    },
                },
                .dev_num = 1,
                .devs = (struct vm_dev_region[]) {
                    {
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },
                .arch = {
                    .gic = {
                        .gicd_addr = RPI5_GICD,
                        .gicc_addr = RPI5_GICC,
                    },
                },
            },
        },
    },
};
