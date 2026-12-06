# Remmina for Windows（非官方移植版）

![Version](https://img.shields.io/badge/version-1.4.44-blue)
![Platform](https://img.shields.io/badge/platform-Windows%20x86__64-green)
![License](https://img.shields.io/badge/license-GPL--2.0-orange)

基于 [Remmina](https://gitlab.com/Remmina/Remmina) 1.4.44 的 **Windows x86_64 原生移植版**。官方上游并不提供 Windows 构建，本仓库通过兼容层、补丁与打包脚本，把 Remmina 的 RDP / VNC / SSH / SFTP / SPICE 能力带到 Windows，并针对中文路径、输入法、凭据保存、托盘和 X11 转发做了系统适配。

> 这是非官方构建，与 Remmina 上游项目无隶属关系。问题请在本仓库反馈，不要提交到上游。
<img width="2140" height="1200" alt="屏幕截图 2026-12-06 193924" src="https://github.com/user-attachments/assets/0a665a7f-2689-44f4-87f5-fbaf7785bd30" />
<img width="3200" height="2000" alt="image" src="https://github.com/user-attachments/assets/205c34d4-cd5a-48a4-99d4-e569fdfa8aec" />
<img width="3200" height="2000" alt="image" src="https://github.com/user-attachments/assets/3e6d2f3e-588e-49f5-968f-2eb5cc6d50db" />


## 功能特性

- **协议支持**：RDP、VNC、SSH（终端 + 隧道）、SFTP、SPICE（`exec` 插件未移植）。
- **Windows 原生体验**：GUI 子系统启动无黑框、应用图标、系统托盘（原生右键菜单，关闭主窗口后常驻）、可重定位便携布局。
- **中文友好**：全路径使用原生分隔符与安全写入，中文连接名可正常保存；SSH 终端允许中文输入，RDP/VNC 桌面会话禁用本地输入法并做焦点门控。
- **凭据保存**：使用 Windows Credential Manager / DPAPI 替代 libsecret（Windows 无 D-Bus Secret Service）。
- **完整键位**：GDK keyval 直接映射到 RDP 扫描码，修复 Home/End/F 键/小键盘错位，支持 Win 键与菜单键透传。
- **RDP 稳定性**：修复许可错误 `0x1B8F`（CA 证书 + OpenSSL LEGACY provider + 可写许可目录），修复麦克风满幅噪声，日志可通过 Remmina 调试窗口查看。
- **X11 转发**：内置 VcXsrv，多窗口模式 + WGL 加速，多个 SSH 会话共享单个 X Server，最后一个会话关闭时自动退出。
- **多语言**：随包分发 74 种语言翻译。
- **一键重建**：从编译到打包安装全程脚本化。

## 目录结构

```
remmina-for-windows/
├── Remmina/                  Remmina 主源码（Windows 补丁 + 上游 git 元数据）
│   ├── win32-compat/         Windows POSIX 兼容层（winsock/socketpair/头文件桩）
│   ├── packaging/            编译、依赖收集、翻译、NSIS 打包与安装脚本
│   ├── plugins/              rdp / vnc / spice / secret / sftp 插件
│   ├── src/                  主程序
│   └── CMakeLists.txt        Windows 分支（便携路径、符号导出、兼容性配置）
├── vte-src/                  VTE 0.68 源码（含 Windows 补丁）
├── vte-compat/               VTE 编译所需 POSIX 头文件桩
├── vte-install/              VTE 预编译产物（libvte-2.91-0.dll + 头文件 + pkgconfig）
├── vcxsrv/                   VcXsrv X Server 运行时（SSH X11 转发用）
├── 编译说明.md               完整编译、打包、排错与升级流程
├── 与官方原版差异说明.md       逐文件改动清单及原因
└── README.md
```

`Remmina/` 与 `vte-install/` 必须保持同级：`packaging/rebuild.sh` 通过相对路径定位 VTE 与 VcXsrv，`vte-2.91.pc` 已改为 `${pcfiledir}` 可重定位路径，因此整个目录可整体移动。

## 快速开始

### 安装

仓库不随附安装包（单文件约 100 MB，超出常规仓库分发建议），请按下方步骤自行生成，或查看本仓库 Releases 页面。生成后：

```powershell
# 静默安装到 D 盘
Remmina-1.4.44-win64-setup.exe /S /D=D:\Remmina
```

默认安装到 `C:\Program Files\Remmina`（需管理员权限）。安装器组件页可勾选 Core（必选，含 SSH/SFTP）、RDP、VNC、SPICE、Secret store、VcXsrv。

应用完全可重定位：`remmina.exe` 启动时会把工作目录切到自身所在目录，所有图标、翻译、插件、CA 证书、OpenSSL LEGACY 模块和 VcXsrv 都按相对路径查找。**不要单独移动 `remmina.exe`**，否则资源会找不到。

### 从源码构建

环境：Windows x86_64 + [MSYS2](https://www.msys2.org/) clang64 工具链（GTK3、FreeRDP ≥ 3.33.1、OpenSSL、ffmpeg、libssh、VNC/SPICE、NSIS 等，完整清单见《编译说明.md》）。

在 **MSYS2 CLANG64** 终端执行：

```bash
cd /d/ab152/Documents/remmina-for-windows/Remmina
bash packaging/rebuild.sh --no-install    # 去掉 --no-install 则编译后自动安装测试
```

脚本会自动关闭正在运行的 remmina、重新编译、收集 DLL 依赖闭包、生成 NSIS 安装包。`vte-install/` 已包含预编译 VTE，通常无需重编；仅修改 `vte-src/` 补丁时才需要按《编译说明.md》第四节重建。

## 与上游的差异

上游基线：`7ac2b47`（Remmina 1.4.44）与 GNOME VTE 0.68.0。主要改动集中在：

| 领域 | 关键文件 |
|---|---|
| Winsock / 路径 / 托盘 / 资源 | `src/remmina.c`、`src/remmina_ssh.c`、`src/remmina_icon.c`、`src/remmina_file*.c` |
| RDP 输入法门控与键位映射 | `plugins/rdp/rdp_event.c`、`plugins/rdp/rdp_plugin.c` |
| VNC 输入法门控 | `plugins/vnc/vnc_plugin.c` |
| Windows 凭据保存 | `plugins/secret/src/wincred_plugin.c` |
| POSIX 兼容层 | `win32-compat/`、`vte-compat/` |
| CMake Windows 分支与打包 | `CMakeLists.txt`、`packaging/` |

逐处改动及原因见 **[《与官方原版差异说明.md》](./与官方原版差异说明.md)**；编译参数、排错与升级流程见 **[《编译说明.md》](./编译说明.md)**。

## 上游同步

已配置每周自动检查 Remmina 上游（`https://gitlab.com/Remmina/Remmina.git`）稳定版标签。发现新版本时会重新套用本仓库补丁、编译验证并更新版本号。**绝不会向官方 remote 推送任何改动。**

本地 `Remmina/.git-upstream` 与 `vte-src/.git-upstream` 保留了指向官方上游的完整 git 历史（改名为 `.git-upstream` 是为了避免嵌套仓库干扰本仓库发布）。需要访问时请用辅助脚本，执行完会自动还原：

```bash
bash scripts/upstream.sh Remmina fetch --tags origin
bash scripts/upstream.sh Remmina tag --sort=-version:refname | head
```

## 已知限制

- 非官方构建，未经上游测试，不提供上游支持。
- clang64 仓库无 GTK3 版 VTE 包，依赖随仓库提供的 `vte-install/` 预编译产物。
- `exec` 插件未移植（Windows 下只保留 RDP/SSH/SFTP/VNC/SPICE）。
- RDP 许可需要目标环境满足 Windows 策略要求（VBS / Credential Guard / Hello 相关设置为系统侧配置，非代码可解决）。

## 许可与合规

本 Windows 移植版本身采用 **GPL-2.0-or-later**（与 Remmina 上游一致，见 `Remmina/COPYING`）。仓库与安装包中同时分发了多个上游组件，各自许可如下：

| 组件 | 许可 | 许可文本位置 |
|---|---|---|
| Remmina 1.4.44 | GPL-2.0-or-later | `Remmina/LICENSE`、`Remmina/COPYING` |
| VTE 0.68 | LGPL-3.0-or-later / GPL-3.0-or-later | `vte-src/COPYING.LGPL3`、`vte-src/COPYING.GPL3` |
| OpenSSL（随包 LEGACY provider） | OpenSSL / SSLeay 双许可 | `Remmina/LICENSE.OpenSSL` |
| VcXsrv | GPLv3（SourceForge 官方标注；X.Org 部分为 MIT 类许可） | `vcxsrv/COPYING`、`vcxsrv/bitmaps/COPYING` |
| 其他随包第三方库 | 各自许可 | 见下方说明 |

完整的第三方许可说明见 **[THIRD-PARTY-LICENSES.md](./THIRD-PARTY-LICENSES.md)**；安装包内附 `LICENSE.txt`（GPLv2 全文）与 `THIRD-PARTY-LICENSES.txt`。

本仓库仅包含为 Windows 平台所做的适配改动、构建脚本与依赖二进制；所有上游版权归各自作者所有。分发安装包时请遵守上述各组件的许可条款，特别是 GPLv2/GPLv3 关于**提供对应源码**的要求。

## 致谢

[Remmina](https://www.remmina.org/) · [GNOME VTE](https://wiki.gnome.org/Apps/Terminal/VTE) · [VcXsrv](https://sourceforge.net/projects/vcxsrv/) · [MSYS2](https://www.msys2.org/) · [FreeRDP](https://www.freerdp.com/)

## 声明

本软件的源代码是在Workbuddy+Hy4 Flash大模型辅助下完成，本人已对功能进行了审查，但仍不能确保部分功能存在bug或未适配的情况。

如果有更好的解决方法，欢迎提交issue或PR。
