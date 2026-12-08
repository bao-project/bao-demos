## Bao Target Platforms

Bao currently supports a number of Armv8 platforms using the Aarch64 ISA, as
well as RISC-V using RV64:

#### AArch64 platforms:
* [Xilinx ZCU102/4](zcu104/README.md)
* [NXP i.MX8QM](imx8qm/README.md)
* [NXP S32G3](s32g3/README.md)
* [Nvidia TX2](tx2/README.md)
* [Raspberry 4 Model B](rpi4/README.md)
* [QEMU virt](qemu-aarch64-virt/README.md)
* [FVP-A Aarch64](fvp-a/README.md)
* [FVP-R Aarch64](fvp-r/README.md)

#### AArch32 platforms:
* [FVP-A Aarch32](fvp-a-aarch32/README.md)
* [FVP-R Aarch32](fvp-r-aarch32/README.md)

#### RISC-V platforms:
* [QEMU virt](qemu-riscv64-virt/README.md)

#### RH850 platforms:
* [RH850 U2A16](rh850-u2a16/README.md)

#### Tricore platforms:
* [TC4Dx COM](platforms/tc4dx/README.md)

#### Manual image loading on AArch64

Use the loading procedure documented for the target platform. If a custom
U-Boot workflow writes the Bao image into RAM using memory-write commands,
make the new instructions visible to instruction fetch before starting it
with `go`. Use the platform's executable-memory cache maintenance
routine to clean the written data and invalidate the instruction cache, with
the required barriers. A matching RAM CRC confirms the bytes read as data.
Use a boot marker to verify that the image executes.
