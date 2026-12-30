# Raspberry Pi 5 Model B

The Raspberry Pi 5 follows the same Bao demo model as the Raspberry Pi 4:
select a platform and a demo, run `make`, deploy `bao.bin`, and observe the
guest assigned to the UART. The hardware boot path is different. Raspberry Pi
5 firmware loads TF-A as `armstub`, and TF-A enters Bao directly at EL2, so no
U-Boot or firmware repository is required.

The following demos are available:

| Demo | UART guest | Network guests |
| --- | --- | --- |
| `baremetal` | Bare-metal test on four vCPUs | None |
| `linux+freertos` | FreeRTOS on one vCPU | Linux at `192.168.42.15` |
| `linux+zephyr` | Zephyr on two vCPUs | Linux at `192.168.42.15` |
| `virtio` | FreeRTOS VirtIO-console frontend | Backend Linux at `.15`, frontend Linux VMs at `.16` and `.17` |

The Linux guests own the RP1 PCIe and Ethernet path. FreeRTOS or Zephyr owns
UART10 on the dedicated debug connector. This matches the Raspberry Pi 4 demo
policy: the real-time guest uses serial while Linux is accessed through SSH.

## 1. Prerequisites

Install the normal Bao demo dependencies, an AArch64 bare-metal toolchain,
Device Tree Compiler, CMake, Ninja, and the ext4 tools used by the VirtIO demo.
For example, on Ubuntu:

```sh
sudo apt install build-essential cmake device-tree-compiler e2fsprogs \
    git ninja-build pandoc python3-serial
```

Use a 64-bit AArch64 bare-metal GCC toolchain. From the `bao-demos` directory:

```sh
export PLATFORM=rpi5
export CROSS_COMPILE="$HOME/toolchains/arm-gnu-toolchain-14.2.rel1-x86_64-aarch64-none-elf/bin/aarch64-none-elf-"
```

The platform defaults to a 4 GiB board. Select the installed capacity before
building if it is different:

```sh
export RPI5_MEM_GB=4       # valid examples: 1, 2, 4, 8, or 16
```

By default, the build downloads the Bao version selected by the demos. To test
the adjacent Bao source tree instead:

```sh
export BAO_SRC="$(realpath ../bao-hypervisor)"
```

## 2. Build a demo

Set `DEMO` and run the same automatic build used by other platforms:

```sh
export DEMO=baremetal       # or linux+freertos, linux+zephyr, virtio
make -j"$(nproc)"
```

The deployable image is written to:

```text
wrkdir/imgs/rpi5/<demo>/bao.bin
```

The initial build downloads and compiles all required guest sources and can
take a while. The `virtio` build also builds the Bao drivers and VirtIO device
model, creates both ext4 test images, and installs the backend configuration in
the Linux initramfs. It does not require `sudo` or loop mounts.

To rebuild one demo after changing its configuration:

```sh
make clean
make -j"$(nproc)"
```

## 3. Prepare the SD card

Create a FAT32 boot partition and mount it. Confirm the device and mount point
before copying anything. Set the mount point explicitly; for example:

```sh
export BAO_DEMOS_SDCARD=/media/$USER/boot
```

Copy the direct-boot files:

```sh
cp wrkdir/imgs/rpi5/config.txt "$BAO_DEMOS_SDCARD/"
cp wrkdir/imgs/rpi5/bl31.bin "$BAO_DEMOS_SDCARD/"
cp "wrkdir/imgs/rpi5/$DEMO/bao.bin" "$BAO_DEMOS_SDCARD/"
sync
udisksctl unmount -b /dev/<sd-boot-partition>
```

When changing demos, only `bao.bin` normally needs to be replaced. Keep its
name exactly `bao.bin` on the boot partition.

## 4. Connect the debug UART

Connect the Raspberry Pi Debug Probe `U` port to the Pi 5 three-pin `UART`
debug connector, located between the micro-HDMI connectors, with the supplied
JST-SH cable. Do not use the GPIO-header UART for these demos.

Find the stable serial-device name:

```sh
ls -l /dev/serial/by-id/
```

Open it at 115200 baud, 8 data bits, no parity, and one stop bit. For example:

```sh
python3 -m serial.tools.miniterm /dev/serial/by-id/<debug-probe-uart> 115200
```

Insert the SD card and power the board through USB-C. A normal boot prints the
firmware log, TF-A banner, and Bao banner before the selected guest starts.

## 5. Configure the host Ethernet profile

The Linux guests use static addresses in `192.168.42.0/24`. Create a dedicated
NetworkManager profile instead of changing an existing wired profile. First
boot a Linux-containing demo and connect the Pi directly to the host, then find
the interface:

```sh
nmcli device status
```

Create the profile once, replacing `<host-interface>` with a real name such as
`enxd43a650b4b11`:

```sh
sudo nmcli connection add type ethernet \
    con-name bao-demos ifname <host-interface> \
    ipv4.method manual ipv4.addresses 192.168.42.1/24 \
    ipv4.never-default yes ipv6.method disabled \
    connection.autoconnect yes
sudo nmcli connection up bao-demos
```

This adds a separate profile and does not overwrite other wired profiles. To
remove it later:

```sh
sudo nmcli connection delete bao-demos
```

The Buildroot login is user `root`, password `root`.

## 6. Test `baremetal`

Build and deploy:

```sh
export DEMO=baremetal
make -j"$(nproc)"
```

Expected UART output includes:

```text
Bao bare-metal test guest
cpu 0 up
cpu 1 up
cpu 2 up
cpu 3 up
cpu0: timer_handler
cpu1: ipi_handler
cpu2: ipi_handler
cpu3: ipi_handler
```

Type a character in the terminal. The UART RX interrupt test should print a
`uart_rx_handler` line.

## 7. Test `linux+freertos`

Build and deploy:

```sh
export DEMO=linux+freertos
make -j"$(nproc)"
```

FreeRTOS prints its banner and periodic tasks on UART. Linux is intentionally
headless. Once the Ethernet link is up:

```sh
ping 192.168.42.15
ssh root@192.168.42.15
```

Inside Linux, test both IPC directions:

```sh
echo "hello from Linux" > /dev/baoipc0
cat /dev/baoipc0
```

The first command is printed by FreeRTOS over UART. Typing a character on UART
updates the message returned by the second command.

## 8. Test `linux+zephyr`

Build and deploy:

```sh
export DEMO=linux+zephyr
make -j"$(nproc)"
```

Zephyr prints its banner and threads on UART. Connect to Linux and test IPC in
the same way as the FreeRTOS demo:

```sh
ssh root@192.168.42.15
echo "hello from Linux" > /dev/baoipc0
cat /dev/baoipc0
```

Typing a character in the serial terminal exercises Zephyr's UART interrupt
and updates its shared-memory message.

## 9. Test `virtio`

Build and deploy:

```sh
export DEMO=virtio
make -j"$(nproc)"
```

Four guests are started:

| Guest | CPU | Address | Purpose |
| --- | ---: | --- | --- |
| Linux backend | 0 | `192.168.42.15` | RP1 Ethernet and VirtIO backends |
| FreeRTOS | 1 | UART | VirtIO console frontend |
| Linux frontend 1 | 2 | `192.168.42.16` | VirtIO network and block |
| Linux frontend 2 | 3 | `192.168.42.17` | VirtIO network and block |

FreeRTOS initially prints `Initializing virtio console ...`. It waits there
until backend Linux has loaded `bao-iodispatcher` and started the device model;
this short pause is expected. It then prints `virtio console initialized`.

Verify the backend first:

```sh
ping 192.168.42.15
ssh root@192.168.42.15
ip address show bao-br0
ps | grep bao-virtio-dm
cat /etc/bao-vm1.log
cat /etc/bao-vm2.log
cat /etc/bao-vm3.log
```

The FreeRTOS task messages transported by the VirtIO console appear in
`/etc/bao-vm1.log`. Then test the two frontend networks from the host:

```sh
ping 192.168.42.16
ping 192.168.42.17
ssh root@192.168.42.16
ssh root@192.168.42.17
```

On each frontend, test its VirtIO block device:

```sh
mkdir -p /mnt/virtio
mount /dev/vda /mnt/virtio
cat /mnt/virtio/hello.txt
umount /mnt/virtio
```

Frontend 1 prints `Hello from VM1`; frontend 2 prints `Hello from VM2`.

## 10. Assigning interrupts to guests

Bao configurations take GIC interrupt IDs, while device trees use SPI numbers:
the ID is the SPI number plus 32. UART10, for example, is `GIC_SPI 121` in
`bcm2712.dtsi` and interrupt 153 in the configuration files.

Bao assigns each physical shared interrupt listed in `.devs` to a single VM and
stops at boot if two VMs request the same one. Assign only what a guest uses.
Private interrupts (IDs below 32, such as the timer) can be listed by every VM.
IPC and remote I/O interrupts are virtual and do not consume physical IDs.

RP1 peripherals signal interrupts through MSI-X vectors, which the MIP0
controller turns into interrupt IDs: vector `n` is ID `160 + n`. The Linux
guests own only vector 6 (Ethernet, ID 166) and the PCIe root port INTA (ID
261). Linux still allocates all 61 RP1 vectors, but those not assigned by Bao
stay disabled in the physical GIC. To enable another RP1 peripheral in Linux,
add its vector to the PCIe device in the demo configuration.

## 11. Troubleshooting

If the UART stops after the TF-A banner, confirm that the SD card contains the
`bao.bin` produced for the currently selected demo. Also verify the local Bao
tree contains `src/platform/rpi5/platform.mk` when `BAO_SRC` is set.

If TF-A is readable but Bao output is garbled, rebuild Bao from a clean demo
build. UART10 remains at the 44 MHz clock configured by TF-A during direct
boot, so an older RPi5 Bao worktree with a different UART divisor is not
compatible:

```sh
make clean
make -j"$(nproc)"
```

If Ethernet has no link LEDs, confirm that the selected demo contains Linux,
wait for Linux to finish probing PCIe/RP1, and inspect the backend or Linux
kernel log over SSH once reachable. The bare-metal demo does not assign RP1 or
Ethernet to a guest and therefore does not bring the link up.

The build may emit `unit_address_vs_reg` warnings for the `rp1_nexus` and
`mdio` nodes. Their names intentionally match the upstream Raspberry Pi device
tree; in particular, the RP1 PCI driver searches for `rp1_nexus` by name.

If Linux boots but Ethernet does not pass traffic, check that the ID of its RP1
vector is assigned in the demo configuration. `/proc/interrupts` lists `eth0`
by its RP1 vector (`rp1_irq_chip` 6), not by its GIC interrupt ID.

If `.15` is reachable but the VirtIO frontends are not, inspect
`/etc/bao-vm*.log`, `ip link show`, and `ip address show bao-br0` in the backend.
The bridge must contain `eth0`, `tap0`, and `tap1`.

If the firmware does not load `bl31.bin` or `bao.bin`, update the Raspberry Pi
bootloader EEPROM with the supported Raspberry Pi recovery/update procedure.

<!--- instruction#1 -->
## Deploy and run

Copy the RPi5 direct-boot artifacts to a mounted FAT32 boot partition:

```sh
cp $BAO_DEMOS_WRKDIR_PLAT/config.txt $BAO_DEMOS_SDCARD
cp $BAO_DEMOS_WRKDIR_PLAT/bl31.bin $BAO_DEMOS_SDCARD
cp $BAO_DEMOS_WRKDIR_IMGS/bao.bin $BAO_DEMOS_SDCARD
sync
umount $BAO_DEMOS_SDCARD
```

Connect the Raspberry Pi Debug Probe to the dedicated three-pin debug UART and
open it at 115200 baud. Linux-containing demos use the static address
`192.168.42.15`; configure the host Ethernet interface as `192.168.42.1/24`.
The complete build, deployment, and per-demo tests are documented in
`platforms/rpi5/README.md`.

<!--- instruction#end -->
