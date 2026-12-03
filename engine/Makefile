# Desktop test harness for the engine (software renderer, no audio). Run from this directory so ../build/* is found.
#   make fwtest                  # interactive-ish driver: ./fwtest <frame> then commands
#   make dev/dbg50               # build any driver in dev/ (binary lands next to it)
#   make debug                   # same sources with -DFW_DEBUG (enables the FWENV debug switches: FWPOS, FWCOL, FWQUIT ...)
SRC = fw_act.c fw_col.c fw_cond.c fw_draw.c fw_events.c fw_expr.c fw_ext.c fw_loop.c fw_mvt.c fw_run.c fw_sel.c fw_load.c fw_stubs.c fw_egg.c fw_joy.c fw_hud.c fw_dbg.c host_linux.c
CFLAGS ?= -O1 -w -I.
fwtest: main_linux.c $(SRC)
	$(CC) $(CFLAGS) $^ -o $@ -lm -lz
dev/%: dev/%.c $(SRC)
	$(CC) $(CFLAGS) $^ -o $@ -lm -lz
debug:
	$(MAKE) CFLAGS="-O1 -w -I. -DFW_DEBUG" fwtest
clean:
	rm -f fwtest $(filter-out %.c,$(wildcard dev/*))
