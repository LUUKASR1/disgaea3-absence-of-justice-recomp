# Third-party notices

Each component keeps its own license; nothing here relicenses them.

| Component | Used for | License |
|---|---|---|
| [Disgaea D2 recomp](https://github.com/Sean13128/disgaea-d2-recomp) (Sean13128 and contributors) and its [Windows port](https://github.com/LUUKASR1/disgaea-d2-recomp-windows) | Base of this project | MIT, see [LICENSE](LICENSE) |
| [ps3recomp](https://github.com/sp00nznet/ps3recomp) (Ned Heller / sp00nznet) | Recompiler SDK and runtime. `d3/sdk-disgaea3.diff` holds our changes and those of the D2 port | MIT, below |
| at3_standalone (inside ps3recomp, from PPSSPP / FFmpeg) | ATRAC3 / ATRAC3plus audio | LGPL-2.1 |
| stb_image (inside ps3recomp) | PNG and zlib decoding | MIT / public domain |
| [AMD FidelityFX FSR 1](https://github.com/GPUOpen-Effects/FidelityFX-FSR) | Upscaler, in `d3/graphics/vendor/fsr1` | MIT, `LICENSE.txt` in that folder |
| [Marcellus](https://fonts.google.com/specimen/Marcellus), [Gothic A1](https://fonts.google.com/specimen/Gothic+A1), [PT Serif](https://fonts.google.com/specimen/PT+Serif) | Drawing the translated pictures, in `d3/traducao/fontes` | SIL OFL 1.1, texts in that folder |
| [Python](https://www.python.org) 3.13 (embeddable package) | Runs the preparation. In the release package, `preparo/python` | PSF License, `LICENSE.txt` in that folder |

The launcher downloads these from their official sources, at fixed versions checked by SHA-256. They are not redistributed here:

| Tool | Used for | License |
|---|---|---|
| [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) | Compiler | Apache-2.0 with LLVM exceptions, and others inside the package |
| [CMake](https://cmake.org), [Ninja](https://ninja-build.org) | Build | BSD-3-Clause, Apache-2.0 |
| [RPCS3](https://github.com/RPCS3/rpcs3) | Opening the disc's `EBOOT.BIN` and `NisGraphics.spu.self`. Deleted afterwards | GPL-2.0 |
| [7-Zip](https://www.7-zip.org) (`7zr.exe`) | Unpacking RPCS3. Deleted afterwards | LGPL-2.1, BSD-3-Clause |
| [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) and its [ncnn Vulkan build](https://github.com/xinntao/Real-ESRGAN-ncnn-vulkan) | Optional HD pictures | BSD-3-Clause, MIT |
| [NumPy](https://numpy.org), [Pillow](https://python-pillow.org), [OpenCV](https://opencv.org) | Drawing the translated and HD pictures | BSD-3-Clause, MIT-CMU, Apache-2.0 |

Disgaea 3 and its characters belong to Nippon Ichi Software. The screenshots, the icon and the picture on the launcher's Home (`d3/launcher/home.jpg`, official promotional art, © Nippon Ichi Software) only illustrate the project and are not covered by its license. No game files are included.

ps3recomp license:

```
MIT License

Copyright (c) 2026 Ned Heller / sp00nznet

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
