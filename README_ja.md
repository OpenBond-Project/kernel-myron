[English](README.md) | [简体中文](README_zh-CN.md) | **日本語**

# OpenBond Kernel for myron

**Redmi K90 Pro Max / POCO F8 Ultra（コードネーム `myron`）** 向けのカスタム GKI 6.12 カーネルです。
[Rakkashin Goubata](https://github.com/Goubata) 氏の
[Rakkashin Kernel for myron](https://github.com/Goubata/Rakkashin-Kernel-myron) をベースにしています。

[![Build kernel](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/OpenBond-Project/kernel-myron/actions/workflows/build.yml)
[![License: GPL-2.0-only](https://img.shields.io/badge/License-GPL--2.0--only-orange.svg?logo=gnu)](LICENSE)
![Platform](https://img.shields.io/badge/Android-17%20%2F%20HyperOS%204-blue)
![Kernel](https://img.shields.io/badge/Linux-6.12.113%20android16--6.12-lightgrey)

## 概要

OpenBond Kernel は Rakkashin Kernel の機能セットと GKI 6.12 の KMI 互換性を維持しつつ、
KernelSU 互換の組み込み root ソリューション、カーネルに直接組み込んだ Hybrid Mount VFS、
Droidspaces コンテナ対応、および myron 移植時の修正を追加したカーネルです。

対象は `myron` 端末（HyperOS 4 / Android 17、KMI 第 6 世代）のみです。純正の boot イメージは
必ず保管してください。誤ったイメージや KMI の不一致は起動ループ（bootloop）の原因になります。

## 機能

- **ベース**: Linux **6.12.113** / `android16-6.12` GKI、KMI 第 6 世代
  （`6.12.113-android16-6-g0a1dc0413ec7-ab16271006-4k`）。LLVM 19 と Rust 1.82 でビルド。
- **Root**: 組み込みの **BakaSU 1.0.0**（KernelSU 互換、`su -V` 35341）と SUSFS。
  `selinux_hide` は `selinux_hide_auto` 経路を使用し、`sel_write_context` と
  `sel_write_access` の両方をパッチして、隠蔽された KSU コンテキストの SELinux
  context/access クエリをフィルタします。
- **Hybrid Mount VFS 組み込み**: Hybrid Mount の `hybridmount` サブシステムをカーネルに
  組み込んでいます（`CONFIG_HYBRIDMOUNT=y`、`hm1` プロトコル）。Hybrid Mount モジュールは
  `Presence: BuiltIn` と表示し、外部の `hybridmount.ko` をロードせずに動作します。
- **Droidspaces 対応**: ユーザー名前空間（`CONFIG_USER_NS=y`）、IPv6 NAT
  （`CONFIG_IP6_NF_NAT` + `CONFIG_IP6_NF_TARGET_MASQUERADE`）、macvlan、overlayfs、
  ネットワーク名前空間、veth/bridge、cgroup v2、メモリ/スワップ/CPU 制限、
  cgroup 名前空間、新しいマウント API。
- **Rakkashin の性能機能**: CPU/GPU プロファイル、フレーム対応キャップ（Encore FAS）、
  起動/スレッドブースト、zram 再圧縮、Rakkashin Control WebUI モジュール。
- **myron 移植向け追加**: f2fs hybrid UFS/VIP 対応、MI スケジューラ拡張（`mi_scx`）、
  デフォルトの輻輳制御 BBRv3、vmap スタック修正、および本端末で必要な純正/vendor 機能の維持。
- **KMI 互換**: 純正 vendor モジュールの CRC 互換性を維持します。`module_layout` は
  `0x797f2b3e` のままです。`KBUILD_GENDWARFKSYMS_STABLE` を無効にしないでください。
  純正 vendor モジュールがロードできなくなる可能性があります。

> **`CONFIG_CGROUP_PIDS` は意図的に無効にしています。** この GKI カーネルで有効にすると、
  スケジューラ/cgroup 構造体のサイズとエクスポートシンボルの CRC が変わり、すべての
  `vendor_dlkm` / `system_dlkm` モジュールを同じソースツリーから再ビルドしない限り、
  純正 vendor モジュールがロードを拒否します。そのため `--pids-limit` は利用できませんが、
  Droidspaces のその他の機能は利用できます。

## 互換性

| 端末 | コードネーム | ファームウェア | カーネル | KMI | 状態 |
|---|---|---|---|---|---|
| Redmi K90 Pro Max / POCO F8 Ultra | `myron` | HyperOS 4（Android 17）、OS4.0.8.0.XPMCNXM | 6.12.113（`android16-6.12`） | 6 | 検証済み |

このソースツリーは他の端末や、古い HyperOS 3（KMI 5）ファームウェアには対応していません。

## 書き込み（Flashing）

このリポジトリは素の arm64 カーネル **`Image`** をビルドします。CI とタグリリースでは
`System.map`、`vmlinux.symvers`、解決済みの config、`SHA256SUMS` も一緒に公開されます。

普段お使いの boot イメージ手順（AnyKernel3、または現在のスロットの `boot` イメージを再パックする
方法など）で書き込んでください。書き込む前に:

1. bootloader のロックが解除済みで、root/リカバリの手段があることを確認する。
2. 現在のスロットの純正 boot パーティション（`boot_a` / `boot_b`）をバックアップする。
3. このソースツリーからビルドしたイメージを使い、別ファームウェアの KMI と混用しない。
4. 再起動する。起動しない場合は fastboot で純正 boot イメージを書き戻す。

参考として、上流の `rakkashin/anykernel3/anykernel.sh` と `rakkashin/package.sh` に
AnyKernel3 zip のパッケージ手順があります。`rakkashin/repack_boot.py` は上流の既存 boot イメージを
更新するための補助スクリプトです。初回の書き込み時は必ず純正 boot のバックアップを取ってください。

## ビルド

### 必要条件

- Ubuntu 24.04（または同等）の x86_64 ホスト
- `clang-19`、`lld-19`、`llvm-19`、`libclang-19-dev`
- `rustc` **1.82.0**（`rust-src` を含む）、`cargo`、`bindgen-cli` **0.69.5**
- `make`、`bc`、`bison`、`flex`、`libssl-dev`、`libelf-dev`、`libdw-dev`、`cpio`、`kmod`、`lz4`、`zstd`、`zip`、`unzip`、`rsync`
- `pahole` **1.31+**（古いディストリビューション版ではこのカーネルの BTF エンコードに失敗することがあります。[dwarves v1.31](https://github.com/acmel/dwarves) からビルドしてください。CMake には `libbpf-dev`、`zlib1g-dev`、`pkg-config` が必要です）

### ビルドコマンド

```bash
# リポジトリのルートで実行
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

出力は `out/arch/arm64/boot/Image` です。

`rakkashin/rakkashin.config` は本端末向けの完全な設定ファイルです。ビルドには中立的な
ビルドメタデータ（`KBUILD_BUILD_USER=kleaf`、`KBUILD_BUILD_HOST=build-host`、純正タイムスタンプ）と
個人署名のないクリーンなリリースサフィックスを使用します。git チェックアウトで `-g<sha>` が
自動付加されないよう、`CONFIG_LOCALVERSION_AUTO` は無効にしています。

**重要:** `olddefconfig` は上記の Rust ツールチェーン環境を設定した状態で実行してください。
環境がないと Kconfig が `CONFIG_RUST` を落とすことがあり、`CONFIG_ASHMEM` は `RUST` に依存するため
`CONFIG_ASHMEM` も削除されます。その場合 Android の `system_server` は起動時に
`Failed to create ashmem: No such file or directory` で失敗し、起動ループになります。
CI は設定生成後にこの 2 つのオプションを検査します。

## CI/CD

`.github/workflows/build.yml` は `main` への push、Pull Request、手動実行、および `v*` タグで
実行されます:

- Ubuntu 24.04 に LLVM 19、Rust 1.82、bindgen 0.69.5 をインストールし、pahole v1.31 をビルド；
- カーネル `Image` を設定・ビルド；
- `CONFIG_RUST`、`CONFIG_ASHMEM`、`CONFIG_HYBRIDMOUNT` を検証；
- `Image`、`System.map`、`vmlinux.symvers`、`config`、`myron_defconfig`、`SHA256SUMS` を
  workflow artifact としてアップロード；
- `v*` タグでは同じファイルを GitHub Release として公開。

## リポジトリ構成

| パス | 説明 |
|---|---|
| `arch/`、`block/`、`drivers/`、`fs/`、`include/`、`kernel/`、`mm/`、`net/`、`security/` | Linux 6.12 GKI カーネルソース |
| `drivers/kernelsu/` | BakaSU 1.0.0 カーネル内 root ソース（GPL-2.0、`drivers/kernelsu/LICENSE`） |
| `fs/hybridmount/` | Hybrid Mount VFS パスリダイレクトサブシステム（GPL-2.0-only、`fs/hybridmount/LICENSE`） |
| `rakkashin/` | 上流 Rakkashin のビルド環境、端末設定、AnyKernel3 スクリプト、Control モジュール |
| `.github/workflows/build.yml` | カーネル CI ビルドとリリース用ワークフロー |
| `LICENSE`、`COPYING`、`LICENSES/` | GPL-2.0-only ライセンスとカーネルのライセンス規約 |

## クレジット

- **[Rakkashin Goubata](https://github.com/Goubata)** — Rakkashin Kernel および本リポジトリの
  ベースとなった myron 移植。上流の履歴とビルドスクリプトを保持しています。
- **[BakaSU](https://github.com/Baka-SU/BakaSU)** — KernelSU 互換のカーネル内 root ソリューション。
- **KernelSU / KernelSU-Next** および **SUSFS** の貢献者 — root と隠蔽の基盤。
- **[Hybrid Mount 開発者](https://github.com/Hybrid-Mount/meta-hybrid_mount)** — Hybrid Mount
  VFS カーネルサブシステム（`hybridmount`）。
- **[ravindu644](https://github.com/ravindu644)** — [Droidspaces](https://github.com/ravindu644/Droidspaces-OSS)
  コンテナランタイムとカーネル設定ガイド。
- **osm0sis** — AnyKernel3。
- Linux カーネル、Android GKI、Xiaomi、Qualcomm の貢献者。

## ライセンス

このリポジトリとカーネルは **GPL-2.0-only** ライセンスです。詳細は [LICENSE](LICENSE) と
[COPYING](COPYING)（Linux カーネルのライセンス声明、Linux syscall 例外は
`LICENSES/exceptions/Linux-syscall-note`）を参照してください。

サードパーティコンポーネントはそれぞれのライセンスを保持します:

- `drivers/kernelsu/`（BakaSU カーネルソース）: GPL-2.0 — `drivers/kernelsu/LICENSE`。
- `fs/hybridmount/`（Hybrid Mount VFS）: GPL-2.0-only — `fs/hybridmount/LICENSE`。
