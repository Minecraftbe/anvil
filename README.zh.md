# Anvil · Material Design

[English](README.md) · **简体中文**

[![上游版本](https://img.shields.io/github/v/release/happy-dwarf-team/anvil?label=upstream%20release)](https://github.com/happy-dwarf-team/anvil/releases/latest)
[![MIT 许可证](https://img.shields.io/github/license/happy-dwarf-team/anvil)](LICENSE)

这是《欧陆风云 IV》插件加载器 [Anvil](https://github.com/happy-dwarf-team/anvil) 的个人定制版。
桌面管理器 Anvil Manager 采用 **Material Design** 风格，配有可折叠侧边栏，默认使用 Noto Sans 字体。

原版管理器用 **Dear ImGui** 绘制原生界面，新版改用 **WebView2**。
HTML、CSS 和 JavaScript 都打包在 `AnvilManager.exe` 中，界面可以离线使用。
游戏内面板沿用上游的 Dear ImGui 界面，插件加载、权限管理和更新逻辑也与上游保持一致。

> [!TIP]
> **[构建 Material Design 版管理器](docs/material-design.md#build-the-webview2-manager)**
> 时，请使用 [`material-design`](https://github.com/Minecraftbe/anvil/tree/material-design) 分支。
> 默认分支 `main` 与上游同步，页首的版本徽章指向上游原版。

## 管理器界面对比

两张图都在 1200 × 800 的窗口中选中了同一个示例插件。本分支将「开始游戏 EU4」移到右上角，
按 `Ctrl+B` 可以收起侧边栏，给插件设置留出更多空间。

| 上游 1.29.0 · Dear ImGui | 本分支 · Material Design |
| --- | --- |
| ![上游插件页选中了 Tuning](docs/images/manager/upstream-zh-Hans.png) | ![深色主题下的插件页，右侧显示 Tuning 详情和模块开关](docs/images/manager/material-zh-Hans.png) |

打开「外观」可预览浅色、深色或跟随系统的主题，选择主题色，并调整字体、字重和字号。

![外观页展示浅色主题、薰衣草紫主题色和 Noto Sans 字体预览](docs/images/manager/appearance-zh-Hans.png)

## 主要功能

Anvil 通过游戏目录下的 `version.dll` 加载插件，**无需修改 `eu4.exe`**。
插件可以加快游戏运行速度、添加新功能，也能帮助模组作者调试。
Steam 更新和“验证游戏文件的完整性”照常可用。没有 `version.dll` 时，游戏按原版启动。

- **桌面管理器**可以安装 Anvil 和插件、启用或停用插件、测量游戏启动时间，还能一键复制问题报告。
  按 `Ctrl+B` 可展开或收起侧边栏。在“外观”中可以调整主题、主题色、字体、字号和字重。
- **游戏内面板**可以管理插件开关和设置、查看日志与崩溃报告、重启游戏。
  按 `Ctrl+Shift+F12` 即可打开，也可以点击主菜单或 Esc 菜单中的 Anvil 徽标。管理器的“外观”设置仅对桌面窗口生效。
- **插件批准**由你决定。模组自带的插件需要先获批准才能加载。铁人模式和多人游戏默认停用会改变游戏玩法的插件，除非你明确允许。
  “按团队名单批准”默认关闭。开启后，管理器和游戏会在启动时从 GitHub 获取团队名单，自动批准名单中的版本。检查时不会向 GitHub 发送你的插件清单。
- **模组开发工具**可以限制 `error.log` 中重复内容的写入次数、查看脚本错误、检查标志和变量、分析脚本性能，还支持从文本文件定义地图模式和实时重载模型。
- **崩溃报告**会列出涉及的插件。连续多次启动失败后，Anvil 会进入安全模式。
- **版本回退**从 1.29 起可用。Anvil 会保留上一版。如果新版连续两次启动失败，Anvil 会自动回退。你也可以在管理器中点击“退回到…”手动恢复。

[项目文档](https://anvil.happydwarf.dev) ·
[使用指南](https://anvil.happydwarf.dev/docs/using-anvil/) ·
[安全说明](https://anvil.happydwarf.dev/docs/safety/) ·
[多人游戏与铁人模式](https://anvil.happydwarf.dev/docs/multiplayer-ironman/)

## 运行要求

- 使用 64 位 Windows，游戏版本为 EU4 1.37.5（Steam 版），或 GOG 版 1.37.5.2、1.37.5.0。
- 依赖游戏内存地址的插件只会在其声明支持的游戏版本上加载。
- 新版桌面管理器需要 [Microsoft Edge WebView2 运行时](https://developer.microsoft.com/microsoft-edge/webview2/)。游戏和游戏内面板无需 WebView2。

## 安装

你可以[自行构建 Material Design 版管理器](#构建)，也可以从[上游发布页](https://github.com/happy-dwarf-team/anvil/releases/latest)下载原版 `AnvilManager.exe`。
运行管理器，它会通过 Steam 或 GOG 查找游戏。点击“安装 Anvil”即可。手动安装时，将上游的 `anvil-windows-x64.zip` 解压到游戏目录。

从 1.29 起，Anvil 会询问你希望如何更新。之后可以在“更新”中调整。

- 选择**仅通知**时，Anvil 会从上游仓库检查自身和目录中插件的更新（`catalog/plugins.json`）。点击“立即更新”或为插件选择“下次启动时更新”后才会下载。
- 选择**关闭**后，Anvil 会停止自动检查更新。
- 若**自动**选项可用，选中后 Anvil 会下载团队签名的版本，在下次启动时生效。目录中的插件仍需你确认后才会更新。

从 1.28 或更早版本升级时，运行一次新版管理器即可。详见[更新 Anvil](https://anvil.happydwarf.dev/docs/install/#update-anvil)。

上游发布的程序没有 Windows 代码签名，首次运行时 SmartScreen 可能会弹出提示。
每个上游版本都附有 `SHA256SUMS.txt` 和构建证明，可用 `gh attestation verify <file> --repo happy-dwarf-team/anvil` 验证构建证明。
[安装指南](https://anvil.happydwarf.dev/docs/install/)还介绍了 GOG、Proton、替换 EU4DLL、更新和卸载。

## 插件

| 插件 | 功能 |
| --- | --- |
| [Bellows](https://github.com/happy-dwarf-team/bellows) | 加快启动和游戏模拟速度，保留原有游戏文件和规则（[创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3823747170)） |
| [Tongs](https://github.com/happy-dwarf-team/tongs) | 让脚本和 AI 智能体控制正在运行的游戏（[创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3826695093)） |
| [Hamweard](https://github.com/happy-dwarf-team/hamweard) | 无需重启游戏即可返回主菜单（[创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3832650792)） |
| [Mei](https://github.com/happy-dwarf-team/mei) | 为翻译模组提供中、日、韩文显示支持（[创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3832685486)） |

在管理器的“目录”页就能安装这些插件。更多插件见[插件目录](https://anvil.happydwarf.dev/plugins/)。

## 获取帮助

- 先查阅[故障排查指南](https://anvil.happydwarf.dev/docs/troubleshooting/)。如果主菜单没有 Anvil 徽标，也没有生成 `anvil/anvil.log`，说明 Windows 没有加载 Anvil。
- 使用问题可以在上游团队的 [Discord](https://discord.happydwarf.dev/) 频道 `#help-and-bugs` 中提问。
- 如果是上游程序的问题，在管理器的“日志”页点击“复制问题报告”，将报告粘贴到上游的 [Issue](https://github.com/happy-dwarf-team/anvil/issues/new/choose) 中。单个插件的问题请向该插件的作者反馈。
- 安全问题请按 [SECURITY.md](SECURITY.md) 中的说明私下报告。

## 开发插件

可以从[插件模板](https://github.com/happy-dwarf-team/anvil-plugin-template)和[开发文档](https://anvil.happydwarf.dev/docs/plugins/overview/)入手。
C 接口见 [`anvil_plugin.h`](include/anvil/anvil_plugin.h)，C++20 封装见 [`anvil.hpp`](include/anvil/anvil.hpp)，Rust 包位于 [`sdk/rust`](sdk/rust)。
另可参考[示例](examples)和[设计文档](docs/design.md)。

## 构建

使用 Visual Studio 2026 时，在 PowerShell 7 中运行 [Build-Manager.ps1](Build-Manager.ps1) 即可构建本分支的管理器。
首次配置时，CMake 会从 NuGet 获取项目指定版本的 WebView2 SDK。前端资源也由 CMake 直接打包。
本仓库已停用 GitHub Actions。环境准备与同步上游的步骤见[分支指南](docs/material-design.md)。

使用 Visual Studio 2022 或 Build Tools 手动构建时，请先安装 C++ 工作负载、CMake 3.25 或更高版本以及 Git，然后在仓库根目录运行以下命令。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --component anvil --prefix dist   # version.dll + anvil/ layout
```

完整构建还会生成供插件作者使用的 `anvil.exe`。有关 `anvil gen`、`anvil check`、`anvil port` 和 `anvil load-test` 的用法，请参阅[清单参考](https://anvil.happydwarf.dev/docs/plugins/manifest/)。
[CONTRIBUTING.md](CONTRIBUTING.md) 介绍了 Rust 工作区、测试、提交和发布流程。

## 许可证

本项目采用 [MIT 许可证](LICENSE)。Anvil 是由社区独立开发的非官方项目，与 Paradox Interactive 无隶属关系，也未获得其背书。
