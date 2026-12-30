#include <config.h>

VM_IMAGE(linux_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/linux.bin))
VM_IMAGE(freertos_image, XSTR(BAO_DEMOS_WRKDIR_IMGS/freertos.bin))

struct config config = {
    CONFIG_HEADER

    .shmemlist_size = 1,
    .shmemlist = (struct shmem[]) {
        [0] = { .size = 0x00010000, }
    },

    .vmlist_size = 2,
    .vmlist = (struct vm_config[]) {
        {
            .image = {
                .base_addr = 0x10000000,
                .load_addr = VM_IMAGE_OFFSET(linux_image),
                .size = VM_IMAGE_SIZE(linux_image),
            },
            .entry = 0x10000000,

            .platform = {
                .cpu_num = 3,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x10000000,
                        .size = 0x20000000,
                        .place_phys = true,
                        .phys = 0x10000000,
                    },
                },

                .ipc_num = 1,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0xf0000000,
                        .size = 0x00010000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 52 },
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
                        /* BCM2712 MIP0 MSI-X controller registers. */
                        .pa = 0x1000130000,
                        .va = 0x1000130000,
                        .size = 0x1000,
                    },
                    {
                        /* PCIe2 rescal reset controller. */
                        .pa = 0x107c119000,
                        .va = 0x107c119000,
                        .size = 0x1000,
                    },
                    {
                        /* BCM2712 bridge reset controller. */
                        .pa = 0x107d504000,
                        .va = 0x107d504000,
                        .size = 0x1000,
                    },
                    {
                        /* RP1 BARs and the PCI bridge's 6 MiB allocation window. */
                        .pa = 0x1f00000000,
                        .va = 0x1f00000000,
                        .size = 0x00800000,
                    },
                    {
                        /* Architectural timer interrupt. */
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },

                .arch = {
                    .gic = {
                        .gicd_addr = 0x08000000,
                        .gicc_addr = 0x08010000,
                    },
                },
            },
        },
        {
            .image = {
                .base_addr = 0x200000,
                .load_addr = VM_IMAGE_OFFSET(freertos_image),
                .size = VM_IMAGE_SIZE(freertos_image),
            },
            .entry = 0x200000,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions = (struct vm_mem_region[]) {
                    {
                        .base = 0x200000,
                        .size = 0x04000000,
                    },
                },

                .ipc_num = 1,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0xf0000000,
                        .size = 0x00010000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 52 },
                    },
                },

                .dev_num = 2,
                .devs = (struct vm_dev_region[]) {
                    {
                        /* UART10 on the dedicated debug connector. */
                        .pa = 0x107d001000,
                        .va = 0x09000000,
                        .size = 0x1000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 153 },
                    },
                    {
                        /* Architectural timer interrupt. */
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) { 27 },
                    },
                },

                .arch = {
                    .gic = {
                        .gicd_addr = 0x08000000,
                        .gicc_addr = 0x08010000,
                    },
                },
            },
        },
    },
};
