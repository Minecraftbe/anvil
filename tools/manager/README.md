# AnvilManager.exe

The desktop installer and management tool (design §15). The fork keeps the
testable core in `src/` and the Win32 application and page presenters in
`app/`. The HTML, CSS, JavaScript, icons and illustration in `web/` ship
inside the EXE. See the [build instructions](../../docs/material-design.md#build-the-webview2-manager).

## Window and events

`web_host.cpp` loads the compressed resource into a private WebView2 controller.
The first navigation opens the document in memory. Its content policy allows
the embedded script and stylesheet, with a fresh nonce at each start. It
needs no HTTP server, Node installation or remote assets. The runtime uses
`%LOCALAPPDATA%\Anvil\WebView2` for its browser data.

The C++ presenters in `app/` send text and numbered controls through
`web_view.cpp`. The page creates DOM elements and assigns their text. It
replies with a revision, a control number and an optional field value.
The Manager checks the current view, dialog, disabled states and control
signature before dispatching one action. Native pickers, ZIP handling,
plugin approvals, install plans, update logic and launching remain in C++.
The in-game panel uses the same plugin model in its ImGui renderer.

## Navigation and fonts

Use the menu button or **Ctrl+B** to toggle the left rail. Wide windows keep
the choice while the Manager is open. Below 53 times the configured font
size, the rail uses icons and the menu opens over the page. Choose a page,
click outside the menu or press **Esc** to close it. Arrow keys, **Home**
and **End** move focus between available destinations. Press **Enter** or
**Space** to select one.

The default family is [Noto Sans](web/fonts/README.md) at 19 px and weight
400. The EXE includes the variable Latin face and its license. Chinese,
Japanese and Korean text uses the regional Noto Sans face when available
and otherwise falls back to Windows UI fonts. The Manager honours an
existing font choice. Change it under **Appearance → Typography**.

## Offline previews

Build the Manager and the command-line tool in Release first. Use a fresh
output directory for the screenshot fixture. The generator replaces its
output tree and uses a stand-in executable. Never point it at a game folder.

```powershell
cmake --build build-vs2026 --config Release --target anvil_manager anvil --parallel
$fixture = Join-Path $PWD ('build-vs2026/preview-' + [guid]::NewGuid())
python -I tools/manager/screenshots/fixture.py build-vs2026 $fixture
if ($LASTEXITCODE -ne 0) { throw 'Could not prepare the UI fixture' }
$exe = '.\build-vs2026\tools\manager\Release\AnvilManager.exe'
$options = '--screenshot "{0}/images" --game "{0}/game" --build eu4-1.37.5-steam-win64 --select tuning --lang zh-Hans --width 1265 --height 810 --scale 100 --theme light --accent lavender --font "Noto Sans" --font-size 19 --weight 400' -f $fixture
$run = Start-Process -FilePath $exe -ArgumentList $options -WindowStyle Hidden -Wait -PassThru
if ($run.ExitCode -ne 0) { throw "Screenshot failed ($($run.ExitCode))" }
Get-ChildItem -LiteralPath "$fixture/images" -Filter '*.png'
```

Each tab produces a PNG of the WebView2 client area. Add `--tab Appearance`
for one page, or `--tab Plugins --dialog approve --origin blocked --select sieges`
to check a warning. Use the latter selection in place of `--select tuning`.
Try `--scale 150`, a compact 720 × 480 viewport and both light and dark
themes. The preview uses temporary appearance values, skips network checks
and does not save Manager preferences or write to the game folder.
The fixture intentionally changes some plugin manifests, so the repair
notice on Overview is expected.

## Driving it from automated tests

Tests can run install, plugin zips and uninstall with window messages only,
without focus and without moving the cursor (issue #106):

- The Manager speaks the language of EU4's settings, or the Chinese,
  Japanese or Korean of Steam or Windows, so labels and their
  positions differ by language. Start it with `--lang en` for the English
  layout (the Manager's own language: a game it starts does not get it), or
  with `ANVIL_LANGUAGE=en` in its environment for the Manager and the game it
  starts, or point `userdir.txt` in the copy at a folder whose `settings.txt`
  sets `language` to test another one.
- Start it on a copy of a game folder: `AnvilManager.exe --game <copy>`. It
  remembers the folder in `%LOCALAPPDATA%\Anvil\manager.toml`. Use a separate
  test account for interactive tests to preserve the player's settings.
- Click with posted messages to its window: `WM_MOUSEMOVE`, then
  `WM_LBUTTONDOWN` and `WM_LBUTTONUP`, with `lParam` in client coordinates
  (physical pixels in the per-monitor DPI-aware window). The host forwards
  posted mouse messages into the child window at that point. Wait for the
  page to load and keep the window unminimized.
- Install, uninstall and plugin ZIP confirmations open in a modal HTML dialog.
  Check the current labels, geometry and enabled state before each action.
  Escape cancels a confirmation and returns focus to the invoking control
  when it is still present.
- "Install a plugin from a zip..." opens the system's open-file dialog (a
  `#32770` window of the same process). Set the path with `WM_SETTEXT` on the
  `Edit` inside the file name box (control id `0x47C`) and post `WM_COMMAND`
  `IDOK` to the dialog.
- The Benchmark tab without the game: copy `anvil_manager_tests.exe` as
  `eu4.exe` into the folder. Started with `ANVIL_BENCHMARK` in its
  environment, it plays a game that writes the core's start record with a
  stub participant and quits after 2 s (`fake_benchmark_game` in
  `tests/manager_benchmark_tests.cpp`). The folder's `eu4.exe` is then an
  unknown build, so `anvil-game` does not load and the setup's checks fail:
  a real series needs the game.
