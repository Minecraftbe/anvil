# CJK fonts for the in-game overlay

The overlay draws Latin text with Segoe UI from Windows or ImGui's own font.
`fonts.rc` links these four subsets into `anvil_overlay.dll` and `anvil_i18n_tests.exe`.
ImGui merges the player's language into the Latin font and rasterizes each glyph
on demand. The WebView2 Manager uses installed Windows fonts and language-specific
fallbacks. It carries the overlay in its installation package and needs no second
copy of the subsets for its own window.

| File | Language | Face of Source Han Sans 2.005R |
| --- | --- | --- |
| `anvil-cjk-sc.otf` | Simplified Chinese (`translations/zh-Hans.toml`) | SC Regular |
| `anvil-cjk-tc.otf` | Traditional Chinese (`translations/zh-Hant.toml`) | TC Regular |
| `anvil-cjk-jp.otf` | Japanese (`translations/ja.toml`) | J Regular |
| `anvil-cjk-kr.otf` | Korean (`translations/ko.toml`) | K Regular |

Each subset covers characters beyond Latin Extended-A in the shared catalog,
including Manager labels and the summaries and notes in `catalog/plugins.json`.
It also covers the bundled plugins' descriptions and settings in `translations/<code>.toml`,
the panels' word tables in `src/texts.cpp` and the lines in `whats-new.json`.
The subsets omit hinting and OpenType layout, which ImGui does not use. A
region's own face gives each language its own forms of the ideographs it shares with the
others.

## Source and licence

The fonts are subsets of [Source Han Sans](https://github.com/adobe-fonts/source-han-sans)
by Adobe, under the SIL Open Font License 1.1 (`OFL.txt`, installed as
`anvil/docs/third-party/SourceHanSans-OFL.txt`; the Manager's About tab names it). A subset
is a Modified Version, which may not use the Reserved Font Name "Source": their family is
"Anvil CJK SC", "Anvil CJK TC", "Anvil CJK JP" and "Anvil CJK KR", and `anvil_i18n_tests`
checks that their names do not contain it. The copyright notice stays in each font.

## When a CJK text changes

`anvil_i18n_tests` fails while one of those texts in Chinese, Japanese or Korean uses a
character its font does not have, while a plugin has a `src/texts.cpp` the test does not link,
and while a CJK catalog leaves out a text that French, German, Spanish and Polish translate, so
leaving the translation out is no way around it. Write the fonts again from `SourceHanSans.ttc`
of the release's `01_SourceHanSans.ttc.zip`, which the script checks by SHA-256 (fontTools
4.55.3):

```
uv run --isolated --python 3.12 --no-python-downloads --with fonttools==4.55.3 python -I tools/i18n/cjk-fonts.py <folder>/SourceHanSans.ttc
```

The script prints each font's characters, glyphs and size; commit the fonts with the texts.
