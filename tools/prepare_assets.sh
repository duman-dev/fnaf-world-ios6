#!/bin/sh
# Build everything the iOS app needs from YOUR OWN copy of the Android game:   tools/prepare_assets.sh path/to/game.apk
# Needs: python3 with numpy + pillow (PY=/path/to/python to override), unzip, ffmpeg, ffprobe, bc.
set -e
APK=${1:?usage: prepare_assets.sh game.apk}; PY=${PY:-python3}
cd "$(dirname "$0")/.."
rm -rf raw extracted; mkdir -p raw build
unzip -q -o "$APK" 'res/raw/*' 'assets/fonts/*' 'res/mipmap-xxxhdpi/ic_launcher.png' -d raw
$PY tools/strip_ccn.py raw/res/raw/application.ccn build/game.ccn     # game data without the image bank
$PY tools/extract_images.py                                            # -> extracted/images + images.csv
$PY tools/build_pak.py                                                 # -> build/assets.pak (0.6x, RGBA4444)
$PY tools/make_images_inf.py                                           # -> build/images.inf
$PY tools/build_masks.py                                               # -> build/masks.bin (collision masks)
sh tools/conv_audio.sh raw/res/raw build/audio                         # -> build/audio (caf/m4a)
[ -f art/dog_cut.png ] && $PY tools/add_egg.py                           # start-screen easter egg (our own art) -> pak entry + squeak sound
mkdir -p ios/resources; cp raw/assets/fonts/*.ttf ios/resources/                    # fonts the game uses (not redistributable: copied from your APK)
$PY tools/make_icons.py raw/res/mipmap-xxxhdpi/ic_launcher.png                        # -> ios/resources/Icon*.png
echo "done. Next: (optional) engine harness -> build/hot.bin, then ios/build.sh"
