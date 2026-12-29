# Noto Sans for Anvil Manager

The Manager embeds the upright [Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans)
variable face (weights 400–700) returned by the [Google Fonts CSS API](https://developers.google.com/fonts/docs/css2).
The font and [SIL Open Font License 1.1](OFL.txt) ship together in the offline
document. The license is also visible on the About page.

`noto-sans.woff2` is the WOFF2 response for the family `Noto Sans:wght@400..700`
with `display=swap` and a `text` parameter containing the following Unicode ranges.
They cover the Latin UI languages, combining marks and common punctuation.

```
0020–007E 00A0–017F 0218–021B 0300–030F 0327–0328 2010–2015
2018–201A 201C–201E 2020–2022 2026 2030 2032–2033 2039–203A
203D 20AC 2122 2212
```

SHA-256: `a8dcddca397734b39ce55b38a07c009fc1545e970c492eedaa5b32422409dd75`.

For CJK scripts, `style.css` prefers a locally available Noto Sans face
for the current language, then the corresponding Windows UI font. No font
is installed or downloaded at runtime. The in-game overlay continues to use
its own font subsets.
