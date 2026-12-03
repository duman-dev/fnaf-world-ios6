# FNaF World for iOS 6

[English](README.md) | [Türkçe](docs/README.tr.md) | [Deutsch](docs/README.de.md)

**Download (unsigned IPA): [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065)**

![FNaF World for iOS 6](docs/banner.jpg)

![iOS 6.0+](https://img.shields.io/badge/iOS-6.0%2B-blue) ![ARMv7](https://img.shields.io/badge/arch-ARMv7-orange) ![OpenGL ES 2.0](https://img.shields.io/badge/OpenGL%20ES-2.0-green) ![License MIT](https://img.shields.io/badge/code-MIT-lightgrey)

An unofficial, native port of *FNaF World* to iOS 6, built for the iPod touch 5th generation. The Android version is a Clickteam Fusion 2.5 export that needs a Java/Dalvik host, libgdx and Clickteam's native runtime; none of that exists on iOS 6. Instead of emulating it, this project re-implements the part of the Fusion 2.5 runtime that the game uses (event interpreter, movements, collisions, layers, renderer) in C, and wraps it in a small Objective-C / OpenGL ES 2.0 shell.

The result is a 47.85 MiB IPA (the Android APK is 280.35 MB) that runs at 30 fps on an iPod touch 5 in most scenes and drops to roughly 20 fps in the heaviest ones.

This repository contains **only source code, scripts and documentation**. It does not contain the game. To build the app you need your own copy of the Android APK. See [Legal](#-legal).

The engine was written against this one game. Other Fusion titles may run, but expect to fix missing features.

## 📑 Contents

1. [Download and install](#-download-and-install)
2. [Performance](#-performance)
3. [Architecture](#-architecture)
4. [Package size](#-package-size)
5. [Rendering and memory](#-rendering-and-memory)
6. [Controls](#-controls)
7. [Debug menu](#-debug-menu)
8. [Binary verification](#-binary-verification)
9. [Building from source](#-building-from-source)
10. [Repository layout](#-repository-layout)
11. [Test harness](#-test-harness)
12. [Status and known issues](#-status-and-known-issues)
13. [Legal](#-legal)
14. [Device screenshots](#-device-screenshots)

## 📥 Download and install

The IPA is distributed on [Game Jolt](https://gamejolt.com/games/fnafworldios6/1125065), not in this repository. It is **unsigned**, so installing it needs a jailbroken device:

1. Get the device onto iOS 6.x and jailbroken (for example with [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit), which covers legacy devices).
2. Install an AppSync build that matches your iOS version. It makes `installd` accept unsigned apps.
3. Copy the IPA to the device and install it with a file manager that opens IPAs (Filza, iFile) or with `ipainstaller`.
4. Alternatively, re-sign it with your own certificate if your signing tool supports your iOS version.

The app is landscape only. The iPod touch 5 is the reference device. On iPad it is letterboxed (black bars above and below, touches on the bars are ignored) and only lightly tested; iPod and iPhone use the full screen.

## 🚀 Performance

Measured on an iPod touch 5 (dual-core A5, 512 MB RAM, iOS 6.1.3) with the built-in FPS counter (debug menu, "Show FPS"). This is hand observation, not a benchmark:

| Scene type | Typical frame rate |
|---|---|
| Overworld, menus, most battles | 30 fps |
| Heaviest scenes (victory screens, many particles) | about 20 fps |

Game logic advances in fixed 33 ms steps (30 Hz), driven by a `CADisplayLink` with `frameInterval = 2`. Fusion's counters and timers break with variable time steps, so slow frames run catch-up steps instead (at most two per frame). Game speed therefore stays correct as long as the display rate stays above roughly 15 fps; below that the game slows down instead of skipping logic.

What made the difference, roughly in order of impact:

* **Smaller textures.** Sprites are stored at 0.6x in RGBA4444, which cuts memory and upload cost by about 5x compared with full-size RGBA8888.
* **Smaller back buffer.** The screen renders at about 800 px wide into an RGB565 buffer instead of the 1136 x 640 native size.
* **Culling.** Objects that are off screen, fully transparent or tiled backdrops that cannot be seen are skipped before they reach the batcher.
* **Batching.** One dynamic quad buffer (1500 quads) and one draw call per texture/blend run.
* **Texture streaming.** An LRU cache with a RAM budget, a cap of 10 decodes per frame, a warm-up list recorded from scripted playthroughs, and a small per-frame prefetch.
* **Audio.** Sound players are reused instead of recreated, and the sound paths are cached.

Fill rate was measured with the desktop harness' pixel counter: about 1.7 to 1.9 screens of overdraw in normal scenes and about 3.8 in the victory screen, which is the worst case found. I could not profile on the device itself, so treat the ordering above as a best guess.

## 🧱 Architecture

The Android build is a Clickteam Fusion export: a Java/Dalvik host (`classes.dex`, 6.1 MB) on top of libgdx and Clickteam's native libraries (`libRuntimeNative`, `libES{1,2,3}Renderer`, built for four ABIs), which interpret a single 219 MB data file (`application.ccn`). The port drops that whole stack.

| Layer | Implementation |
|---|---|
| Game data | `application.ccn` is parsed at build time. The image bank is removed (`tools/strip_ccn.py` produces `game.ccn`, 7.7 MB) and the images are repacked into a sprite pack |
| Runtime | `engine/fw_*.c`, about 5,100 lines of C: CCN loader, event-group interpreter (conditions, actions, expressions), selection lists, movement engines, 1-bit collision masks, INI files, layers and backdrops |
| Host shell | `ios/`, about 650 lines of Objective-C (manual reference counting): UIKit view, `CADisplayLink` loop, touch input, CoreText text, `AVAudioPlayer` audio |
| Renderer | OpenGL ES 2.0 batch renderer with an LRU texture cache (`PakStore`) |
| Tooling | `tools/`, Python: CCN chunk parser, image extractor, pak builder, collision-mask builder, audio converter |

The engine was written by studying the runtime's observable behaviour. No Clickteam source code is included. Some of the work was finding where behaviour differs subtly from what the data suggests, for example:

* Negated touch conditions ("touch is NOT on object") must invert the result. Ignoring the negation made the original on-screen stick work only in diagonal bands.
* Actions attached to rotated sprites must rotate with them (action points).
* Pinball-type movements need their direction set explicitly by the "set direction" action, or objects such as the Chica rainbow jump fall through the floor.
* Objects spawned hidden by a "shoot" action must be shown, or they kill the player invisibly.

## 📦 Package size

| Component | Android APK | iOS IPA | How |
|---|---:|---:|---|
| `application.ccn` (game data and image bank) | 219,360,521 B | `game.ccn` 7,722,056 B + `assets.pak` 25,685,917 B | image bank stripped; about 7,300 sprites trimmed, de-duplicated, scaled to 0.6x, stored as premultiplied, dithered RGBA4444 with zlib |
| Audio (289 files: wav, ogg, mp3) | 52,398,681 B | 21,491,929 B (257 `.caf`, 33 `.m4a`) | sounds under 10 s become IMA4 ADPCM `.caf` (22.05 kHz mono); longer ones AAC `.m4a` (48 kbps stereo) |
| `classes.dex` | 6,083,196 B | none | Dalvik host not needed |
| `lib/*.so` (libgdx, Clickteam runtime, 4 ABIs) | 11,680,172 B | none | replaced by the 195,260 B native executable |
| Fonts | 2,225,268 B | 4 TTFs, copied unchanged from your APK | none |
| **Whole file** | **280,352,992 B** | **50,174,323 B (47.85 MiB)** | about 5.6x smaller |

## 🎨 Rendering and memory

* **Back buffer.** About 800 px wide, RGB565, scaled to the screen by the compositor. On 16:9 screens the 5:3 game is stretched to fill (about 7% distortion); on iPad it is letterboxed instead.
* **Texture cache.** Sprites stay compressed in the pack and are decoded and uploaded to GL on demand. The budget is 20% of physical RAM, clamped to 24 to 64 MB. The least recently used textures are evicted first, and a memory warning drops the whole cache and the idle sound players.
* **Original coordinates.** The engine keeps the original image sizes, hotspots (`images.inf`) and 1-bit collision masks (`masks.bin`), so game logic is unaffected by the 0.6x art.
* **Fixed step.** See [Performance](#-performance).

## 🎮 Controls

The original touch controls were designed for a larger screen and a different event layout. The port changes them as follows:

* **Fixed on-screen stick.** The whole left strip of the screen counts as the stick, the finger angle is used exactly (32 directions) and walking speed is constant.
* **Larger HUD buttons.** The top buttons (party, chips, bytes, options) are scaled up and their hit areas are padded.
* **Four stick modes**, cycled from the debug menu and remembered between launches:

| Mode | Behaviour |
|---|---|
| Smooth (default) | Fixed base, exact finger angle, constant speed |
| Classic | The original game's stick logic, floating base |
| Analog | Speed follows how far the thumb is dragged (like the Foxy plane stage) |
| D-pad | Four arrows; sliding the thumb switches direction, with hysteresis so it does not flicker at the boundaries |

## 🔧 Debug menu

Tap the top-left corner of the screen five times quickly. The menu contains:

* **Jump to screen:** Start, Slots, Party, Overworld, Underground 1 to 4, Shop, Fishing, Clock room, Foxy fighters, Chica rainbow.
* **Gameplay:** No encounters, Force battle, Kill enemies.
* **Show FPS:** an on-screen frame counter, averaged over half a second (green from 25 fps, yellow from 15, red below).
* **Cheats, all off by default and saved between launches:** All characters, Unlimited tokens, All trophies.
* **Joystick mode:** cycles the four modes above.
* **Repair tools:** Reset trophies, Reset party 1 to 8, Wipe this save.

The menu also shows the current frame number and one game variable, which is useful in bug reports.

## 🔍 Binary verification

Captured from the final build with the iOS cross-toolchain (`lipo`, `otool`, `size`) and the host `file`. The app is a single-slice native ARMv7 executable; it links no web view and no script engine.

```console
$ file build/Payload/FW6.app/FW6
build/Payload/FW6.app/FW6: Mach-O armv7 executable, flags:<NOUNDEFS|DYLDLINK|TWOLEVEL|PIE>

$ lipo -info build/Payload/FW6.app/FW6
Non-fat file: build/Payload/FW6.app/FW6 is architecture: armv7

$ otool -hv build/Payload/FW6.app/FW6
Mach header
      magic  cputype cpusubtype  caps    filetype ncmds sizeofcmds      flags
   MH_MAGIC      ARM         V7  0x00     EXECUTE    27       3080   NOUNDEFS DYLDLINK TWOLEVEL PIE

$ otool -l build/Payload/FW6.app/FW6 | grep -A3 LC_VERSION_MIN_IPHONEOS
      cmd LC_VERSION_MIN_IPHONEOS
  cmdsize 16
  version 6.0
      sdk 9.3

$ otool -L build/Payload/FW6.app/FW6
build/Payload/FW6.app/FW6:
	/System/Library/Frameworks/UIKit.framework/UIKit (compatibility version 1.0.0, current version 3512.60.12)
	/System/Library/Frameworks/Foundation.framework/Foundation (compatibility version 300.0.0, current version 1290.0.0)
	/System/Library/Frameworks/QuartzCore.framework/QuartzCore (compatibility version 1.2.0, current version 1.11.0)
	/System/Library/Frameworks/OpenGLES.framework/OpenGLES (compatibility version 1.0.0, current version 1.0.0)
	/System/Library/Frameworks/CoreText.framework/CoreText (compatibility version 1.0.0, current version 1.0.0)
	/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics (compatibility version 64.0.0, current version 1033.4.0)
	/System/Library/Frameworks/AVFoundation.framework/AVFoundation (compatibility version 1.0.0, current version 2.0.0)
	/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox (compatibility version 1.0.0, current version 492.0.0)
	/usr/lib/libz.1.dylib (compatibility version 1.0.0, current version 1.2.5)
	/usr/lib/libSystem.B.dylib (compatibility version 1.0.0, current version 1226.10.1)
	/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation (compatibility version 150.0.0, current version 1290.11.0)
	/usr/lib/libobjc.A.dylib (compatibility version 1.0.0, current version 228.0.0)

$ size build/Payload/FW6.app/FW6
__TEXT	__DATA	__OBJC	others	dec	hex
147456	32768	0	49152	229376	38000

$ otool -L build/Payload/FW6.app/FW6 | grep -ciE 'webkit|JavaScriptCore'
0
```

The executable is 195,260 bytes; `__text` is 93,600 bytes.

## 🔨 Building from source

You need your own copy of the Android APK. Nothing from it is distributed here.

Requirements: a Linux machine with an iOS cross-toolchain (clang and ld targeting `armv7-apple-ios6.0`, for example built from [cctools-port](https://github.com/tpoechtrager/cctools-port)) and an iPhoneOS SDK. The default paths in `ios/build.sh` are `~/tools/ios/swift/linux/iphone/bin` and `~/tools/ios/sdks/iPhoneOS9.3.sdk`; override them with `TOOLCHAIN` and `SDK`. Also needed: Python 3 with `numpy` and `pillow`, `unzip`, `ffmpeg`, `ffprobe` and `bc`.

```sh
# 1. Convert your APK into the iOS asset set (about 1.5 minutes).
#    Produces game.ccn, assets.pak, images.inf, masks.bin, audio, fonts, icons
#    (and the title-screen easter egg when art/dog_cut.png is present).
tools/prepare_assets.sh /path/to/your/game.apk

# 2. Optional: texture warm-up list recorded with the headless harness.
tools/make_hot.sh                 # writes build/hot.bin

# 3. Compile and pack the unsigned IPA.
cd ios && ./build.sh              # writes build/FW6-unsigned.ipa
```

Everything derived from the APK ends up in `build/`, `raw/`, `extracted/` and `ios/resources/`, all of which are git-ignored.

## 📁 Repository layout

| Path | Contents |
|---|---|
| `engine/fw_*.c`, `engine/fw*.h` | The Fusion runtime in C: loader, events, conditions, actions, expressions, movements, collisions, drawing, joystick, HUD, debug menu, easter egg |
| `engine/host_linux.c`, `engine/main_linux.c`, `engine/Makefile` | Desktop harness: software renderer and a scriptable driver |
| `engine/dev/` | 159 scripted drivers used to reproduce and regression-test behaviour |
| `ios/` | UIKit shell (`FWGameView`), GLES2 renderer and audio (`Host`), texture cache (`PakStore`), `Info.plist`, `build.sh` |
| `tools/` | Asset pipeline: CCN parser, image extraction, pak builder, mask builder, audio conversion, icon helpers |
| `art/dog_cut.png` | Original artwork for the title-screen easter egg |
| `docs/` | Banner, device photos, translated READMEs |

## 🧪 Test harness

The engine also builds on a desktop machine with a software renderer, so behaviour can be checked without a device:

```sh
cd engine
make fwtest && ./fwtest 2 s90 pmenu.ppm   # start on frame 2, run 90 steps, write a snapshot
make debug                                # -DFW_DEBUG enables the FWENV debug switches
make dev/dbg50 && ./dev/dbg50             # build and run one of the scripted drivers
```

Most bugs in this port were found and fixed this way: drive a scene with scripted input, dump object positions and event traces, compare with what the original does, then confirm on the device.

## 📌 Status and known issues

This is the first stable release and development continues. Known gaps:

* Fusion frame shader effects (the scanline and "bright" look in some areas) are not implemented.
* Circular movement (used in the credits) is not implemented, nor are some rarely used actions.
* The heaviest scenes run at about 20 fps.
* iPad support is lightly tested.

Bug reports are welcome. Include the device, iOS version, what you were doing and the frame number shown in the debug menu.

## 📜 Legal

* *Five Nights at Freddy's* and *FNaF World*, including all characters, art, music and data, are the property of **Scott Cawthon**. The "Fixed" Android build used during development is by Flush. Clickteam Fusion is a product of Clickteam.
* This is an unofficial, free, non-commercial fan project for preservation and education. It is not affiliated with or endorsed by any of them.
* This repository contains original source code, scripts and documentation, plus original artwork for the title-screen easter egg. It does **not** contain the game, any game data, audio, fonts or executable, and the IPA is not distributed here.
* The banner and the device screenshots show the game running, so they necessarily display its artwork. They are included only to document this project.
* Use the port only with a copy of the game you are entitled to use. If you are a rights holder and have a concern, please open an issue.
* The source code is released under the [MIT License](LICENSE). The license does not cover the game or anything extracted from it.

Ported by Duman dev.

## 📸 Device screenshots

Photographed on an iPod touch 5th generation running iOS 6.1.3.

<table>
<tr>
<td width="50%"><img src="docs/screenshots/title-screen.jpg" alt="Title screen"><br>Title screen</td>
<td width="50%"><img src="docs/screenshots/overworld.jpg" alt="Overworld with the on-screen stick"><br>Overworld with the on-screen stick</td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/battle-victory.jpg" alt="Battle victory screen"><br>Battle victory screen</td>
<td width="50%"><img src="docs/screenshots/save-slots.jpg" alt="Save slots"><br>Save slots</td>
</tr>
<tr>
<td width="50%"><img src="docs/screenshots/debug-menu.jpg" alt="Debug menu"><br>Debug menu (five taps in the top-left corner)</td>
<td width="50%"></td>
</tr>
</table>
