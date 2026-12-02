/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Bao demo: NuttX as a VirtIO console frontend.
 *
 * The VirtIO console is served by a backend running in another VM (Linux
 * with the Bao VirtIO device model). Two threads periodically write to the
 * VirtIO console, every line received from it is printed on the NuttX
 * console (the UART), and everything typed on the NuttX console is forwarded
 * to the VirtIO console.
 */

#include <nuttx/config.h>

#include <sys/boardctl.h>

#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#ifdef CONFIG_NETUTILS_NETINIT
#  include "netutils/netinit.h"
#endif

#define LINE_SIZE         128
#define SECTOR_SIZE       512
#define THREAD_STACK_SIZE 4096

static int g_vcon;

/* Periodically sends messages to the VirtIO console */

static void *counter_thread(void *arg)
{
  unsigned int id = (uintptr_t)arg;
  unsigned int counter = 0;
  char msg[32];

  for (; ; )
    {
      int len = snprintf(msg, sizeof(msg), "Thread%u: %u\r\n", id,
                         counter++);

      write(g_vcon, msg, len);
      sleep(1);
    }

  return NULL;
}

/* Prints each line received from the VirtIO console */

static void *receive_thread(void *arg)
{
  char line[LINE_SIZE];
  size_t len = 0;
  char c;

  while (read(g_vcon, &c, 1) == 1)
    {
      if (c == '\r' || c == '\n')
        {
          if (len > 0)
            {
              line[len] = '\0';
              printf("message from the virtio console: %s\n", line);
              len = 0;
            }
        }
      else if (len < LINE_SIZE - 1)
        {
          line[len++] = c;
        }
    }

  return NULL;
}

#ifdef CONFIG_DRIVERS_VIRTIO_BLK
/* Prints the message in the first sector of the VirtIO block device and
 * answers in the second one.
 */

static void block_device_demo(void)
{
  static char sector[SECTOR_SIZE];
  int fd;

  fd = open("/dev/virtblk0", O_RDWR);
  if (fd < 0 || read(fd, sector, SECTOR_SIZE) != SECTOR_SIZE)
    {
      printf("failed to read the virtio block device!\n");
    }
  else
    {
      sector[SECTOR_SIZE - 1] = '\0';
      printf("message from the virtio block device: %s", sector);

      memset(sector, 0, SECTOR_SIZE);
      strlcpy(sector, "Hello from NuttX\n", SECTOR_SIZE);
      if (write(fd, sector, SECTOR_SIZE) != SECTOR_SIZE)
        {
          printf("failed to write to the virtio block device!\n");
        }
    }

  if (fd >= 0)
    {
      close(fd);
    }
}
#endif

static int start_thread(pthread_startroutine_t entry, uintptr_t arg)
{
  pthread_attr_t attr;
  pthread_t thread;

  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, THREAD_STACK_SIZE);

  return pthread_create(&thread, &attr, entry, (void *)arg);
}

int main(int argc, char *argv[])
{
  struct termios tio;
  char c;

  printf("Bao NuttX VirtIO demo\n");

  /* The VirtIO MMIO accesses are forwarded by Bao to the backend VM, so the
   * board initialization, which registers the device, blocks until the
   * backend (bao-virtio-dm) is running.
   */

  printf("Initializing the virtio console (waiting for the backend)...\n");

  if (boardctl(BOARDIOC_FINALINIT, 0) < 0)
    {
      printf("virtio console initialization failed!\n");
      return 1;
    }

  g_vcon = open(CONFIG_BAO_VIRTIO_CONSOLE_DEVPATH, O_RDWR);
  if (g_vcon < 0)
    {
      printf("failed to open %s!\n", CONFIG_BAO_VIRTIO_CONSOLE_DEVPATH);
      return 1;
    }

  printf("virtio console initialized\n");

#ifdef CONFIG_NETUTILS_NETINIT
  /* The demos with a virtio network device also bring its interface up */

  netinit_bringup();
  printf("virtio network interface up\n");
#endif

#ifdef CONFIG_DRIVERS_VIRTIO_BLK
  /* And the ones with a virtio block device exchange messages through it */

  block_device_demo();
#endif

  /* Forward the characters typed on the NuttX console as they arrive,
   * instead of line by line, and leave the echo to the other end.
   */

  if (tcgetattr(STDIN_FILENO, &tio) == 0)
    {
      tio.c_lflag &= ~(ICANON | ECHO);
      tcsetattr(STDIN_FILENO, TCSANOW, &tio);
    }

  if (start_thread(receive_thread, 0) != 0 ||
      start_thread(counter_thread, 1) != 0 ||
      start_thread(counter_thread, 2) != 0)
    {
      printf("failed to start the demo threads!\n");
      return 1;
    }

  printf("Type here to send text to the virtio console\n");

  for (; ; )
    {
      if (read(STDIN_FILENO, &c, 1) == 1)
        {
          write(g_vcon, &c, 1);
        }
    }

  return 0;
}
