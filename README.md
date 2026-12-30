**English** | [简体中文](README_zh-CN.md) | [日本語](README_ja.md)

# OpenBond Kernel for myron

Custom GKI 6.12 kernel for the **Redmi K90 Pro Max / POCO F8 Ultra (codename `myron`)**, based on
[Rakkashin Kernel for myron](https://github.com/Goubata/Rakkashin-Kernel-myron) by
[Rakkashin Goubata](https://github.com/Goubata).

[![Build kernel](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml)
[![License: GPL-2.0-only](https://img.shields.io/badge/License-GPL--2.0--only-orange.svg?logo=gnu)](LICENSE)
![Platform](https://img.shields.io/badge/Android-17%20%2F%20HyperOS%204-blue)
![Kernel](https://img.shields.io/badge/Linux-6.12.113%20android16--6.12-lightgrey)

## About

OpenBond Kernel keeps the Rakkashin feature set and GKI 6.12 KMI compatibility while adding a
KernelSU-compatible built-in root solution, Hybrid Mount VFS built directly into the kernel,
Droidspaces container support, and fixes from the myron bring-up work.

It is intended for the `myron` device only (HyperOS 4 / Android 17, KMI generation 6). Keep a stock
boot image around: a wrong image or KMI mismatch can bootloop the device.

## Features

- **Base**: Linux **6.12.113** on `android16-6.12` GKI, KMI generation 6
  (`6.12.113-android16-6-g0a1dc0413ec7-ab16271006-4k`), built with LLVM 19 and Rust 1.82.
- **Root**: built-in **BakaSU 1.0.0** (KernelSU-compatible, `su -V` 35341) with SUSFS.
  `selinux_hide` uses the `selinux_hide_auto` path and patches both `sel_write_context` and
  `sel_write_access`, so SELinux context/access queries for hidden KSU contexts are filtered.
- **Hybrid Mount VFS built in**: the Hybrid Mount `hybridmount` subsystem is compiled into the
  kernel (`CONFIG_HYBRIDMOUNT=y`, `hm1` protocol). The Hybrid Mount module reports
  `Presence: BuiltIn` and works without loading an external `hybridmount.ko`.
- **Droidspaces support**: user namespaces (`CONFIG_USER_NS=y`), IPv6 NAT
  (`CONFIG_IP6_NF_NAT` + `CONFIG_IP6_NF_TARGET_MASQUERADE`), macvlan, overlayfs, net namespace,
  veth/bridge, cgroup v2, memory/swap/CPU limits, cgroup namespace and the new mount API.
- **Rakkashin performance features**: CPU/GPU profiles, frame-aware caps (Encore FAS),
  launch/thread boost, zram recompression and the Rakkashin Control WebUI module.
- **myron bring-up additions**: f2fs hybrid UFS/VIP support, MI scheduler extensions (`mi_scx`),
  BBRv3 as the default congestion control, vmap stack fixes and the retained stock/vendor feature
  set required for this device.
- **KMI preservation**: stock vendor module CRC compatibility is kept; `module_layout` stays
  `0x797f2b3e`. Do not disable `KBUILD_GENDWARFKSYMS_STABLE`, or stock vendor modules may fail to
  load.

> `CONFIG_CGROUP_PIDS` is intentionally **not** enabled. Enabling it on this GKI kernel changes
> scheduler/cgroup structure sizes and exported symbol CRCs, so stock vendor modules would refuse
> to load unless every `vendor_dlkm`/`system_dlkm` module is rebuilt from the same tree.
> `--pids-limit` is therefore unavailable; all other Droidspaces features work.

## Compatibility

| Device | Codename | Firmware | Kernel | KMI | Status |
|---|---|---|---|---|---|
| Redmi K90 Pro Max / POCO F8 Ultra | `myron` | HyperOS 4 (Android 17), OS4.0.8.0.XPMCNXM | 6.12.113 (`android16-6.12`) | 6 | Tested |

Other devices and older HyperOS 3 (KMI 5) firmware are not supported by this tree.

## Flashing

This repository builds the raw arm64 kernel **`Image`**. CI and tagged releases publish it together
with `System.map`, `vmlinux.symvers`, the resolved config and `SHA256SUMS`.

Flash it using your preferred boot-image workflow (for example AnyKernel3, or repacking the `boot`
image for the active slot). Before flashing:

1. Make sure your bootloader is unlocked and you have a working root/recovery fallback.
2. Back up the stock boot partition (`boot_a` / `boot_b`, whichever slot is active).
3. Use an image built from this exact tree; do not mix it with another firmware's KMI.
4. Reboot; if the device does not boot, flash the stock boot image back with fastboot.

For reference, `rakkashin/anykernel3/anykernel.sh` and `rakkashin/package.sh` (from upstream) show
how to package an AnyKernel3 zip; `rakkashin/repack_boot.py` is upstream's helper for refreshing an
existing boot image. Always keep a stock boot backup the first time you flash.

## Building

### Requirements

- Ubuntu 24.04 (or comparable) x86_64 host
- `clang-19`, `lld-19`, `llvm-19`, `libclang-19-dev`
- `rustc` **1.82.0** (with `rust-src`), `cargo`, `bindgen-cli` **0.69.5**
- `make`, `bc`, `bison`, `flex`, `libssl-dev`, `libelf-dev`, `libdw-dev`, `cpio`, `kmod`, `lz4`, `zstd`, `zip`, `unzip`, `rsync`
- `pahole` **1.31+** (older distro versions can fail BTF encoding for this kernel; build from [dwarves v1.31](https://github.com/acmel/dwarves); CMake needs `libbpf-dev`, `zlib1g-dev`, `pkg-config`)

### Build commands

```bash
# from the repository root
source rakkashin/build-env.sh "$PWD/out"
export LLVM=-19 LLVM_IAS=1
export LIBCLANG_PATH=/usr/lib/llvm-19/lib
export PATH="$HOME/.cargo/bin:$PATH"
export RUSTC="$HOME/.cargo/bin/rustc" BINDGEN="$HOME/.cargo/bin/bindgen" \
       CARGO="$HOME/.cargo/bin/cargo" RUSTDOC="$HOME/.cargo/bin/rustdoc"

mkdir -p "$KOUT"
cp rakkashin/rakkashin.config "$KOUT/.config"
make -C "$KSRC" O="$KOUT" ARCH=arm64 LLVM=-19 LLVM_IAS=1 olddefconfig
make -C "$KSRC" O="$KOUT" ARCH=arm64 LLVM=-19 LLVM_IAS=1 -j"$(nproc)" \
     CLANG_AUTOFDO_PROFILE="$KSRC/gki/aarch64/afdo/kernel.afdo" Image
```

The output is `out/arch/arm64/boot/Image`.

`rakkashin/rakkashin.config` is the full configuration for this device. The build uses neutral
build metadata (`KBUILD_BUILD_USER=kleaf`, `KBUILD_BUILD_HOST=build-host`, stock timestamp) and a
clean release suffix; there is no personal kernel signature. `CONFIG_LOCALVERSION_AUTO` is
disabled so a git checkout does not append a `-g<sha>` suffix.

**Important:** run `olddefconfig` only with the Rust toolchain environment above available.
Without it Kconfig may drop `CONFIG_RUST`, and because `CONFIG_ASHMEM` depends on `RUST` that also
removes `CONFIG_ASHMEM`; Android's `system_server` then fails at boot with
`Failed to create ashmem: No such file or directory`. CI checks both options after configuration.

## CI/CD

`.github/workflows/build.yml` runs on pushes to `main`, pull requests, manual dispatches and `v*`
tags:

- installs LLVM 19, Rust 1.82 + bindgen 0.69.5, and builds pahole v1.31 on Ubuntu 24.04;
- configures and builds the kernel `Image`;
- verifies `CONFIG_RUST`, `CONFIG_ASHMEM` and `CONFIG_HYBRIDMOUNT`;
- uploads `Image`, `System.map`, `vmlinux.symvers`, `config`, `myron_defconfig` and `SHA256SUMS` as
  a workflow artifact;
- on a `v*` tag, publishes the same files as a GitHub Release.

## Repository layout

| Path | Description |
|---|---|
| `arch/`, `block/`, `drivers/`, `fs/`, `include/`, `kernel/`, `mm/`, `net/`, `security/` | Linux 6.12 GKI kernel source |
| `drivers/kernelsu/` | BakaSU 1.0.0 in-kernel root source (GPL-2.0, see `drivers/kernelsu/LICENSE`) |
| `fs/hybridmount/` | Hybrid Mount VFS path-redirection subsystem (GPL-2.0-only, see `fs/hybridmount/LICENSE`) |
| `rakkashin/` | Upstream Rakkashin build environment, device config, AnyKernel3 scripts and Control module |
| `.github/workflows/build.yml` | Kernel CI build and release workflow |
| `LICENSE`, `COPYING`, `LICENSES/` | GPL-2.0-only licensing and kernel license rules |

## Credits

- **[Rakkashin Goubata](https://github.com/Goubata)** — Rakkashin Kernel and the myron port this
  repository is based on; upstream history and build scripts are retained.
- **[BakaSU](https://github.com/Baka-SU/BakaSU)** — KernelSU-compatible in-kernel root solution.
- **KernelSU / KernelSU-Next** and **SUSFS** contributors — the root and hiding infrastructure
  ecosystem.
- **[Hybrid Mount developers](https://github.com/Hybrid-Mount/meta-hybrid_mount)** — Hybrid Mount
  VFS kernel subsystem (`hybridmount`).
- **[ravindu644](https://github.com/ravindu644)** — [Droidspaces](https://github.com/ravindu644/Droidspaces-OSS)
  container runtime and its kernel configuration guidance.
- **osm0sis** — AnyKernel3.
- Linux kernel, Android GKI, Xiaomi and Qualcomm contributors.

## License

This repository and the kernel are licensed under **GPL-2.0-only**. See [LICENSE](LICENSE) and
[COPYING](COPYING) (the Linux kernel license statement, including the Linux syscall exception in
`LICENSES/exceptions/Linux-syscall-note`).

Third-party components retain their own licenses:

- `drivers/kernelsu/` (BakaSU kernel source): GPL-2.0 — see `drivers/kernelsu/LICENSE`.
- `fs/hybridmount/` (Hybrid Mount VFS): GPL-2.0-only — see `fs/hybridmount/LICENSE`.
