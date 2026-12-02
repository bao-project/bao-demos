# Bao Hypervisor Demo Guide

This tutorial provides a step-by-step guide on how to run different demo
configurations of the Bao hypervisor featuring multiple guest operating
systems and targeting several supported platforms. The available demos are:

* [Single-guest Baremetal](demos/baremetal/README.md)
* [Dual-guest Linux+FreeRTOS](demos/linux+freertos/README.md)
* [Dual-guest Linux+Zephyr](demos/linux+zephyr/README.md)
* [Dual-guest Zephyr+Baremetal](demos/zephyr+baremetal/README.md)
* [Dual-guest Nuttx+Baremetal](demos/nuttx+baremetal/README.md)
* [Dual-guest FreeRTOS+Baremetal](demos/freertos+baremetal/README.md)
* [Four-guest VirtIO Demo](demos/virtio/README.md)
* [Dual-guest Linux+Zephyr VirtIO](demos/linux+zephyr-virtio/README.md)
* [Dual-guest Linux+NuttX VirtIO](demos/linux+nuttx-virtio/README.md)
* [Dual-guest Linux+NuttX VirtIO with Bounce Buffers](demos/linux+nuttx-virtio-bounce/README.md)

---

**NOTE**

This tutorial assumes you are running a standard Linux distro (e.g.
Debian) and using bash.

If you have any doubts, questions, feedback, or suggestions regarding
this guide, please raise an issue in GitHub or contact us via
info@bao-project.org.

If you run into any problem while following this guide, we ask you to raise
an issue on Github, but first please make sure you are using the same or
newer/compatible versions of the tools and software listed in
[Appendix III](#Appendix-III) (not all are needed for all target platforms).

---

## -1. Install dependencies

```
sudo apt install build-essential bison flex git libssl-dev ninja-build \
    u-boot-tools pandoc libslirp-dev pkg-config libglib2.0-dev libpixman-1-dev \
    gettext-base curl xterm cmake python3-pip xilinx-bootgen file cpio \
    device-tree-compiler gdisk e2fsprogs unzip rsync bc

pip3 install pykwalify packaging pyelftools
```

## 0. Download and setup the toolchain

Download the latest bare-metal cross-compile toolchain for your target
architecture:

a) For Armv8 Aarch64, use the **aarch64-none-elf-** toolchain.

Download it from the [Arm Developer's website][aarch64-toolchains].

b) For Armv7 or Armv8 Aarch32, use the **arm-none-eabi-** toolchain.

Download it from the [Arm Developer's website][aarch32-toolchains].

c) For RISC-V RV64, use the **riscv64-unknown-elf-** toolchain.

Download it from [Bao's Project RISC-V Toolchain repo][riscv64-toolchain].

d) For RISC-V RV32, use the **riscv32-unknown-elf-** toolchain.

Download it from [Bao's Project RISC-V Toolchain repo][riscv32-toolchain].

e) For RH850, use the **v850-elf-** toolchain.

Download it from [Bao's Project V850 Toolchain repo][v850-toolchain].

f) For Tricore, use the **tricore-elf-** toolchain.

Download it from [Bao Project's Mirror][tricore-toolchain].

Install the toolchain. Then, set the **CROSS_COMPILE** environment variable
with the reference toolchain prefix path:

```
export CROSS_COMPILE=/path/to/toolchain/install/dir/bin/your-toolchain-prefix-
```

For RISC-V, also set:
```
export OPENSBI_CROSS_COMPILE=/path/to/toolchain/install/dir/bin/riscv64-unknown-linux-gnu-
```

## 1. Setup base environment

Clone this repo and cd to it:

```
git clone https://github.com/bao-project/bao-demos
cd bao-demos
```

Depending on your target platform and demo, setup the **PLATFORM** and **DEMO**
environment variables using the IDs in [Appendix I](#Appendix-I). For example,
for a system configuration targeting the ZCU102 board and featuring a
dual-guest Linux+FreeRTOS demo:

```
export PLATFORM=zcu102
export DEMO=linux+freertos
```

Note that not every platform supports every demo. The supported platform/demo
combinations are available in [Appendix II](#Appendix-II).

At this point you have two options:

## A) Use automated make

Just execute:

```
make -j$(nproc)
```

And all the needed source and images will be automatically downloaded and built.
The makefiles will also print some instructions for you to carry out when it is
not possible to automate a given step for some reason (e.g. download behind
authentication wall). It will also print the instructions on how to deploy the
images on your target platform. To quiet instructions pass `NO_INSTRUCTIONS=1`
to make.

---

**WARNING**

The makefiles will automatically accept end-user license agreements (EULAs) on
your behalf for some of the downloaded firmware. If you wish to be prompted
to accept them manually, pass `ALWAYS_ASK=1` to make.

---

If you are targetting an emulator platform like QEMU, after building
you can start it with:

```
make run
```

In this case, if you don't have qemu for the target architecture installed,
it will build it for you.

---

**NOTE**

These makefiles are intended **ONLY to automate** this guide's steps; not to be
used as any kind of build system during development.

---

## B) Follow the step-by-step guide

As an alternative, we provide a step-by-step guide that you can follow to build
all the necessary software and deploy it to your target platform.

### B.1) Setup ARCH manually

Setup the *ARCH* environment variable manually according to
[Appendix I](#Appendix-I). For example, for the ZCU102 platform:

```
export ARCH=aarch64
```

### B.2) Create working directory

Create the working directories where you'll place the source code and
final images:

```
export BAO_DEMOS=$(realpath .)
export BAO_DEMOS_WRKDIR=$BAO_DEMOS/wrkdir
export BAO_DEMOS_WRKDIR_SRC=$BAO_DEMOS_WRKDIR/srcs
export BAO_DEMOS_WRKDIR_BIN=$BAO_DEMOS_WRKDIR/bin
export BAO_DEMOS_WRKDIR_PLAT=$BAO_DEMOS_WRKDIR/imgs/$PLATFORM
export BAO_DEMOS_WRKDIR_IMGS=$BAO_DEMOS_WRKDIR_PLAT/$DEMO
mkdir -p $BAO_DEMOS_WRKDIR
mkdir -p $BAO_DEMOS_WRKDIR_SRC
mkdir -p $BAO_DEMOS_WRKDIR_BIN
mkdir -p $BAO_DEMOS_WRKDIR_IMGS
```

### B.3) Build guests

Build guests according to the target demo:

* [Single Baremetal Guest](demos/baremetal/README.md)
* [Dual-guest Linux+FreeRTOS](demos/linux+freertos/README.md)
* [Dual-Guest Linux+Zephyr](demos/linux+zephyr/README.md)
* [Dual-Guest Zephyr+Baremetal](demos/zephyr+baremetal/README.md)
* [Dual-Guest FreeRTOS+Baremetal](demos/freertos+baremetal/README.md)
* [Dual-Guest Torizon OS+FreeRTOS](demos/torizonos+freertos/README.md)
* [Dual-Guest Nuttx+Baremetal](demos/nuttx+baremetal/README.md)
* [Four-guest VirtIO](demos/virtio/README.md)
* [Dual-Guest Linux+Zephyr VirtIO](demos/linux+zephyr-virtio/README.md)
* [Dual-Guest Linux+NuttX VirtIO](demos/linux+nuttx-virtio/README.md)
* [Dual-Guest Linux+NuttX VirtIO with Bounce Buffers](demos/linux+nuttx-virtio-bounce/README.md)


### B.4) Build Bao

Clone Bao's repo to the working directory:

```
export BAO_DEMOS_BAO=$BAO_DEMOS_WRKDIR_SRC/bao
git clone https://github.com/bao-project/bao-hypervisor $BAO_DEMOS_BAO
(cd $BAO_DEMOS_BAO && git checkout 997ba1dd811f6728ee2694f7876907b5528ded6c)
```

Copy your config to the working directory:

```
mkdir -p $BAO_DEMOS_WRKDIR_IMGS/config
if [ -d "$BAO_DEMOS/demos/$DEMO/configs/$PLATFORM" ]; then
    cp -r "$BAO_DEMOS/demos/$DEMO/configs/$PLATFORM"\
    "$BAO_DEMOS_WRKDIR_IMGS/config/$DEMO"
else
    cp -L "$BAO_DEMOS/demos/$DEMO/configs/$PLATFORM.c"\
        "$BAO_DEMOS_WRKDIR_IMGS/config/$DEMO.c"
fi
```

Build it:

```
make -C $BAO_DEMOS_BAO\
    PLATFORM=$PLATFORM\
    CONFIG_REPO=$BAO_DEMOS_WRKDIR_IMGS/config\
    CONFIG=$DEMO\
    CPPFLAGS=-DBAO_DEMOS_WRKDIR_IMGS=$BAO_DEMOS_WRKDIR_IMGS
```

And copy the resulting binary into the final image directory:

```
cp $BAO_DEMOS_BAO/bin/$PLATFORM/$DEMO/bao.bin\
    $BAO_DEMOS_WRKDIR_IMGS
```

### B.5) Build Firmware and Deploy

Build the firmware and deploy the system according to the target platform:

#### AArch64 platforms:
* [Xilinx ZCU102/4](platforms/zcu104/README.md)
* [NXP i.MX8QM](platforms/imx8qm/README.md)
* [NXP S32G3](platforms/s32g3/README.md)
* [Nvidia TX2](platforms/tx2/README.md)
* [Raspberry 4 Model B](platforms/rpi4/README.md)
* [QEMU virt](platforms/qemu-aarch64-virt/README.md)
* [FVP-A Aarch64](platforms/fvp-a/README.md)
* [FVP-R Aarch64](platforms/fvp-r/README.md)
* [iMX8MP-Verdin](platforms/imx8mp-verdin/README.md)

#### AArch32 platforms:
* [FVP-A Aarch32](platforms/fvp-a-aarch32/README.md)
* [FVP-R Aarch32](platforms/fvp-r-aarch32/README.md)
* [Arm MPS3-AN536](platforms/mps3-an536/README.md)
* [NXP S32Z270](platforms/s32z270/README.md)
* [Semidrive E3650](platforms/e3650/README.md)

#### RISC-V platforms:
* [QEMU 32 virt](platforms/qemu-riscv32-virt/README.md)
* [QEMU 64 virt](platforms/qemu-riscv64-virt/README.md)
* [SpacemiT K3 CoM260 Kit](platforms/k3-com260/README.md)

#### RH850 platforms:
* [RH850 U2A16](platforms/rh850-u2a16/README.md)

#### Tricore platforms:
* [TC4Dx COM](platforms/tc4dx/README.md)
---

## Appendix I

|                     | PLATFORM          | ARCH    |
| ------------------- | ----------------- | ------- |
| Xilinx ZCU102       | zcu102            | aarch64 |
| Xilinx ZCU104       | zcu104            | aarch64 |
| NXP i.MX8QM         | imx8qm            | aarch64 |
| NXP S32G3           | s32g3             | aarch64 |
| Nvidia TX2          | tx2               | aarch64 |
| Raspberry 4 Model B | rpi4              | aarch64 |
| QEMU Aarch64 virt   | qemu-aarch64-virt | aarch64 |
| FVP-A AArch64       | fvp-a             | aarch64 |
| FVP-R AArch64       | fvp-r             | aarch64 |
| FVP-A AArch32       | fvp-a-aarch32     | aarch32 |
| FVP-R AArch32       | fvp-r-aarch32     | aarch32 |
| Arm MPS3-AN536      | mps3-an536        | aarch32 |
| NXP S32Z270         | s32z270           | aarch32 |
| QEMU RV64 virt      | qemu-riscv64-virt | riscv64 |
| QEMU RV32 virt      | qemu-riscv32-virt | riscv32 |
| SpacemiT K3 CoM260  | k3-com260         | riscv64 |
| RH850-U2A16         | rh850-u2a16       | rh850   |
| Infineon TC4Dx COM  | tc4dx             | tricore |
| Semidrive E3650     | e3650             | aarch32 |
| iMX8MP Verdin       | imx8mp-verdin     | aarch64 |

|                  | DEMO             |
| ---------------- | ---------------- |
| Baremetal guest  | baremetal        |
| Linux+FreeRTOS   | linux+freertos   |
| Linux+Zephyr     | linux+zephyr     |
| Zephyr+Baremetal | zephyr+baremetal |
| Nuttx+Baremetal  | nuttx+baremetal  |
| VirtIO           | virtio           |
| Torizon OS+FreeRTOS | torizonos+freertos |
| Linux+Zephyr VirtIO | linux+zephyr-virtio |
| Linux+NuttX VirtIO | linux+nuttx-virtio |
| Linux+NuttX VirtIO with Bounce Buffers | linux+nuttx-virtio-bounce |

## Appendix II

|                   | baremetal | linux+freertos | linux+zephyr | zephyr+baremetal | virtio | torizonos+freertos | freertos+baremetal | nuttx+baremetal | linux+zephyr-virtio | linux+nuttx-virtio | linux+nuttx-virtio-bounce |
| ----------------- | --------- | -------------- | ------------ | ---------------- | ------ | ------------------ | ------------------ | --------------- | ------------------- | ------------------ | ------------------------- |
| zcu102            | x         | x              |              |                  | x      |                    |                    |                 |                     |                    |                           |
| zcu104            | x         | x              |              |                  | x      |                    |                    |                 |                     |                    |                           |
| imx8qm            | x         | x              |              |                  |        |                    |                    |                 |                     |                    |                           |
| s32g3             | x         | x              |              |                  |        |                    |                    |                 |                     |                    |                           |
| tx2               | x         | x              |              |                  |        |                    |                    |                 |                     |                    |                           |
| rpi4              | x         | x              | x            |                  | x      |                    |                    |                 |                     |                    |                           |
| qemu-aarch64-virt | x         | x              | x            |                  | x      |                    |                    |                 | x                   | x                  | x                         |
| fvp-a             | x         | x              | x            | x                |        |                    |                    |                 |                     |                    |                           |
| fvp-a-aarch32     | x         | x              | x            | x                |        |                    |                    |                 |                     |                    |                           |
| fvp-r             | x         | x              | x            | x                |        |                    |                    |                 |                     |                    |                           |
| fvp-r-aarch32     | x         |                |              | x                |        |                    |                    |                 |                     |                    |                           |
| mps3-an536        | x         |                |              | x                |        |                    |                    |                 |                     |                    |                           |
| s32z270           | x         |                |              | x                |        |                    |                    |                 |                     |                    |                           |
| qemu-riscv64-virt | x         | x              | x            | x                | x      |                    |                    |                 | x                   | x                  | x                         |
| qemu-riscv32-virt | x         | x              | x            | x                |        |                    |                    |                 |                     |                    |                           |
| k3-com260         | x         | x              |              |                  |        |                    |                    |                 |                     |                    |                           |
| rh850-u2a16       | x         |                |              |                  |        |                    | x                  |                 |                     |                    |                           |
| tc4dx             | x         |                |              |                  |        |                    |                    |                 |                     |                    |                           |
| e3650             | x         |                |              |                  |        |                    |                    | x               |                     |                    |                           |
| imx8mp-verdin     | x         | x              |              |                  |        | x                  |                    |                 |                     |                    |                           |

---

## Appendix III

| Tool                    | Version |
| ----------------------- | ------- |
| arm-none-eabi-gcc       | 14.2.1  |
| aarch64-none-elf-gcc    | 14.2.1  |
| riscv64-unknown-elf-gcc | 13.2.0  |
| v850-elf-gcc            | 14.2.0  |
| tricore-elf-gcc         | 11.3.1  |
| make                    | 4.3     |
| dtc                     | 1.6.1   |
| gcc                     | 11.4.0  |
| mkimage                 | 2022.01 |
| mkenvimage              | 2022.01 |
| sgdisk                  | 1.0.8   |
| mke2fs                  | 1.46.5  |
| cmake                   | 3.22.1  |
| ninja                   | 1.10.1  |


<!-- Links -->

[aarch64-toolchains]: https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-x86_64-aarch64-none-elf.tar.xz
[aarch32-toolchains]: https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz
[riscv64-toolchain]: https://github.com/bao-project/bao-riscv-toolchain/releases/download/gc891d8dc23e/riscv64-unknown-elf.tar.gz
[riscv32-toolchain]: https://github.com/bao-project/bao-riscv-toolchain/releases/download/gc891d8dc23e/riscv32-unknown-elf.tar.gz
[v850-toolchain]: https://github.com/bao-project/gcc-v850-elf-toolchain/releases/download/v14.2.0/gcc-14.2.0-v850-elf.tar.gz
[tricore-toolchain]: https://github.com/bao-project/bao-tricore-toolchain/releases/download/aurixgcc_09-2025_Linux_x86-x64/aurixgcc_09-2025_Linux_x86-x64.tar.xz

