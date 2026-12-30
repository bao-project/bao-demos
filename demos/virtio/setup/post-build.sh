#!/bin/sh

# The generic arm64 kernel configuration builds a large collection of modules.
# RPi5 VirtIO guests only need the Bao out-of-tree modules; the platform and
# bridge drivers used by this demo are built into the kernel.  Leaving all of
# the generic modules in the initramfs makes it too large to unpack in the
# guests' 192 MiB RAM regions.
if [ "${BAO_DEMOS_PLATFORM:-}" = "rpi5" ]; then
    for module_dir in "${TARGET_DIR}"/lib/modules/*; do
        [ -d "${module_dir}" ] || continue
        rm -rf "${module_dir}/kernel"
    done
fi

# Run the backend setup once during the system initialization sequence.
grep -qxF '::sysinit:/etc/setup-demo-virtio.sh' "${TARGET_DIR}/etc/inittab" || \
    echo '::sysinit:/etc/setup-demo-virtio.sh' >> "${TARGET_DIR}/etc/inittab"
