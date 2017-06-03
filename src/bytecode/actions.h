
#define ACTION_NONE          0
#define ACTION_FUNCTIOUS     1
#define ACTION_VERSION       2
#define ACTION_GETVAR        3 // x
#define ACTION_GETPROP       4 // .x
#define ACTION_GETPROPDEF    5 // :x
#define ACTION_GETMETH       6 // ..x
#define ACTION_GETMETHDEF    7 // ::x
#define ACTION_SETVAR        8 // =x
#define ACTION_SETPROP       9 // =.x
#define ACTION_SETPROPDEF   10 // =:x
#define ACTION_SETMETH      11 // =..x
#define ACTION_SETMETHDEF   12 // =::x
#define ACTION_PROP         13 // .
#define ACTION_METH         14 // ..
#define ACTION_DUP          15
#define ACTION_DROP         16
#define ACTION_SWAP         17
#define ACTION_PRINT        18
#define ACTION_PRINTSTACK   19
#define ACTION_BREAKPOINT   20
#define ACTION_ASSERT       21
#define ACTION_OBJ          22
#define ACTION_LIST         23
#define ACTION_HEAD         24
#define ACTION_TAIL         25
#define ACTION_PUSH         26
#define ACTION_POP          27
#define ACTION_IS_EMPTY     28
#define ACTION_IS_INT       29
#define ACTION_IS_STR       30
#define ACTION_IS_SYM       31
#define ACTION_IS_FUN       32
#define ACTION_IS_OBJ       33
#define ACTION_IS_LIST      34
#define ACTION_IS_BOOL      35
#define ACTION_MKLAMBDA     36
#define ACTION_LITERAL      37
#define ACTION_APPLY        38
#define ACTIONS             39

#define ACTION_NAME_RANGE_START (ACTION_GETVAR)
#define ACTION_NAME_RANGE_END   (ACTION_SETMETHDEF + 1)

#define ACTION_TITLES { \
    "None", "Functious", "Version", "GetVar", "GetProp", "GetPropDef", "GetMeth", "GetMethDef", \
    "SetVar", "SetProp", "SetProfDef", "SetMeth", "SetMethDef", "Prop", "Meth", "Dup", "Drop", "Swap", \
    "Print", "PrintStack", "Breakpoint", "Assert", "Obj", "List", "Head", "Tail", "Push", "Pop", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "MakeLambda", "Literal", \
    "Apply" \
};
