# Launcher typefaces

Firestaff draws its own launcher text with these three open-source faces:

| File | Used for |
| --- | --- |
| `AlegreyaSC-Bold.ttf` | Titles and headings |
| `AlegreyaSans-Medium.ttf` | Ordinary text |
| `AlegreyaSans-Bold.ttf` | Buttons, tabs and status labels |

They come from [Google Fonts](https://github.com/google/fonts)
(`ofl/alegreyasc`, `ofl/alegreyasans`) under the SIL Open Font License 1.1, see
[OFL.txt](OFL.txt). Only Latin and Cyrillic characters are kept, which takes the
files from about 900 KB to 150 KB. The build embeds them in the program through
`tools/generate_m12_fonts_c.py`, so nothing has to be installed. Chinese,
Japanese and Korean text uses a system font, or the built-in bitmap letters when
the system has none.

To make one again from the original file (needs fonttools):

```sh
python3 tools/subset_m12_fonts.py AlegreyaSans-Medium.ttf assets/fonts/AlegreyaSans-Medium.ttf
```

The same step makes the tall figures the normal ones, so that numbers match the
capitals. `tools/generate_m12_fonts_c.py` lists the SHA-256 of each file and has
to be updated with them.

The original games' own text never uses these faces.
