#!/bin/sh
# Optional: record which images each frame draws (headless harness runs) -> build/hot.bin. The app pre-loads these textures a few per frame.
set -e
cd "$(dirname "$0")/../engine"
SRC="fw_act.c fw_col.c fw_cond.c fw_draw.c fw_events.c fw_expr.c fw_ext.c fw_loop.c fw_mvt.c fw_run.c fw_sel.c fw_load.c fw_stubs.c fw_egg.c fw_joy.c fw_hud.c fw_dbg.c host_linux.c"
LOG=$(mktemp); : > "$LOG"
for run in "dbg92" "dbg93" "dbg67 3" "dbg67 11"; do
  set -- $run
  gcc -O1 -w -I. -DFW_DEBUG dev/$1.c $SRC -o /tmp/hot_$1 -lm -lz
  FWFAST=1 FWIMGLOG=1 timeout 280 /tmp/hot_$1 $2 2>>"$LOG" >/dev/null || true
done
cd ..; python3 tools/make_hot.py < "$LOG"
