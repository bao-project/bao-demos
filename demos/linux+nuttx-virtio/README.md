# Linux+NuttX VirtIO Demo

This demo features a dual-guest configuration where Linux acts as a VirtIO
backend and NuttX as a VirtIO console frontend, connected through Bao's
Remote I/O infrastructure. It is a NuttX counterpart to the
[Linux+Zephyr VirtIO demo](../linux+zephyr-virtio/README.md),
available on the `qemu-riscv64-virt` and `qemu-aarch64-virt` platforms.

The NuttX guest uses NuttX's own VirtIO MMIO transport and virtio-serial
driver, running as a regular Bao VM: in RISC-V supervisor mode on top of the
SBI implemented by Bao, with the AIA (APLIC and IMSIC) as its interrupt
controller, or at EL1 on Arm. No Bao-specific driver is needed on the NuttX
side.

The VirtIO device is emulated in the Linux backend by the
[Bao VirtIO device model](https://github.com/bao-project/bao-virtio-dm), which
exposes the NuttX VirtIO console as a pseudo-terminal. The NuttX application
(in `nuttx/app`):

- periodically writes messages from two threads to the VirtIO console;
- prints on its UART console every line received from the VirtIO console;
- forwards every character typed on its UART console to the VirtIO console.

NuttX also has a VirtIO network device and a VirtIO block device, driven by
its own virtio-net and virtio-blk drivers:

- the network device is backed in Linux by a TAP interface, which the backend
  bridges with its own network interface, so NuttX sits on the same network at
  the static address **192.168.42.16**;
- the block device is backed by a 1 MiB disk image the backend creates when it
  starts (`/tmp/bao-virtio-blk.img`). Its first sector holds a message, which
  the application prints on the UART console, and the application answers in
  the second sector.

The platform's first UART is assigned to NuttX. The Linux backend is
accessible through QEMU's virtio console (see the platform instructions for
[qemu-riscv64-virt](../../platforms/qemu-riscv64-virt/README.md) and
[qemu-aarch64-virt](../../platforms/qemu-aarch64-virt/README.md)) and via ssh
at the static address **192.168.42.15** (`ssh root@localhost -p 5555` from the
host).

---

**NOTE**

The NuttX VirtIO MMIO transport assumes the device can access any memory the
driver hands it, while the Bao backend can only access the shared memory region
of the Remote I/O device. NuttX allocates the virtqueues and the buffers of the
VirtIO drivers from its heap, so the image is linked in two parts: the
code and the data are loaded in the VM's private memory region, while the bss,
the stacks and the heap are placed in the shared memory region. See
`guests/nuttx/boards/<platform>/scripts/ld.script`,
`nuttx/configs/<platform>/defconfig` and `configs/<platform>.c`.

On `qemu-aarch64-virt` the shared memory region is placed at 0x44000000 in both
VMs, instead of the 0xD0000000 of the other VirtIO demos: NuttX only maps the
memory from 0x40000000 to the end of its RAM on this platform.

Bao maps one shared memory region along with each Remote I/O device, and two
devices of a VM cannot name the same region. Here the buffers of the three
devices are all in the heap of NuttX, the region of the console device, so in
the Bao configuration the network and block devices name small placeholder
regions, and the `bao-io-dispatcher` node of the backend's device tree points
the three devices at the heap region instead. The
[variant with bounce buffers](../linux+nuttx-virtio-bounce/README.md) gives
each device a region of its own.

---

## Build

### NuttX

NuttX needs fixes to work with the Bao VirtIO device model, which QEMU does
not need: the VirtIO MMIO transport must accept `VIRTIO_F_VERSION_1`, and the
virtio-net driver must use the header that comes with that feature. Until they
are upstream, the demo builds the `bao/virtio-fixes` branch of the
[Bao fork of NuttX](https://github.com/bao-project/nuttx), which carries them
on top of a snapshot of NuttX `master`, with the matching snapshot of the apps
repository.

NuttX is a flat build for an in-tree chip (`qemu-rv`, in supervisor mode, on
`qemu-riscv64-virt`; `qemu` on `qemu-aarch64-virt`), with:

- the out-of-tree board in `guests/nuttx/boards/$PLATFORM`, which provides the
  linker script and registers the VirtIO MMIO devices when the application
  asks for it;
- this demo's configuration, in `nuttx/configs/$PLATFORM/defconfig`;
- this demo's application, in `nuttx/app`, which the NuttX apps build picks up
  through its `external` directory.

Follow the instructions in [NuttX](../../guests/nuttx/README.md) with the
following changes. Clone NuttX from the Bao fork and the apps at the matching
revision, instead of the release (there are no patches to apply to these
revisions):

```
export BAO_DEMOS_NUTTX_VRS=e35ac57c26f0a2aa69192fb256efa779e01d2a0d
export BAO_DEMOS_NUTTX_SRC=$BAO_DEMOS_WRKDIR_SRC/nuttx-bao-virtio-fixes
git init $BAO_DEMOS_NUTTX_SRC
git -C $BAO_DEMOS_NUTTX_SRC remote add origin \
    https://github.com/bao-project/nuttx.git
git -C $BAO_DEMOS_NUTTX_SRC fetch --depth 1 origin $BAO_DEMOS_NUTTX_VRS
git -C $BAO_DEMOS_NUTTX_SRC checkout FETCH_HEAD

export BAO_DEMOS_NUTTX_APPS_VRS=9451ceeef8d4c0de205170cfb437c9eafc4b26f8
export BAO_DEMOS_NUTTX_APPS_SRC=$BAO_DEMOS_WRKDIR_SRC/nuttx-apps-virtio
git init $BAO_DEMOS_NUTTX_APPS_SRC
git -C $BAO_DEMOS_NUTTX_APPS_SRC remote add origin \
    https://github.com/apache/nuttx-apps.git
git -C $BAO_DEMOS_NUTTX_APPS_SRC fetch --depth 1 origin $BAO_DEMOS_NUTTX_APPS_VRS
git -C $BAO_DEMOS_NUTTX_APPS_SRC checkout FETCH_HEAD
```

Link the application into the apps tree before configuring, use this demo's
configuration instead of the board's, and tell NuttX where the apps are (they
are no longer in a directory named `apps` next to it):

```
ln -sfn $BAO_DEMOS/demos/linux+nuttx-virtio/nuttx/app \
    $BAO_DEMOS_NUTTX_APPS_SRC/external
export BAO_DEMOS_NUTTX_BOARD_CONFIG=$BAO_DEMOS/demos/linux+nuttx-virtio/nuttx/configs/$PLATFORM
```

In the configuration command, add `-DNUTTX_APPS_DIR=$BAO_DEMOS_NUTTX_APPS_SRC`
and, with CMake 4 or newer, `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`: the OpenAMP
libraries NuttX fetches for its VirtIO drivers declare an older minimum
version.

### Linux

The Linux backend needs the I/O dispatcher kernel module and the Bao VirtIO
device model, which are built as Buildroot packages. Add the following to the
Buildroot defconfig (`guests/linux/buildroot/$ARCH.config`):

```
BR2_PACKAGE_BAO_VIRTIO_DM=y
BR2_PACKAGE_HOST_RUSTC=y
BR2_PACKAGE_HOST_RUST_BIN=y
```

Add the VirtIO kernel configuration fragment to the Linux configuration:

```
export BAO_DEMOS_LINUX_CFG_FRAG="$BAO_DEMOS_LINUX_CFG_FRAG \
    $BAO_DEMOS/guests/linux/configs/virtio.config"
```

And add this demo's root filesystem overlay, which contains the device model
configuration (`/etc/bao-virtio.yaml`) and an init script that sets up
the network and the disk image and launches the backend at boot:

```
export BAO_DEMOS_BUILDROOT_OVERLAY="$BAO_DEMOS/guests/linux/buildroot/overlay \
    $BAO_DEMOS/demos/linux+nuttx-virtio/overlay"
```

Then follow the instructions in [Linux](../../guests/linux/README.md), using
`devicetrees/$PLATFORM/linux-backend.dts` as the device tree and naming the
resulting image `linux_backend.bin`.

### Bao

Follow the general instructions to build Bao.

<!--- instruction#1 -->
## Run

When the Linux backend boots, it loads the I/O dispatcher module and launches
the VirtIO device model. Until then, the NuttX guest waits on the UART console
after printing:

```
Initializing the virtio console (waiting for the backend)...
```

In the Linux backend, check the device model log to find the pseudo-terminal
assigned to the NuttX console:

```
cat /var/log/bao-virtio-dm.log
```

You should see output similar to:

```
virtio-console device id 0 at /dev/pts/0
```

Connect to it with `picocom`:

```
picocom /dev/pts/0
```

The messages sent by the NuttX threads will show up:

```
Thread1: 0
Thread2: 0
Thread1: 1
Thread2: 1
```

Lines typed in `picocom` are printed by NuttX on its UART console, and
characters typed on the NuttX UART console are echoed in `picocom`.

The network interface of NuttX answers from the backend VM:

```
ping 192.168.42.16
```

When it starts, NuttX prints the message it read from the block device:

```
message from the virtio block device: Hello from the disk image of the Linux backend
```

And its answer is in the second sector of the disk image of the backend VM:

```
dd if=/tmp/bao-virtio-blk.img bs=512 skip=1 count=1 2> /dev/null | tr -d '\000'
```

<!--- instruction#end -->
