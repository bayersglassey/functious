
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", \
    "SetMethDef", "SetMeth", "SetProfDef", "SetProp", "SetVar", "GetMethDef", "GetMeth", \
    "GetPropDef", "GetProp", "GetUpval", "GetVar", "Meth", "Prop", "Dup", "Drop", "Swap", \
    "Print", "PrintStack", "Breakpoint", "Assert", "Obj", "List", "Head", "Tail", "Push", "Pop", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "Functious", "Version" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", \
    "=::", "=..", "=:", "=.", "=", "::", \
    "..", ":", ".", "", "", "..", ".", "?dup", "?drop", "?swap", \
    "?print", "?printstack", "?breakpoint", "?assert", "?obj", "?list", "?head", "?tail", "?push", "?pop", \
    "?is_empty", "?is_int", "?is_str", "?is_sym", "?is_fun", "?is_obj", "?is_list", "?is_bool", "?functious", "?version" \
};

#define ACTION_NONE          0
#define ACTION_APPLY         1 // @
#define ACTION_MKLAMBDA      2 // [...]
#define ACTION_LITERAL       3 // 123 "abc" [...]
#define ACTION_SETMETHDEF    4 // =::x
#define ACTION_SETMETH       5 // =..x
#define ACTION_SETPROPDEF    6 // =:x
#define ACTION_SETPROP       7 // =.x
#define ACTION_SETVAR        8 // =x
#define ACTION_GETMETHDEF    9 // ::x
#define ACTION_GETMETH      10 // ..x
#define ACTION_GETPROPDEF   11 // :x
#define ACTION_GETPROP      12 // .x
#define ACTION_GETUPVAL     13 // x
#define ACTION_GETVAR       14 // x
#define ACTION_METH         15 // ..
#define ACTION_PROP         16 // .
#define ACTION_DUP          17
#define ACTION_DROP         18
#define ACTION_SWAP         19
#define ACTION_PRINT        20
#define ACTION_PRINTSTACK   21
#define ACTION_BREAKPOINT   22
#define ACTION_ASSERT       23
#define ACTION_OBJ          24
#define ACTION_LIST         25
#define ACTION_HEAD         26
#define ACTION_TAIL         27
#define ACTION_PUSH         28
#define ACTION_POP          29
#define ACTION_IS_EMPTY     30
#define ACTION_IS_INT       31
#define ACTION_IS_STR       32
#define ACTION_IS_SYM       33
#define ACTION_IS_FUN       34
#define ACTION_IS_OBJ       35
#define ACTION_IS_LIST      36
#define ACTION_IS_BOOL      37
#define ACTION_FUNCTIOUS    38
#define ACTION_VERSION      39
#define ACTIONS             40

#define ACTION_NAME_RANGE_START (ACTION_SETMETHDEF)
#define ACTION_NAME_RANGE_END   (ACTION_GETPROP + 1)
