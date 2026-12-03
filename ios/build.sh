#!/bin/sh
# Cross-compiles the iOS 6 (armv7) app on Linux and packs an UNSIGNED .ipa (sign it yourself for your device).
# Needs: ~/tools/ios/swift/linux/iphone/bin (clang + ld), ~/tools/ios/sdks/iPhoneOS9.3.sdk
set -e
cd "$(dirname "$0")"
T=${TOOLCHAIN:-$HOME/tools/ios/swift/linux/iphone/bin}
SDK=${SDK:-$HOME/tools/ios/sdks/iPhoneOS9.3.sdk}
OUT=../build; APP=$OUT/Payload/FW6.app; PAK=assets.pak; IPA=FW6-unsigned.ipa
rm -rf "$OUT/Payload"; mkdir -p "$APP/audio"
CF="-target armv7-apple-ios6.0 -isysroot $SDK -miphoneos-version-min=6.0 -Os -I../engine -fno-objc-arc -fobjc-exceptions"
ENGINE="fw_load fw_run fw_mvt fw_draw fw_expr fw_sel fw_events fw_cond fw_act fw_ext fw_loop fw_col fw_egg fw_joy fw_hud fw_dbg"
OBJS=""
for f in $ENGINE; do $T/clang $CF -std=gnu99 -w -c ../engine/$f.c -o /tmp/fw_$f.o; OBJS="$OBJS /tmp/fw_$f.o"; done
for f in main FWGameView Host PakStore; do $T/clang $CF -w -c $f.m -o /tmp/fw_$f.o; OBJS="$OBJS /tmp/fw_$f.o"; done
$T/clang -target armv7-apple-ios6.0 -isysroot "$SDK" -miphoneos-version-min=6.0 -fuse-ld="$T/ld" $OBJS \
  -framework UIKit -framework Foundation -framework QuartzCore -framework OpenGLES -framework CoreText -framework CoreGraphics \
  -framework AVFoundation -framework AudioToolbox -lz -Wl,-undefined,dynamic_lookup -o "$APP/FW6"
cp Info.plist "$APP/Info.plist"
cp ../build/game.ccn "$APP/game.ccn"; cp ../build/$PAK "$APP/assets.pak"; cp ../build/images.inf "$APP/images.inf"; cp ../build/masks.bin "$APP/masks.bin"; cp ../build/hot.bin "$APP/hot.bin" 2>/dev/null || true
cp ../build/audio/* "$APP/audio/" 2>/dev/null || true
cp resources/*.png resources/*.ttf "$APP/" 2>/dev/null || true
(cd "$OUT" && rm -f $IPA && zip -qry $IPA Payload)
ls -la "$OUT/$IPA"
