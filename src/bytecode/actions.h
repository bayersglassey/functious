
#define ACTION_NONE          0
#define ACTION_FUNCTIOUS     1
#define ACTION_VERSION       2
#define ACTION_GETVAR        3 // x
#define ACTION_GETUPVAL      4 // x
#define ACTION_GETPROP       5 // .x
#define ACTION_GETPROPDEF    6 // :x
#define ACTION_GETMETH       7 // ..x
#define ACTION_GETMETHDEF    8 // ::x
#define ACTION_SETVAR        9 // =x
#define ACTION_SETPROP      10 // =.x
#define ACTION_SETPROPDEF   11 // =:x
#define ACTION_SETMETH      12 // =..x
#define ACTION_SETMETHDEF   13 // =::x
#define ACTION_PROP         14 // .
#define ACTION_METH         15 // ..
#define ACTION_DUP          16
#define ACTION_DROP         17
#define ACTION_SWAP         18
#define ACTION_PRINT        19
#define ACTION_PRINTSTACK   20
#define ACTION_BREAKPOINT   21
#define ACTION_ASSERT       22
#define ACTION_OBJ          23
#define ACTION_LIST         24
#define ACTION_HEAD         25
#define ACTION_TAIL         26
#define ACTION_PUSH         27
#define ACTION_POP          28
#define ACTION_IS_EMPTY     29
#define ACTION_IS_INT       30
#define ACTION_IS_STR       31
#define ACTION_IS_SYM       32
#define ACTION_IS_FUN       33
#define ACTION_IS_OBJ       34
#define ACTION_IS_LIST      35
#define ACTION_IS_BOOL      36
#define ACTION_MKLAMBDA     37
#define ACTION_LITERAL      38
#define ACTION_APPLY        39
#define ACTIONS             40

#define ACTION_NAME_RANGE_START (ACTION_GETVAR)
#define ACTION_NAME_RANGE_END   (ACTION_SETMETHDEF + 1)

#define ACTION_TITLES { \
    "None", "Functious", "Version", "GetVar", "GetUpval", "GetProp", "GetPropDef", "GetMeth", "GetMethDef", \
    "SetVar", "SetProp", "SetProfDef", "SetMeth", "SetMethDef", "Prop", "Meth", "Dup", "Drop", "Swap", \
    "Print", "PrintStack", "Breakpoint", "Assert", "Obj", "List", "Head", "Tail", "Push", "Pop", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "MakeLambda", "Literal", \
    "Apply" \
};
