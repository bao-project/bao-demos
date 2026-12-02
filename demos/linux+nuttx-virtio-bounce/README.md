# Linux+NuttX VirtIO Demo with Bounce Buffers

**Local proof of concept, not meant to be merged as it is.**

A variant of the
[Linux+NuttX VirtIO demo](../linux+nuttx-virtio/README.md), on
`qemu-riscv64-virt` and `qemu-aarch64-virt`, where NuttX no longer shares its
heap with the Linux backend: its image and all of its RAM live in the VM's
private memory, and only a 64 KiB region holding the virtqueues and the VirtIO
buffers is shared. It is the NuttX counterpart of the Linux+Zephyr VirtIO demo
with bounce buffers.

The application is the one of the Linux+NuttX VirtIO demo, unchanged.
What differs:

- NuttX is the `bao/virtio-bounce` branch of the
  [Bao fork of NuttX](https://github.com/bao-project/nuttx) (commit
  `ac650a0529ec`, with apps `9451ceeef8d4`): the snapshot of `master` and the
  fixes of the other demo, with two more changes on top. The first is a
  restricted memory pool for the VirtIO MMIO transport
  (`CONFIG_DRIVERS_VIRTIO_MMIO_POOL`, `virtio_mmio_pool_create()`,
  `virtio_register_mmio_device_pool()`), built on the hooks `master` gives a
  transport to provide the allocator of the drivers and bounce their buffers
  (`map`/`unmap`). The second is a virtio-net driver that maps its packets;
- the board code (`guests/nuttx/boards/$PLATFORM`) registers each device with
  a pool made of its shared region, and the configuration (`nuttx/configs`)
  places the RAM in the private region and caps the virtqueues at 64
  descriptors so they fit;
- the Bao configuration and the Linux device tree shrink the shared memory from
  16 MiB to 64 KiB. On `qemu-aarch64-virt` it sits at 0x40200000, between the
  image and the RAM of NuttX, because NuttX `master` only maps the memory from
  0x40000000 to the end of its RAM.

The demo also gives NuttX a VirtIO network device, backed in Linux by a TAP
interface that the backend bridges with its own network interface: NuttX is at
the static address **192.168.42.16** and answers `ping 192.168.42.16` from the
backend VM. As in the [VirtIO demo](../virtio/README.md), each Remote I/O
device has its own shared memory region (Bao maps a region along with its
device, so two devices of a VM cannot name the same one): the network device
has a 1 MiB region and the board code gives it a pool of its own.

A third device, a VirtIO block device with a 256 KiB region and pool, is
backed by a 1 MiB disk image the backend creates when it starts
(`/tmp/bao-virtio-blk.img`). NuttX prints the message in its first sector on
the UART console and answers in the second one, which shows in the backend VM
with `dd if=/tmp/bao-virtio-blk.img bs=512 skip=1 count=1 | tr -d '\000'`.

The virtio-serial driver allocates its buffers from the transport, so the
console only exercises the allocator of the pool. The network and block
devices exercise the bounce path: the virtio-blk driver already maps its
buffers for the device, and the virtio-net driver needs one more change to
NuttX, on top of the ones above, to map its packets.

Build and run it as the Linux+NuttX VirtIO demo:

```
make PLATFORM=qemu-riscv64-virt DEMO=linux+nuttx-virtio-bounce
make PLATFORM=qemu-riscv64-virt DEMO=linux+nuttx-virtio-bounce run
```
