# 第三方组件许可清单

本 Windows 移植版以 Remmina 1.4.44（GPL-2.0-or-later）为基础，并随安装包分发若干上游组件与依赖库。本文件列出主要组件的许可信息，供合规检查使用。许可类型取自各项目随附的许可文本及 MSYS2 `pacman` 包的 `Licenses` 字段。

> 注意：本文件为合规参考，不构成法律意见。如需正式分发，请以各上游项目随附的原始许可文本为准，并完整履行对应义务（尤其是 GPL 系列关于"提供对应源码"的要求）。

## 一、核心项目

| 组件 | 版本 | 许可 | 许可文本位置 |
|---|---|---|---|
| Remmina | 1.4.44 | GPL-2.0-or-later | `Remmina/LICENSE`、`Remmina/COPYING` |
| VTE | 0.68.0 | LGPL-3.0-or-later / GPL-3.0-or-later（双许可） | `vte-src/COPYING.LGPL3`、`vte-src/COPYING.GPL3` |
| VcXsrv | 随包分发 | GPLv3（SourceForge 官方标注）；X.Org 部分为 MIT 类许可 | `vcxsrv/COPYING`、`vcxsrv/bitmaps/COPYING` |
| OpenSSL | 4.1.1 | Apache-2.0（随包另含旧式 OpenSSL/SSLeay 声明） | `/d/msys64/clang64/share/licenses/openssl/LICENSE`、`Remmina/LICENSE.OpenSSL` |

## 二、MSYS2 clang64 运行时依赖

以下随包 DLL 来自 MSYS2 clang64，许可字段取自本机 `pacman -Qi`（版本为该环境中实际安装版本）：

| 组件 | 版本 | 许可（SPDX） |
|---|---|---|
| FreeRDP | 3.33.1 | Apache-2.0 |
| FFmpeg | 9.1 | **GPL-3.0-or-later** |
| x265 | 4.3 | **GPL**（详见其 LICENSE） |
| libvncserver | 0.9.15 | **GPL-2.0-or-later** |
| spice-gtk | 0.42 | GPL2 |
| GTK3 | 3.24.51 | LGPL-2.1-or-later |
| GLib | 2.86.3 | LGPL-2.1-or-later |
| libssh | 0.11.3 | LGPL-2.1-or-later |
| gtk-vnc | 1.4.0 | LGPL-2.1-or-later |
| libsoup3 | 3.6.5 | LGPL-2.0-or-later |
| GDK-PixBuf | 2.44.4 | LGPL-2.1-or-later |
| Adwaita 图标主题 | 49.0 | LGPL-3.0-or-later 或 CC-BY-SA-3.0 |
| ICU | 78.3 | ICU License |
| PCRE2 | 10.49 | BSD-3-Clause |
| libsodium | 1.0.20 | ISC |

其余传递依赖（cairo、freetype、expat、zlib、libxml2、Mesa 等）的许可文本可在 `D:\msys64\clang64\share/licenses\<包名>\` 查看。随包 DLL 的完整闭包由 `packaging/collect_deps.py` 递归生成。

## 三、合规要点

1. **GPL 组件（FFmpeg GPLv3、x265 GPL、libvncserver GPLv2+、spice-gtk GPL2、VcXsrv GPLv3、Remmina GPLv2）**：分发二进制时须随附相应许可文本，并按许可要求提供对应源码或源码获取方式。本仓库提供 Remmina 与 VTE 的适配源码；VcXsrv 源码由上游维护（SourceForge 项目页已指向 GitHub `marchaesen/vcxsrv`）；MSYS2 依赖的源码包可从 MSYS2 官方仓库获取。
2. **LGPL 组件（GTK3、GLib、VTE 等）**：以动态链接方式使用，须保证用户可替换相应库，并随附 LGPL 许可文本。
3. **Apache-2.0 组件（FreeRDP、OpenSSL）**：须保留版权与许可声明；FreeRDP 的 NOTICE（如有）应一并保留。
4. **图标与翻译**：Adwaita 图标按 LGPL-3.0 / CC-BY-SA-3.0 随附；Remmina 各语言翻译沿用上游 GPL 声明。
5. **修改声明**：本移植版对 Remmina、VTE 的修改逐条记录在《与官方原版差异说明.md》，满足 GPL 对衍生作品标注改动的要求。

## 四、源码获取

- Remmina 上游：<https://gitlab.com/Remmina/Remmina.git>
- VTE 0.68 上游：GNOME VTE 项目
- VcXsrv 上游：<https://sourceforge.net/projects/vcxsrv/>（项目已迁至 GitHub `marchaesen/vcxsrv`）
- MSYS2 clang64 源码包：<https://www.msys2.org/>
- FreeRDP：<https://github.com/FreeRDP/FreeRDP>
- FFmpeg / x265 / libvncserver / spice-gtk：各上游官方仓库
