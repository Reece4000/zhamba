# Third-party notices

The plugin's own code, pictures, pixel typefaces and panel design are GPL-3.0-or-later. This is what is in the repository from others.

## dr_wav, dr_flac, dr_mp3

- **What:** versions 0.14.6, 0.13.4 and 0.7.4 from [dr_libs](https://github.com/mackron/dr_libs), unchanged, in `src/antioch/dep`.
- **What for:** Antioch reads WAV, AIFF, FLAC and MP3 files with them. dr_mp3 is based on [minimp3](https://github.com/lieff/minimp3).
- **Author:** David Reid.
- **Licence:** public domain (Unlicense) or MIT No Attribution, at the end of each file. minimp3 is CC0.

## stb_vorbis

- **What:** version 1.25 from [stb](https://github.com/nothings/stb), unchanged, as `src/antioch/dep/stb_vorbis.h`.
- **What for:** Antioch reads Ogg Vorbis files with it.
- **Author:** Sean Barrett and contributors, named in the file.
- **Licence:** public domain (Unlicense) or MIT, at the end of the file.

## IBM Plex Sans

- **What:** the variable font, version 3.201, unchanged, as `art/fonts/IBMPlexSans-Variable.ttf`.
- **What for:** the lettering on the panels and the keys. The `panel.py` of each module draws it into the pictures. The font file isn't part of the built plugin.
- **Copyright:** © 2017 IBM Corp., with Reserved Font Name "Plex". IBM Plex is a trademark of IBM Corp.
- **Licence:** SIL Open Font License, version 1.1, in [art/fonts/OFL.txt](art/fonts/OFL.txt).

## VCV Rack

The plugin is built with the Rack SDK, which isn't in this repository, and runs in VCV Rack. Rack is © VCV, GPL-3.0-or-later with an exception for plugins. VCV is a trademark of its owner.

## VCV's modules in a picture

`docs/zhamba/img/patch.jpg`, in Zhamba's manual, shows VCO, ADSR EG, VCA and AUDIO. The visual design of VCV's modules is © [VCV](https://vcvrack.com/), licensed under [CC BY-NC-ND 4.0](https://creativecommons.org/licenses/by-nc-nd/4.0/), and isn't covered by the plugin's licence. The picture isn't part of the built plugin.

## Inspiration

The Dirtywave M8 and LSDJ are the models for how Zhamba is worked. No code, text, fonts or graphics are taken from them, and their makers have nothing to do with the plugin.
