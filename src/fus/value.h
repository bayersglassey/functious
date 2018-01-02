#ifndef _FUS_VALUE_H_
#define _FUS_VALUE_H_

#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>

#include "nametable.h"
#include "action_info.h"

#include "str.h"
#include "arr.h"
#include "obj.h"


struct fus_action_info_t;
struct fus_nametable_t;


/*******************
 * STRUCTS & ENUMS *
 *******************/

enum fus_type_e {
    FUS_TYPE_VOID, FUS_TYPE_BOOL, FUS_TYPE_INT, FUS_TYPE_SYM,
    FUS_TYPE_STR, FUS_TYPE_FUN, FUS_TYPE_ARR, FUS_TYPE_ERR, FUS_TYPE_OBJ,
    FUS_TYPE_CODE, FUS_TYPE_ACTION,
    FUS_TYPES,
};

enum fus_action_e;

extern const char *FUS_TYPE_TXT_OPEN[FUS_TYPES];
extern const char *FUS_TYPE_TXT_CLOSE[FUS_TYPES];

/* maps chars to FUS_TYPE_ ints */
#define FUS_TYPE_SIGNATURE "vbiysfaeocx"

struct fus_value_t {
    enum fus_type_e type;
    union {
        bool b;
        int i;
        int y;
        struct fus_str_t *s;
        struct fus_arr_t *a;
    } u;
};

struct fus_str_t {
    struct fus_value_header_t header;
    int start;
    int end;
    char *s;
};

struct fus_arr_t {
    struct fus_value_header_t header;
    int values_size;
    int values_start;
    int values_end;
    struct fus_value_t *values;

    struct fus_value_t walk_parent;
    int walk_child_i;
};



/**********************
 * TYPES & SIGNATURES *
 **********************/

enum fus_type_e fus_type_from_c(char c);
int fus_type_to_c(enum fus_type_e type);


/***********************
 * METHOD DECLARATIONS *
 ***********************/


/* value */
struct fus_value_t fus_value(enum fus_type_e type);
struct fus_value_header_t *fus_value_get_header(struct fus_value_t value);
void fus_value_attach(struct fus_value_t value, int refcount);
bool fus_value_detach(struct fus_value_t value, int refcount, bool free_if_no_refs);
void fus_value_repr_atom(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos);
int fus_value_repr(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos, int indent);
int fus_value_repr_maxdepth(FILE *f, struct fus_value_t value, struct fus_nametable_t *nametable, struct fus_action_info_t *action_infos, int indent,
    int maxdepth
);
int fus_value_scan(struct fus_value_t value, const char *msg, ...);

bool fus_value_uses_arr(struct fus_value_t value);


/* value constructors */

struct fus_value_t fus_value_str(struct fus_str_t *s);
struct fus_value_t fus_value_fun(struct fus_arr_t *a);
struct fus_value_t fus_value_arr(struct fus_arr_t *a);
struct fus_value_t fus_value_err(struct fus_arr_t *a);
struct fus_value_t fus_value_obj(struct fus_arr_t *a);
struct fus_value_t fus_value_code(struct fus_arr_t *a);
struct fus_value_t fus_value_bool(bool b);
struct fus_value_t fus_value_int(int i);
struct fus_value_t fus_value_action(enum fus_action_e i);
struct fus_value_t fus_value_sym(int y);
struct fus_value_t fus_value_void();


#endif