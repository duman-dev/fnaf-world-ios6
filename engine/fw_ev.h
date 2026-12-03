// fw_ev.h - event engine internals shared by fw_expr.c / fw_cond.c / fw_act.c / fw_events.c
#ifndef FW_EV_H
#define FW_EV_H
#include "fw_run.h"
#include "fw_internal.h"
#include <strings.h>

// values
void v_set_int(Value *v, int32_t i); void v_set_dbl(Value *v, double d); void v_set_str(Value *v, const char *s);
void v_set(Value *dst, const Value *src); void v_clear(Value *v);
int v_int(const Value *v); double v_dbl(const Value *v); const char *v_str(const Value *v);
void v_add(Value *a, const Value *b); void v_sub(Value *a, const Value *b);
int v_cmp(const Value *a, const Value *b, int comp); int cmp_int(int a, int b, int comp);

// expressions
Value *ev_expr(Run *r, Param *p); int ev_expr_int(Run *r, Param *p); double ev_expr_dbl(Run *r, Param *p); const char *ev_expr_str(Run *r, Param *p);
int ev_expr_is_const(Param *p); void ev_expr_reset(void);
Value *ev_global_value(Run *r, int n); const char *ev_global_string(Run *r, int n);
int ev_frame_number(Run *r); int ev_loop_index(Run *r, const char *name); int ev_channel_volume(Run *r, int ch);
Obj *ev_expr_object(Run *r, int oiList); int ev_count_objects(Run *r, int oiList); int ev_instance_value(Run *r, Obj *o);
int mvt_num(Obj *o);
void ev_ext_expression(Run *r, Obj *o, int32_t code, const Tok *t, Value *res, int *cur, const Tok *toks);

// selection
typedef struct { int n, cap; int *ids; } IdList;
void idl_clear(IdList *l); void idl_add(IdList *l, int id); void idl_free(IdList *l);
void sel_gather(Run *r, int oiList, IdList *out);                 // objects currently selected for oiList
void sel_commit(Run *r, int oiList, const int *ids, int n);       // replace selection for the OIs of oiList
void sel_force_one(Run *r, int oiList, Obj *o);
void sel_add_object(Run *r, Obj *o);
void sel_deselect(Run *r, int oiList);
int  oil_count(Run *r, int oiList);                               // number of objects for oil/qualifier
int  oiList_members(Run *r, int oiList, int *out, int max);       // oil indexes in qualifier (or the single oil)

// action cursor
Obj *act_object(Run *r, Event *e);
Obj *cur_object(Run *r, int oiList, int enablePick, int *repeat);

// evaluation
int ev_cond(Run *r, Group *g, Event *e, int first);
void ev_act(Run *r, Group *g, Event *e);
int ev_ext_condition(Run *r, Group *g, Event *e);
void ev_ext_action(Run *r, Group *g, Event *e);

int ev_map_oi(Run *r, int oi, int type);
void ev_exec_children(Run *r, Group *parent, Param *p);
void ev_restore_selection(Run *r, Param *p);
void ev_run_groups_of_kind(Run *r, int kind);
void ev_run_foreach(Run *r);
int ev_foreach_cond(Run *r, Event *e);
int ev_sound_by_name(Run *r, const char *name);
int mvt_get_mark(Obj *o, int which);
void ani_animate(Run *r, Obj *o);
int col_obj_obj(Run *r, Obj *a, int ax, int ay, Obj *b);
#define NEG_TRUE(e) (!((e)->flags2 & 1))
#define NEG_FALSE(e) (((e)->flags2 & 1) != 0)

#endif
