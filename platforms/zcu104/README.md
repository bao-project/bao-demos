# Xilinx ZCU10X

## 1) Build firmware

The U-Boot bundled with the pre-built Zynq UltraScale+ MPSoC firmware must be
replaced with Bao's patched U-Boot. The patch keeps the CPU at EL2 when the
U-Boot `go` command transfers control to Bao.

Clone U-Boot, apply the platform patch, and build it:

```shell
export BAO_DEMOS_UBOOT="$BAO_DEMOS_WRKDIR_SRC/u-boot-v2025.10"

git clone https://github.com/u-boot/u-boot.git --depth 1 \
    --branch v2025.10 "$BAO_DEMOS_UBOOT"
git -C "$BAO_DEMOS_UBOOT" apply \
    "$BAO_DEMOS/platforms/$PLATFORM/u-boot.patch"

make -C "$BAO_DEMOS_UBOOT" CROSS_COMPILE="$CROSS_COMPILE" \
    xilinx_zynqmp_virt_defconfig
make -C "$BAO_DEMOS_UBOOT" CROSS_COMPILE="$CROSS_COMPILE" \
    -j"$(nproc)"
```

Download the firmware version selected by the platform Makefile and replace
its U-Boot executable with the patched build:

```shell
export BAO_DEMOS_ZCU_FIRMWARE="$BAO_DEMOS_WRKDIR_SRC/zcu-firmware"

git clone https://github.com/Xilinx/soc-prebuilt-firmware.git --depth 1 \
    --branch xilinx_v2023.1 "$BAO_DEMOS_ZCU_FIRMWARE"
cp "$BAO_DEMOS_UBOOT/u-boot.elf" \
    "$BAO_DEMOS_ZCU_FIRMWARE/$PLATFORM-zynqmp/u-boot.elf"
```

Finally, use *bootgen* to build `BOOT.BIN`:

```shell
cd "$BAO_DEMOS_ZCU_FIRMWARE/$PLATFORM-zynqmp"
bootgen -arch zynqmp -image bootgen.bif -w \
    -o "$BAO_DEMOS_WRKDIR_PLAT/BOOT.BIN"
cd "$BAO_DEMOS"
```

<!--- instruction#1 -->
## 2) Setup SD card

After [preparing your sd card](../../platforms/sdcard.md), copy the firmware and 
bao's final image to it:

```
cp $BAO_DEMOS_WRKDIR_PLAT/BOOT.BIN $BAO_DEMOS_SDCARD
cp $BAO_DEMOS_WRKDIR_IMGS/bao.bin $BAO_DEMOS_SDCARD
umount $BAO_DEMOS_SDCARD
```

<!--- instruction#2 -->
## 3) Setup board

First make sure you have the board configured to boot from the SD card. If you 
are not sure how, check the MPSoC Device Configuration section in the board's 
User Guide:

- [ZCU102](https://www.xilinx.com/support/documentation/boards_and_kits/zcu102/ug1182-zcu102-eval-bd.pdf) 
- [ZCU104](https://www.xilinx.com/support/documentation/boards_and_kits/zcu104/ug1267-zcu104-eval-bd.pdf)

Insert the sd card in the board's sd slot and connect to the baord via the 
available micro-USB JTAG/UART port.

Connect to both UARTs available on the zcu (baud 115200). In our setup:

* /dev/ttyUSB1 and /dev/ttyUSB2 for ZCU104
* /dev/ttyUSB0 and /dev/ttyUSB1 for ZCU102

Open a new terminal and connect to it. For example:

```
screen /dev/ttyUSB1 115200
```

Turn on/reset your board.

<!--- instruction#3 -->
## 4) Run u-boot commands

Quickly press any key to skip autoboot. If not possibly press `ctrl-c` until 
you get the u-boot prompt. Then load the bao image, and jump to it:

```
fatload mmc 0 0x200000 bao.bin; go 0x200000
```

You should see the firmware, bao and its guests printing on the UARTs.

At this point, depending on your demo, you might be able connect to one of the 
guests via ssh by connecting to the board's ethernet RJ45 socket.

<!--- instruction#end -->

<!-- Links -->

[firmware-from-scratch]: https://xilinx-wiki.atlassian.net/wiki/spaces/A/pages/18841722/ZCU102+Image+creation+in+OSL+flow
