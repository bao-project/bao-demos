/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Board initialization of a Bao VM on the QEMU RISC-V and AArch64 virt
 * platforms: registers the VirtIO MMIO devices implemented by a backend VM.
 */

#include <nuttx/config.h>

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <syslog.h>

#include <nuttx/arch.h>
#include <nuttx/board.h>
#include <nuttx/virtio/virtio-mmio.h>

/* The interrupt in the Bao configuration, as a NuttX interrupt number */

#ifdef CONFIG_ARCH_RISCV
#  define BAOVM_VIRTIO_IRQ(irq) (RISCV_IRQ_EXT + (irq))
#else
#  define BAOVM_VIRTIO_IRQ(irq) (irq)
#endif

/* The memory shared with the backend of a device, if it has a pool */

#ifdef CONFIG_DRIVERS_VIRTIO_MMIO_POOL
#  define BAOVM_VIRTIO_POOL(dev) CONFIG_BAOVM_VIRTIO_##dev##_POOL_BASE, \
                                 CONFIG_BAOVM_VIRTIO_##dev##_POOL_SIZE
#else
#  define BAOVM_VIRTIO_POOL(dev) 0, 0
#endif

#ifdef CONFIG_BAOVM_VIRTIO_MMIO
static int baovm_virtio_register(uintptr_t base, int irq, uintptr_t pool_base,
                                 size_t pool_size)
{
  int ret;

#ifdef CONFIG_DRIVERS_VIRTIO_MMIO_POOL
  FAR struct virtio_mmio_pool_s *pool;

  /*
   * The backend VM can only access the memory Bao shares with it: the
   * device gets its virtqueues and buffers from a pool made of that region.
   */

  pool = virtio_mmio_pool_create((void *)pool_base, pool_size);
  if (pool == NULL)
    {
      syslog(LOG_ERR, "ERROR: failed to create the VirtIO memory pool\n");
      return -ENOMEM;
    }
#endif

  /*
   * The device registers are emulated by the backend VM: this only returns
   * once the backend has answered.
   */

#ifdef CONFIG_DRIVERS_VIRTIO_MMIO_POOL
  ret = virtio_register_mmio_device_pool((void *)base, BAOVM_VIRTIO_IRQ(irq),
                                         pool);
#else
  UNUSED(pool_base);
  UNUSED(pool_size);

  ret = virtio_register_mmio_device((void *)base, BAOVM_VIRTIO_IRQ(irq));
#endif
  if (ret < 0)
    {
      syslog(LOG_ERR, "ERROR: failed to register the VirtIO MMIO device: %d\n",
             ret);
    }

  return ret;
}
#endif

static int baovm_virtio_initialize(void)
{
  int ret = 0;

#ifdef CONFIG_BAOVM_VIRTIO_MMIO
  ret = baovm_virtio_register(CONFIG_BAOVM_VIRTIO_CONSOLE_BASE,
                              CONFIG_BAOVM_VIRTIO_CONSOLE_IRQ,
                              BAOVM_VIRTIO_POOL(CONSOLE));

  /* Bao shares one region per device: the others have their own pools */

#ifdef CONFIG_BAOVM_VIRTIO_NET
  if (ret >= 0)
    {
      ret = baovm_virtio_register(CONFIG_BAOVM_VIRTIO_NET_BASE,
                                  CONFIG_BAOVM_VIRTIO_NET_IRQ,
                                  BAOVM_VIRTIO_POOL(NET));
    }
#endif

#ifdef CONFIG_BAOVM_VIRTIO_BLK
  if (ret >= 0)
    {
      ret = baovm_virtio_register(CONFIG_BAOVM_VIRTIO_BLK_BASE,
                                  CONFIG_BAOVM_VIRTIO_BLK_IRQ,
                                  BAOVM_VIRTIO_POOL(BLK));
    }
#endif
#endif

  return ret;
}

/*
 * Performs the board initialization requested by the application through
 * boardctl(BOARDIOC_FINALINIT).
 */

int board_app_finalinitialize(uintptr_t arg)
{
#ifdef CONFIG_BAOVM_VIRTIO_MMIO_AT_BOOT
  return 0;
#else
  return baovm_virtio_initialize();
#endif
}

#ifdef CONFIG_BOARD_LATE_INITIALIZE
/*
 * By default there is nothing to do before the application starts: the
 * VirtIO device is only registered when the application asks for it.
 */

void board_late_initialize(void)
{
#ifdef CONFIG_BAOVM_VIRTIO_MMIO_AT_BOOT
  baovm_virtio_initialize();
#endif
}
#endif

#ifdef CONFIG_ARCH_CHIP_QEMU
/*
 * Called by the start-up code of the AArch64 chip. There is nothing to set
 * up on this board.
 */

void qemu_board_initialize(void)
{
}
#endif
