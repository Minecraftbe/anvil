# Anvil · Material Design

**English** · [简体中文](README.zh.md)

[![Upstream release](https://img.shields.io/github/v/release/happy-dwarf-team/anvil?label=upstream%20release)](https://github.com/happy-dwarf-team/anvil/releases/latest)
[![License: MIT](https://img.shields.io/github/license/happy-dwarf-team/anvil)](LICENSE)

[Anvil](https://github.com/happy-dwarf-team/anvil) loads plugins for Europa Universalis IV.
This personal fork gives Anvil Manager a **Material Design** interface with a collapsible
sidebar and Noto Sans typography.

The desktop Manager replaces its native **Dear ImGui** interface with **WebView2**.
All HTML, CSS and JavaScript ship inside `AnvilManager.exe`, so the interface works offline.
The in-game panel follows upstream's Dear ImGui design. Plugin loading, permissions and
updates follow the upstream C++ implementation.

> [!TIP]
> **[Build the Material Design Manager](docs/material-design.md#build-the-webview2-manager)**
> from the [`material-design`](https://github.com/Minecraftbe/anvil/tree/material-design) branch.
> The default branch `main` tracks upstream. The release badge links to the original Manager.

## Manager comparison

Both screenshots show the same sample plugin at 1200 × 800. In this fork, **Play EU4**
moves to the top right. Press `Ctrl+B` to collapse the sidebar and give plugin settings more room.

| Upstream 1.29.0 · Dear ImGui | This branch · Material Design |
| --- | --- |
| ![Upstream Plugins page with Tuning selected](docs/images/manager/upstream-en.png) | ![Dark theme with Tuning selected and module switches in the details pane](docs/images/manager/material-en.png) |

Open **Appearance** to preview light, dark or system themes, choose an accent color
and adjust the font, weight and size.

![Appearance page with the light theme, lavender accent and Noto Sans preview](docs/images/manager/appearance-en.png)

## What you get

Anvil loads plugins through `version.dll` in the game folder **without modifying `eu4.exe`**.
Plugins can speed up EU4, add features or help modders. Steam updates and "Verify integrity
of game files" keep working. Without `version.dll`, the game starts vanilla.

- **Anvil Manager** installs Anvil and plugins, turns them on and off, times game starts and
  copies a ready-made problem report. Press `Ctrl+B` to toggle the sidebar. Open
  **Appearance** to change the theme, accent, font, size and weight.
- **The in-game panel** lets you manage plugins, read logs and crash reports, and restart the
  game. Press `Ctrl+Shift+F12` or click the Anvil badge in the main menu or Esc menu to open it.
  The Manager's appearance settings apply only to the desktop window.
- **Plugin approvals** are required for plugins bundled with mods. In ironman and multiplayer,
  plugins that change the game stay off unless you allow them. If you turn on **Approve from
  the team's list** (off by default), the Manager and the game fetch the list from GitHub
  at startup and approve the listed versions for you. This check sends no plugin list to GitHub.
- **Tools for modders** include limits on repeated lines in `error.log`, a script errors panel,
  an inspector for flags and variables, a script profiler, map modes from text files and live
  model reload.
- **Crash reports** name the plugins involved. After repeated failed starts, Anvil enters safe mode.
- **Update rollback** is available from 1.29. Anvil keeps the previous version and restores it
  if the new one fails to start twice. Use **Go back to…** in the Manager to restore it manually.

[Documentation](https://anvil.happydwarf.dev) ·
[Using Anvil](https://anvil.happydwarf.dev/docs/using-anvil/) ·
[Is it safe?](https://anvil.happydwarf.dev/docs/safety/) ·
[Multiplayer and ironman](https://anvil.happydwarf.dev/docs/multiplayer-ironman/)

## Requirements

- Use 64-bit Windows with EU4 1.37.5 on Steam or 1.37.5.2 or 1.37.5.0 on GOG.
- A plugin that uses game addresses loads only on the builds it lists.
- The redesigned desktop Manager needs the [Microsoft Edge WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/).
  The game and its in-game panel run without it.

## Install

[Build the Material Design Manager](#building) or download the original `AnvilManager.exe` from the
[latest upstream release](https://github.com/happy-dwarf-team/anvil/releases/latest).
Run the EXE and click **Install Anvil**. It finds the game through Steam or GOG.
For a manual installation, extract the upstream `anvil-windows-x64.zip` into the game folder.

From 1.29, Anvil asks how to handle updates. You can change this under **Updates**.

- **Tell me** checks the upstream repository for Anvil and catalog plugin updates
  (`catalog/plugins.json`). Downloads wait until you choose **Update now** or, for a plugin,
  **Update at the next start**.
- **Off** disables automatic checks.
- **Automatic**, when available, downloads a release signed by the Anvil team and uses it
  from the next start. Catalog plugins still wait for your click.

To move from 1.28 or older, run the newer Manager once
([Update Anvil](https://anvil.happydwarf.dev/docs/install/#update-anvil)).

Upstream binaries lack Windows code signatures, so SmartScreen may ask once. Each upstream release has
`SHA256SUMS.txt` and a build attestation
(`gh attestation verify <file> --repo happy-dwarf-team/anvil`). The
[install guide](https://anvil.happydwarf.dev/docs/install/) covers GOG, Proton, replacing EU4DLL,
updating and uninstalling.

## Plugins

| Plugin | What it does |
| --- | --- |
| [Bellows](https://github.com/happy-dwarf-team/bellows) | Faster start-up and simulation, with no change to game files or rules ([Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3823747170)) |
| [Tongs](https://github.com/happy-dwarf-team/tongs) | Scripts and AI agents control a running game ([Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3826695093)) |
| [Hamweard](https://github.com/happy-dwarf-team/hamweard) | Back to the main menu without restarting the game ([Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3832650792)) |
| [Mei](https://github.com/happy-dwarf-team/mei) | Chinese, Japanese and Korean text for translation mods ([Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3832685486)) |

The Manager's Catalog tab installs them. More in the
[plugin catalog](https://anvil.happydwarf.dev/plugins/).

## Help

- Start with [Troubleshooting](https://anvil.happydwarf.dev/docs/troubleshooting/). No badge in
  the main menu and no `anvil/anvil.log` means Windows did not load Anvil.
- Ask questions in `#help-and-bugs` on the team's [Discord](https://discord.happydwarf.dev/).
- For an upstream bug, use **Copy a problem report** on the Manager's **Log** page and paste
  it into an [issue](https://github.com/happy-dwarf-team/anvil/issues/new/choose). Report bugs
  in individual plugins to their authors.
- Report security problems privately as described in [SECURITY.md](SECURITY.md).

## Writing plugins

Start from the [plugin template](https://github.com/happy-dwarf-team/anvil-plugin-template) and the
[author docs](https://anvil.happydwarf.dev/docs/plugins/overview/). The C API is in
[`anvil_plugin.h`](include/anvil/anvil_plugin.h), the C++20 wrapper in
[`anvil.hpp`](include/anvil/anvil.hpp) and the Rust crates in [`sdk/rust`](sdk/rust).
See the [examples](examples) and [design notes](docs/design.md).

## Building

For the fork's Manager on Visual Studio 2026, run [Build-Manager.ps1](Build-Manager.ps1)
in PowerShell 7. CMake fetches the pinned WebView2 SDK from NuGet during the
first configuration. All front-end assets build with CMake alone. GitHub Actions is
disabled on this fork. See the [branch guide](docs/material-design.md) for setup and syncing.

For a manual build with Visual Studio 2022 (or Build Tools), install the C++ workload,
CMake 3.25 or newer and Git. Run these commands from the repository root.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --component anvil --prefix dist   # version.dll + anvil/ layout
```

The build also makes `anvil.exe`, the authors' tool (`anvil gen`, `anvil check`, `anvil port`,
`anvil load-test`, documented in the [manifest reference](https://anvil.happydwarf.dev/docs/plugins/manifest/)).
[CONTRIBUTING.md](CONTRIBUTING.md) covers the Rust workspace, tests, commits and releases.

## License

MIT, see [LICENSE](LICENSE). Anvil is an unofficial community project, not affiliated with or
endorsed by Paradox Interactive.
