# Material Design branch guide

| Ref | Purpose |
| --- | --- |
| `origin/main` | Default branch of Minecraftbe/anvil. Use GitHub **Sync fork → Update branch** to follow happy-dwarf-team/anvil. Keep the upstream tree and commit history intact. |
| `origin/material-design` | All fork development, UI commits, documentation and workflow changes. Use this branch for local work. |
| `upstream/main` | Read-only comparison with happy-dwarf-team/anvil. Never push upstream. |

The default branch shows the upstream README and AGENTS.md. Switch to
`material-design` before working on the fork. GitHub Actions is **disabled for
the entire fork**, including manual builds. Upstream main has push-triggered
release and build jobs and scheduled workflows. The disabled files on this
branch cannot protect main. Keep the repository setting off when syncing.

## Start a new checkout

Use PowerShell 7. This clone already has both remotes.

```powershell
git clone --branch material-design https://github.com/Minecraftbe/anvil.git anvil
Set-Location anvil
git remote add --no-tags -t main upstream https://github.com/happy-dwarf-team/anvil.git
git fetch upstream
git status -sb
```

## Build the WebView2 Manager

The fork uses one desktop executable. The offline UI, the installed-version
package and the plugin catalog are separate resources inside it. A current
[Microsoft Edge WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/)
is required to display the Manager. The runtime stays on the system and its
size is excluded from EXE measurements. The game and in-game panel do not
start WebView2. GitHub Actions stays disabled.

Use **PowerShell 7**, **Visual Studio 2026** with the x64 C++ workload,
Git and a CMake version that supports the Visual Studio 18 2026 generator.
Run from the repository root. The existing build helper configures a new
build directory when needed, then builds the Manager and its package.

```powershell
git branch --show-current
& .\Build-Manager.ps1
Get-Item .\build-vs2026\tools\manager\Release\AnvilManager.exe
```

The equivalent commands and targeted verification are below. The first
configuration downloads the repository's build dependencies, including the
SHA-256-pinned WebView2 SDK 1.0.3405.78. Only its static loader links into
the EXE. Editing the web assets retriggers the resource build automatically.

```powershell
cmake -S . -B build-vs2026 -G 'Visual Studio 18 2026' -A x64
cmake --build build-vs2026 --config Release --target anvil_manager --parallel
cmake --build build-vs2026 --config Release --target anvil_manager_tests anvil_ui_model_tests anvil_ui_widgets_tests anvil_i18n_tests --parallel
ctest --test-dir build-vs2026 -C Release -R '^anvil_(manager_tests|manager_check_package|ui_model_tests|ui_widgets_tests|i18n_tests)$' --output-on-failure
```

The `manager_check_package` test verifies the embedded package, catalog and
compressed HTML resource without starting the browser. For a visual check,
use the [offline capture instructions](../tools/manager/README.md#offline-previews).
Keep snapshots, SDK files and Release binaries under the ignored build directory.

### What to review after a sync

| Area | Files and responsibilities |
| --- | --- |
| Desktop visuals | `tools/manager/web/` contains the HTML template, CSS, JavaScript controls, original SVG artwork, icons and CMake bundler. |
| Window | `tools/manager/app/main.cpp`, `web_host.*` and `window_chrome.*` host one private WebView2 document, forward window changes and capture previews. |
| UI state and actions | `web_view.*`, `ui.hpp`, `web_plugins.cpp` and the page presenters describe controls and validate replies against the active page and dialog. Keep file operations, approvals, downloads and launch decisions in C++. |
| In-game UI | Keep `plugins/anvil-overlay/` and ImGui rendering in `src/ui/` aligned with upstream. Scope Material styling and appearance preferences to the desktop Manager. |
| Shared UI | `src/ui/` shares plugin facts, prompt content and log filtering between the Manager and the ImGui overlay. `src/i18n/` supplies the translations and the overlay's font subsets. |
| Packaging and tests | `tools/manager/CMakeLists.txt`, `app/manager.rc.in`, the root CMake targets and `tests/manager_web_tests.cpp` cover the resource, loader and event checks. |

Review upstream changes to the plugin and update presenters in both renderers.
Preserve the existing folder checks, read-only states, action ordering and
confirmation conditions. The Manager still uses the same `manager.toml` keys.

After merging a synced `origin/main`, check the overlay, palette and font
loader for drift. In the widget headers the shared declarations live in
`src/ui/view_types.hpp` so WebView2 can use them without linking ImGui.
Keep the widget drawing code identical to upstream.

```powershell
git diff --exit-code origin/main -- plugins/anvil-overlay src/ui/imgui_colors.hpp src/ui/fonts.hpp
git diff origin/main -- src/ui/forge_widgets.hpp src/ui/plugin_widgets.hpp src/ui/view_types.hpp
```

## Bring a GitHub sync into the UI branch

Start with a clean working tree. Keep local build output out of Git. Stop on
any failure. The fetch into local main below permits fast-forwards only and
leaves the UI branch checked out.

```powershell
git switch material-design
git status -sb
git remote -v
git fetch --no-tags origin
git fetch --no-tags upstream
git rev-list --left-right --count upstream/main...origin/main
```

Expect `0 0`. If upstream is ahead, sync the fork on GitHub and fetch again.
If the fork has unique commits on main, inspect them before proceeding.

```powershell
git fetch --no-tags origin refs/heads/main:refs/heads/main
git merge --ff-only origin/material-design
git log --oneline HEAD..origin/main
git diff --stat HEAD...origin/main
git merge --no-ff --no-commit origin/main
```

If already up to date, skip the merge commit. Otherwise review the upstream
changes, preserve gameplay behavior and reconcile the UI separately. Check
AGENTS.md, README.md and every workflow for newly introduced triggers. Resolve
conflicts individually and stage only the resolved paths. Use `git merge --abort`
to cancel an in-progress merge. Review the staged result before committing.

```powershell
git diff --cached --stat
git diff --cached --check
git diff --cached
git commit
git diff --check origin/material-design HEAD
git remote get-url --push origin
git push origin material-design
```

In the commit editor, include the upstream range, affected areas, resolutions and checks. For local,
unpublished commits on a private topic branch, use `git rebase origin/material-design`
after fetching. Resolve conflicts and run `git rebase --continue`, or cancel with
`git rebase --abort`. Rebasing published UI history changes commit IDs and
requires separate approval. The migration exception has expired.

## Branch rename and cleanup

GitHub renamed the UI branch to `material-design` at `9fe4f1a`. On Windows
the local rename used a temporary name to change case. The origin fetch rule
and tracking branch now use lowercase. The old `feat/material-ui` branch had
zero unique commits. Its tip `74ff591` remains an ancestor of the UI branch.
Both the local and remote branch names were removed.

```powershell
git branch -avv
git config --get-all remote.origin.fetch
git ls-remote --heads origin
git merge-base --is-ancestor 74ff591 origin/material-design
```

The commands below preserve the original branch spelling for historical accuracy.

## Migration record

The split preserved 23 commits from the former remote main and two additional
local UI commits. Original commit IDs remain reachable on Material-Design.
The following commands document the one-time migration. **Do not replay them.**

```powershell
git switch -c Material-Design
git fetch --no-tags https://github.com/happy-dwarf-team/anvil.git refs/heads/main:refs/remotes/upstream/main
git add tools/manager/app/manager_app.cpp tools/manager/app/sidebar.cpp tools/manager/app/sidebar.hpp
git diff --cached --check
git commit -m "style(manager): distinguish active navigation icons and elevate the play button" -m "Update the Manager drawer and compact rail, including the icon renderer and Play button presentation. Keep launch conditions and navigation targets unchanged."
git diff --check upstream/main HEAD
git push -u origin Material-Design
git ls-remote origin refs/heads/Material-Design
```

Before changing main, the owner authorized disabling Actions. The repository
API received `PUT /repos/Minecraftbe/anvil/actions/permissions` with
`{"enabled":false}`. A GET confirmed the setting. The original clone fetched
only main, so a second fetch rule was added for the development branch.

```powershell
git remote set-branches --add origin Material-Design
git remote add --no-tags -t main upstream https://github.com/happy-dwarf-team/anvil.git
git fetch --no-tags origin
git fetch --no-tags upstream
git merge-base --is-ancestor main origin/Material-Design
git merge-base --is-ancestor origin/main origin/Material-Design
git merge-base --is-ancestor feat/material-ui origin/Material-Design
```

The owner approved one guarded update of main. The remote UI tip was verified
at `aacec15` and upstream at `e037c75`. The exact old remote and local tips
below protected against intervening edits. The default branch remained main.

```powershell
git push --force-with-lease=refs/heads/main:1de71e87d68c15ab23ad5dc22e7c9d066e432b85 origin e037c7585215b95d12727842eda21b90cd3c5a68:refs/heads/main
git update-ref -m 'Align local main with upstream after preserving UI work' refs/heads/main e037c7585215b95d12727842eda21b90cd3c5a68 2878e865d2a726c8d363d4c138e4377d56b2074b
git ls-remote --symref origin HEAD refs/heads/main refs/heads/Material-Design
git branch -vv
```

## What moved at the original branch split

| Area | Affected paths and behavior |
| --- | --- |
| Manager | `tools/manager/app/` and `tools/manager/CMakeLists.txt` cover the shell, status header, install and update presentation, sidebar, caption, Appearance page, DirectWrite fonts, DPI and local preferences. |
| Shared UI | `src/ui/{fonts,forge_widgets,imgui_colors,plugin_widgets}.hpp` cover CJK fallback, palettes, controls and typography. |
| Overlay | The temporary theme switch in `plugins/anvil-overlay/src/ui.cpp` was later removed to follow upstream. |
| Localization | `src/i18n/translations/zh-Hans.toml` contains Simplified Chinese labels. |
| Operations | `.github/workflows/` retains the manual build definition and disabled auxiliary workflows. Repository-wide Actions remains off. |
| Guidance | `AGENTS.md`, `README.md` and `docs/` describe the fork and its maintenance. |

The split changed refs and repository settings. It did not modify local
`manager.toml`, game files, loader behavior or build output. The last two
UI commits at migration had source review only. No build or screenshot was run.

To inspect the original 32-file change set or a specific commit, use the
immutable migration endpoints.

```powershell
git log --reverse --oneline e037c75..aacec15
git diff --name-status e037c75 aacec15
git show --stat 2878e86
git show --stat aacec15
```
