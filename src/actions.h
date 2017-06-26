
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", "Comment", "Err", \
    "SetMethDef", "SetMeth", "SetProfDef", "SetProp", "GetMethDef", "GetMeth", \
    "GetPropDef", "GetProp", "SetVar", "GetVar", "GetUpval", "Meth", "Prop", "Dup", "Drop", "Swap", "ThenElse", \
    "Print", "PrintStack", "Breakpoint", "Assert", "MakeObj", "MakeList", "Head", "Tail", "Push", "Pop", "Eq", \
    "IsEmpty", "IsInt", "IsStr", "IsSym", "IsFun", "IsObj", "IsList", "IsBool", "Rec", "Functious", "Version" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", "", "err", \
    "=::", "=..", "=:", "=.", "::", "..", \
    ":", ".", "=", "", "", "..", ".", "dup", "drop", "swap", "", \
    "print", "printstack", "breakpoint", "assert", "$", "", "head", "tail", "push", "pop", "==", \
    "is_empty", "is_int", "is_str", "is_sym", "is_fun", "is_obj", "is_list", "is_bool", "rec", "functious", "version" \
};

#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, 0, 1, \
    -1, -1, -1, -1, 0, -1, \
    0, 0, -1, 1, 1, -2, -1, 1, -1, 0, -1, \
    -1, 0, 0, -1, 1, 1, 0, 0, -1, 1, -1, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 \
};

#if INTERFACE
    enum action_e {
        ACTION_NONE,
        ACTION_APPLY,       // @
        ACTION_MKLAMBDA,    // [...]
        ACTION_LITERAL,     // 123 "abc" [...]
        ACTION_COMMENT,     // # comment
        ACTION_ERR,         // ,err
        ACTION_SETMETHDEF,  // =::x
        ACTION_SETMETH,     // =..x
        ACTION_SETPROPDEF,  // =:x
        ACTION_SETPROP,     // =.x
        ACTION_GETMETHDEF,  // ::x
        ACTION_GETMETH,     // ..x
        ACTION_GETPROPDEF,  // :x
        ACTION_GETPROP,     // .x
        ACTION_SETVAR,      // =x
        ACTION_GETVAR,      // x
        ACTION_GETUPVAL,    // x
        ACTION_METH,        // ..
        ACTION_PROP,        // .
        ACTION_DUP,
        ACTION_DROP,
        ACTION_SWAP,
        ACTION_THENELSE,
        ACTION_PRINT,
        ACTION_PRINTSTACK,
        ACTION_BREAKPOINT,
        ACTION_ASSERT,
        ACTION_MKOBJ,
        ACTION_MKLIST,
        ACTION_HEAD,
        ACTION_TAIL,
        ACTION_PUSH,
        ACTION_POP,
        ACTION_EQ,
        ACTION_IS_INT,
        ACTION_IS_STR,
        ACTION_IS_SYM,
        ACTION_IS_FUN,
        ACTION_IS_OBJ,
        ACTION_IS_LIST,
        ACTION_IS_BOOL,
        ACTION_IS_EMPTY,
        ACTION_REC,
        ACTION_FUNCTIOUS,
        ACTION_VERSION,
        ACTIONS
    };
#endif

#define SYMACTION_RANGE_START (ACTION_SETMETHDEF)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)
