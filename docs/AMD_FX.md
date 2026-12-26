# K2XPC on AMD FX processors without AVX2 (Linux)

An unofficial branch of [K2XPC](https://github.com/dodoflump/K2XPC) 1.1.0. All credit for the port goes to its author. Please do not report problems of this branch there.

**For AMD FX "Piledriver" processors (FX-4300, 6300, 8300 series and similar) only.** The code is built for `bdver2`, which uses FMA3, FMA4 and XOP. It does not run on Intel processors, on Ryzen, or on the first FX generation (FX-4100, 6100, 8100 series). Those with AVX2 should use the official release.

Contains nothing of the game. You need your own copy, prepared as the README says.

## What differs
- `runtime/include/kz/avx1_compat.h`: the AVX2 operations the code uses, done with AVX and XOP. Checked against plain C++ by `tests/avx1/test.cpp`.
- `bdver2` instead of `x86-64-v3` for the runtime, for FFmpeg and for the game code that is built on your PC.
- `linux/native.py`, `linux/native_app.sh`: a build with the system's own clang and libraries. Uses link-time optimisation and the counts in `tools/pgo`; `KZ_PGO=0` builds without.

## Building
Needs clang, lld, ninja, cmake, Python 3, glslc, and the development files of SDL 3, FreeType, libpng, zlib, Vulkan and FFmpeg (libavcodec, libavutil).

```
python3 linux/native.py && ninja -f build/native/build.ninja
bash linux/native_app.sh
build/native/app/K2XPC
```

Choose the folder with your game files, BUILD GAME CODE (about nine minutes on an FX-6300), then PLAY.

## Tested
One PC: FX-6300 at 4.2 GHz, RX 580 2048SP, Mesa 26.3.1, clang 21, USA version (BCUS98116), 1080p. Only the early part of the campaign was played.
- Lighter areas mostly 50 to 60 fps, large battles about 22 fps. The processor is the limit.
- `rsx_tests scenes`: 535 checks, 0 failed. The services and SPURS tests were not run.
- Building the SPU code with `KZ_SPU_FAST_FLOAT=1` crashed the game as a level loaded. Leave it off.
