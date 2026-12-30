[English](README.md) | **简体中文** | [日本語](README_ja.md)

# OpenBond Kernel for myron

面向 **Redmi K90 Pro Max / POCO F8 Ultra（代号 `myron`）** 的定制 GKI 6.12 内核，基于
[Rakkashin Goubata](https://github.com/Goubata) 的
[Rakkashin Kernel for myron](https://github.com/Goubata/Rakkashin-Kernel-myron)。

[![Build kernel](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml)
[![License: GPL-2.0-only](https://img.shields.io/badge/License-GPL--2.0--only-orange.svg?logo=gnu)](LICENSE)
![Platform](https://img.shields.io/badge/Android-17%20%2F%20HyperOS%204-blue)
![Kernel](https://img.shields.io/badge/Linux-6.12.113%20android16--6.12-lightgrey)

## 简介

OpenBond Kernel 保留 Rakkashin 的特性集合和 GKI 6.12 KMI 兼容性，并加入了兼容 KernelSU 的内置
root 方案、直接编译进内核的 Hybrid Mount VFS、Droidspaces 容器支持，以及 myron 移植过程中的修复。

本项目仅适用于 `myron` 设备（HyperOS 4 / Android 17，KMI 第 6 代）。请务必保留原厂 boot 镜像：
错误的镜像或 KMI 不匹配可能导致设备无法开机。

## 特性

- **基础内核**：Linux **6.12.113**，`android16-6.12` GKI，KMI 第 6 代
  （`6.12.113-android16-6-g0a1dc0413ec7-ab16271006-4k`），使用 LLVM 19 与 Rust 1.82 构建。
- **Root**：内置 **BakaSU 1.0.0**（兼容 KernelSU，`su -V` 为 35341）与 SUSFS。
  `selinux_hide` 使用 `selinux_hide_auto` 路径，同时 patch `sel_write_context` 与
  `sel_write_access`，过滤隐藏 KSU 上下文的 SELinux context/access 查询。
- **内置 Hybrid Mount VFS**：Hybrid Mount 的 `hybridmount` 子系统直接编译进内核
  （`CONFIG_HYBRIDMOUNT=y`，`hm1` 协议）。Hybrid Mount 模块显示 `Presence: BuiltIn`，无需加载外置
  `hybridmount.ko`。
- **Droidspaces 支持**：user namespace（`CONFIG_USER_NS=y`）、IPv6 NAT
  （`CONFIG_IP6_NF_NAT` + `CONFIG_IP6_NF_TARGET_MASQUERADE`）、macvlan、overlayfs、网络命名空间、
  veth/bridge、cgroup v2、内存/交换/CPU 限制、cgroup 命名空间以及新挂载 API。
- **Rakkashin 性能特性**：CPU/GPU profile、帧感知调频（Encore FAS）、启动/线程 boost、zram 重压缩，
  以及 Rakkashin Control WebUI 模块。
- **myron 移植补充**：f2fs hybrid UFS/VIP 支持、MI 调度扩展（`mi_scx`）、默认拥塞控制 BBRv3、
  vmap 栈修复，以及本设备所需保留的原厂/vendor 特性配置。
- **KMI 兼容**：保持原厂 vendor 模块的 CRC 兼容；`module_layout` 维持 `0x797f2b3e`。请勿关闭
  `KBUILD_GENDWARFKSYMS_STABLE`，否则原厂 vendor 模块可能无法加载。

> **`CONFIG_CGROUP_PIDS` 故意未开启。** 在本 GKI 内核上开启它会改变调度器/cgroup 结构体大小与
> 导出符号 CRC，除非用同一源码树重编全部 `vendor_dlkm` / `system_dlkm` 模块，否则原厂 vendor 模块会
> 拒绝加载。因此 `--pids-limit` 不可用；Droidspaces 其它功能均可用。

## 兼容性

| 设备 | 代号 | 固件 | 内核 | KMI | 状态 |
|---|---|---|---|---|---|
| Redmi K90 Pro Max / POCO F8 Ultra | `myron` | HyperOS 4（Android 17），OS4.0.8.0.XPMCNXM | 6.12.113（`android16-6.12`） | 6 | 已验证 |

本源码树不支持其它设备，也不支持较旧的 HyperOS 3（KMI 5）固件。

## 刷机

本仓库构建的是原始 arm64 内核 **`Image`**。CI 与 tag 发布会同时提供 `System.map`、
`vmlinux.symvers`、解析后的配置和 `SHA256SUMS`。

请使用你惯用的 boot 镜像流程刷入（例如 AnyKernel3，或为当前槽位重新打包 `boot` 镜像）。刷入前：

1. 确认 bootloader 已解锁，并有可用的 root/恢复手段。
2. 备份当前槽位的原厂 boot 分区（`boot_a` / `boot_b`）。
3. 使用由本源码树构建的镜像，不要混用其它固件的 KMI。
4. 重启；如果无法开机，用 fastboot 刷回原厂 boot 镜像。

作为参考，上游的 `rakkashin/anykernel3/anykernel.sh`、`rakkashin/package.sh` 展示了如何打包
AnyKernel3 zip；`rakkashin/repack_boot.py` 是上游用于刷新现有 boot 镜像的辅助脚本。首次刷机务必
保留原厂 boot 备份。

## 构建

### 环境要求

- Ubuntu 24.04（或相近版本）x86_64 主机
- `clang-19`、`lld-19`、`llvm-19`、`libclang-19-dev`
- `rustc` **1.82.0**（含 `rust-src`）、`cargo`、`bindgen-cli` **0.69.5**
- `make`、`bc`、`bison`、`flex`、`libssl-dev`、`libelf-dev`、`libdw-dev`、`cpio`、`kmod`、`lz4`、`zstd`、`zip`、`unzip`、`rsync`
- `pahole` **1.31+**（较旧的发行版版本可能导致本内核的 BTF 编码失败；请从 [dwarves v1.31](https://github.com/acmel/dwarves) 构建，CMake 需要 `libbpf-dev`、`zlib1g-dev`、`pkg-config`）

### 构建命令

```bash
# 在仓库根目录执行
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

产物为 `out/arch/arm64/boot/Image`。

`rakkashin/rakkashin.config` 是适用于本设备的完整配置。构建使用中性的构建元数据
（`KBUILD_BUILD_USER=kleaf`、`KBUILD_BUILD_HOST=build-host` 及原厂时间戳）和干净的版本后缀，
没有个人署名；`CONFIG_LOCALVERSION_AUTO` 已关闭，避免 git 检出自动追加 `-g<sha>` 后缀。

**重要：** 运行 `olddefconfig` 时必须提供上面的 Rust 工具链环境。否则 Kconfig 可能丢弃
`CONFIG_RUST`，而 `CONFIG_ASHMEM` 依赖 `RUST`，进而导致 `CONFIG_ASHMEM` 也被移除；Android 的
`system_server` 启动时会报 `Failed to create ashmem: No such file or directory` 并循环崩溃。
CI 在生成配置后会检查这两个选项。

## CI/CD

`.github/workflows/build.yml` 会在推送到 `main`、Pull Request、手动触发以及 `v*` tag 时运行：

- 在 Ubuntu 24.04 上安装 LLVM 19、Rust 1.82、bindgen 0.69.5，并构建 pahole v1.31；
- 配置并构建内核 `Image`；
- 检查 `CONFIG_RUST`、`CONFIG_ASHMEM` 与 `CONFIG_HYBRIDMOUNT`；
- 上传 `Image`、`System.map`、`vmlinux.symvers`、`config`、`myron_defconfig` 与 `SHA256SUMS`
  作为 workflow artifact；
- 在 `v*` tag 上把相同文件发布为 GitHub Release。

## 仓库结构

| 路径 | 说明 |
|---|---|
| `arch/`、`block/`、`drivers/`、`fs/`、`include/`、`kernel/`、`mm/`、`net/`、`security/` | Linux 6.12 GKI 内核源码 |
| `drivers/kernelsu/` | BakaSU 1.0.0 内核态 root 源码（GPL-2.0，见 `drivers/kernelsu/LICENSE`） |
| `fs/hybridmount/` | Hybrid Mount VFS 路径重定向子系统（GPL-2.0-only，见 `fs/hybridmount/LICENSE`） |
| `rakkashin/` | 上游 Rakkashin 构建环境、设备配置、AnyKernel3 脚本与 Control 模块 |
| `.github/workflows/build.yml` | 内核 CI 构建与发布工作流 |
| `LICENSE`、`COPYING`、`LICENSES/` | GPL-2.0-only 许可证与内核许可证规则 |

## 致谢

- **[Rakkashin Goubata](https://github.com/Goubata)** — Rakkashin Kernel 及本仓库所基于的
  myron 移植；保留了上游提交历史与构建脚本。
- **[BakaSU](https://github.com/Baka-SU/BakaSU)** — 兼容 KernelSU 的内核态 root 方案。
- **KernelSU / KernelSU-Next** 与 **SUSFS** 贡献者 — root 与隐藏生态的基础设施。
- **[Hybrid Mount 开发者](https://github.com/Hybrid-Mount/meta-hybrid_mount)** — Hybrid Mount
  VFS 内核子系统（`hybridmount`）。
- **[ravindu644](https://github.com/ravindu644)** — [Droidspaces](https://github.com/ravindu644/Droidspaces-OSS)
  容器运行时及其内核配置指南。
- **osm0sis** — AnyKernel3。
- Linux 内核、Android GKI、Xiaomi 与 Qualcomm 的贡献者。

## 许可证

本仓库及内核采用 **GPL-2.0-only** 许可证。见 [LICENSE](LICENSE) 与 [COPYING](COPYING)
（Linux 内核许可证声明，Linux 系统调用例外见 `LICENSES/exceptions/Linux-syscall-note`）。

第三方组件保留各自许可证：

- `drivers/kernelsu/`（BakaSU 内核源码）：GPL-2.0 — 见 `drivers/kernelsu/LICENSE`。
- `fs/hybridmount/`（Hybrid Mount VFS）：GPL-2.0-only — 见 `fs/hybridmount/LICENSE`。
