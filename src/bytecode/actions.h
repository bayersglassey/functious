
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", "Comment", \
    "SetMethDef", "SetMeth", "SetProfDef", "SetProp", "GetMethDef", "GetMeth", \
    "GetPropDef", "GetProp", "SetVar", "GetVar", "GetUpval", "Meth", "Prop", "Dup", "Drop", "Swap", "If", \
    "Print", "PrintStack", "Breakpoint", "Assert", "Obj", "List", "Head", "Tail", "Push", "Pop", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "Functious", "Version", "SkipCode", "Jump", "Return" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", "", \
    "=::", "=..", "=:", "=.", "::", "..", \
    ":", ".", "=", "", "", "..", ".", "?dup", "?drop", "?swap", "?if", \
    "?print", "?printstack", "?breakpoint", "?assert", "?obj", "?list", "?head", "?tail", "?push", "?pop", \
    "?is_empty", "?is_int", "?is_str", "?is_sym", "?is_fun", "?is_obj", "?is_list", "?is_bool", "?functious", "?version", "", "", "" \
};

#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, 0, \
    -1, -1, -1, -1, 0, -1, \
    0, 0, -1, 1, 1, -2, -1, 1, -1, 0, -2, \
    -1, 0, 0, -1, 1, 1, 0, 0, -1, 1, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 \
};

#define ACTION_NONE          0
#define ACTION_APPLY         1 // @
#define ACTION_MKLAMBDA      2 // [...]
#define ACTION_LITERAL       3 // 123 "abc" [...]
#define ACTION_COMMENT       4 // # comment
#define ACTION_SETMETHDEF    5 // =::x
#define ACTION_SETMETH       6 // =..x
#define ACTION_SETPROPDEF    7 // =:x
#define ACTION_SETPROP       8 // =.x
#define ACTION_GETMETHDEF    9 // ::x
#define ACTION_GETMETH      10 // ..x
#define ACTION_GETPROPDEF   11 // :x
#define ACTION_GETPROP      12 // .x
#define ACTION_SETVAR       13 // =x
#define ACTION_GETVAR       14 // x
#define ACTION_GETUPVAL     15 // x
#define ACTION_METH         16 // ..
#define ACTION_PROP         17 // .
#define ACTION_DUP          18
#define ACTION_DROP         19
#define ACTION_SWAP         20
#define ACTION_IF           21
#define ACTION_PRINT        22
#define ACTION_PRINTSTACK   23
#define ACTION_BREAKPOINT   24
#define ACTION_ASSERT       25
#define ACTION_OBJ          26
#define ACTION_LIST         27
#define ACTION_HEAD         28
#define ACTION_TAIL         29
#define ACTION_PUSH         30
#define ACTION_POP          31
#define ACTION_IS_EMPTY     32
#define ACTION_IS_INT       33
#define ACTION_IS_STR       34
#define ACTION_IS_SYM       35
#define ACTION_IS_FUN       36
#define ACTION_IS_OBJ       37
#define ACTION_IS_LIST      38
#define ACTION_IS_BOOL      39
#define ACTION_FUNCTIOUS    40
#define ACTION_VERSION      41
#define ACTION_SKIP_CODE    42
#define ACTION_JUMP         43
#define ACTION_RETURN       44
#define ACTIONS             45

#define SYMACTION_RANGE_START (ACTION_SETMETHDEF)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)
