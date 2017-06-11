
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", \
    "SetMethDef", "SetMeth", "SetProfDef", "SetProp", "GetMethDef", "GetMeth", \
    "GetPropDef", "GetProp", "SetVar", "GetVar", "GetUpval", "Meth", "Prop", "Dup", "Drop", "Swap", "If", \
    "Print", "PrintStack", "Breakpoint", "Assert", "Obj", "List", "Head", "Tail", "Push", "Pop", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "Functious", "Version", "SkipCode", "Return" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", \
    "=::", "=..", "=:", "=.", "::", "..", \
    ":", ".", "=", "", "", "..", ".", "?dup", "?drop", "?swap", "?if", \
    "?print", "?printstack", "?breakpoint", "?assert", "?obj", "?list", "?head", "?tail", "?push", "?pop", \
    "?is_empty", "?is_int", "?is_str", "?is_sym", "?is_fun", "?is_obj", "?is_list", "?is_bool", "?functious", "?version", "", "" \
};

#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, \
    -1, -1, -1, -1, 0, -1, \
    0, 0, -1, 1, 1, -2, -1, 1, -1, 0, -2, \
    -1, 0, 0, -1, 1, 1, 0, 0, -1, 1, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 \
};

#define ACTION_NONE          0
#define ACTION_APPLY         1 // @
#define ACTION_MKLAMBDA      2 // [...]
#define ACTION_LITERAL       3 // 123 "abc" [...]
#define ACTION_SETMETHDEF    4 // =::x
#define ACTION_SETMETH       5 // =..x
#define ACTION_SETPROPDEF    6 // =:x
#define ACTION_SETPROP       7 // =.x
#define ACTION_GETMETHDEF    8 // ::x
#define ACTION_GETMETH       9 // ..x
#define ACTION_GETPROPDEF   10 // :x
#define ACTION_GETPROP      11 // .x
#define ACTION_SETVAR       12 // =x
#define ACTION_GETVAR       13 // x
#define ACTION_GETUPVAL     14 // x
#define ACTION_METH         15 // ..
#define ACTION_PROP         16 // .
#define ACTION_DUP          17
#define ACTION_DROP         18
#define ACTION_SWAP         19
#define ACTION_IF           20
#define ACTION_PRINT        21
#define ACTION_PRINTSTACK   22
#define ACTION_BREAKPOINT   23
#define ACTION_ASSERT       24
#define ACTION_OBJ          25
#define ACTION_LIST         26
#define ACTION_HEAD         27
#define ACTION_TAIL         28
#define ACTION_PUSH         29
#define ACTION_POP          30
#define ACTION_IS_EMPTY     31
#define ACTION_IS_INT       32
#define ACTION_IS_STR       33
#define ACTION_IS_SYM       34
#define ACTION_IS_FUN       35
#define ACTION_IS_OBJ       36
#define ACTION_IS_LIST      37
#define ACTION_IS_BOOL      38
#define ACTION_FUNCTIOUS    39
#define ACTION_VERSION      40
#define ACTION_SKIP_CODE    41
#define ACTION_RETURN       42
#define ACTIONS             43

#define SYMACTION_RANGE_START (ACTION_SETMETHDEF)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)
