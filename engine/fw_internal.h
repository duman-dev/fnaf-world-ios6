// fw_internal.h - cross-module prototypes
#ifndef FW_INTERNAL_H
#define FW_INTERNAL_H
#include "fw_run.h"
#include <limits.h>

// values
Value val_int(int32_t i); Value val_dbl(double d); Value val_str(const char *s);
int val_toint(Value v); double val_todbl(Value v);
OIDef *run_oidef(Run *r, int oiHandle);
const FontDef *run_font(Run *r, int handle);
int run_random(Run *r, int max);

// objects
void obj_update_image(Run *r, Obj *o);
void obj_type_init(Run *r, Obj *o, int flags);
void ctr_zone_info(Run *r, Obj *o);
int ani_animations(Run *r, Obj *o);
void ani_animate(Run *r, Obj *o);
void ani_check(Run *r, Obj *o);
void ani_force(Run *r, Obj *o, int anim); void ani_restore(Run *r, Obj *o);
void ani_dir_force(Run *r, Obj *o, int d); void ani_dir_restore(Run *r, Obj *o);
void ani_speed_force(Run *r, Obj *o, int s); void ani_speed_restore(Run *r, Obj *o);
void ani_restart(Run *r, Obj *o); void ani_frame_force(Run *r, Obj *o, int f); void ani_frame_restore(Run *r, Obj *o);
void ani_one_loop(Run *r, Obj *o); int ani_exists(Obj *o, int id);

// movements
void mvt_init_object(Run *r, Obj *o, int nMove, int dir, int cobFlags);
void mvt_free(Obj *o);
void mvt_move(Run *r, Obj *o);
void mvt_stop(Run *r, Obj *o); void mvt_start(Run *r, Obj *o); void mvt_reverse(Run *r, Obj *o); void mvt_bounce(Run *r, Obj *o);
void mvt_set_speed(Run *r, Obj *o, int s); void mvt_set_x(Run *r, Obj *o, int x); void mvt_set_y(Run *r, Obj *o, int y);
void mvt_set_dir(Run *r, Obj *o, int d); void mvt_select(Run *r, Obj *o, int n); void mvt_next(Run *r, Obj *o);
int mvt_get_speed(Obj *o); int mvt_get_dir(Obj *o);
void mvt_init_bullet(Run *r, Obj *o, Obj *shooter, int speed);
int mvt_collision_test_position(Run *r, Obj *o, int x, int y);   // 1 = free

// events
void ev_prepare(Run *r);
void ev_frame_start(Run *r);
int  ev_handle_object_event(Run *r, Obj *o, int code);
void ev_loop(Run *r);

// extensions (ini, layer, list ...)
void ext_create(Run *r, Obj *o);
void ext_destroy(Run *r, Obj *o);

// collisions
void col_handle(Run *r, Obj *o);

// drawing
void run_draw(Run *r);

#endif
