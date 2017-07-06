
#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", "Comment", "Err", "True", "False", "Nil", \
    "SetMeth", "SetProp", "GetMeth", "GetProp", "SetVar", "GetVar", "GetUpval", \
    "Dup", "Drop", "Swap", "ThenElse", \
    \
    "Print", "PrintStack", "PrintVars", "PrintUpvals", "Breakpoint", "Assert", \
    "MakeObj", "MakeList", "Head", "Tail", "Push", "Pop", "EQ", "NE", "LT", "LE", "GE", "GT", \
    "Pos", "Neg", "Add", "Sub", "Mul", "Div", "Mod", "Pow", "Not", "And", "Or", \
    "IsInt", "IsStr", "IsSym", "IsLambda", "IsObj", "IsNil", "IsList", "IsBool", "IsErr", "Rec", "Functious", "Version" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", "", "err", "true", "false", "nil", \
    "=.@", "=.", ".@", ".", "=", "", "", \
    "%", "->", "/", "", \
    \
    "print", "printstack", "printvars", "printupvals", "breakpoint", "assert", \
    "$", "", "head", "tail", "<<", ">>", "==", "!=", "<", "<=", ">=", ">", \
    "+", "-", "++", "--", "**", "//", "%%", "^^", "!", "&&", "||", \
    "is_int", "is_str", "is_sym", "is_lambda", "is_obj", "is_nil", "is_list", "is_bool", "is_err", "rec", "functious", "version" \
};

#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, 0, 1, 1, 1, 1, \
    -1, -1, 0, 0, -1, 1, 1, \
    1, -1, 0, 0, \
    \
    -1, 0, 0, 0, 0, -1, \
    1, 0, 0, 0, -1, 1, -1, -1, -1, -1, -1, -1, \
    0, 0, -1, -1, -1, -1, -1, -1, 0, -1, -1, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 \
};

#if INTERFACE
    enum action_e {
        ACTION_NONE,
        ACTION_APPLY,       // @
        ACTION_MKLAMBDA,    // [...]
        ACTION_LITERAL,     // 123 "abc" [...]
        ACTION_COMMENT,     // # comment
        ACTION_ERR,
        ACTION_TRUE,
        ACTION_FALSE,
        ACTION_NIL,

        ACTION_SETMETH,     // =.@x
        ACTION_SETPROP,     // =.x
        ACTION_GETMETH,     // .@x
        ACTION_GETPROP,     // .x

        ACTION_SETVAR,      // =x
        ACTION_GETVAR,      // x
        ACTION_GETUPVAL,    // x

        ACTION_DUP,         // %
        ACTION_DROP,        // ->
        ACTION_SWAP,        // /
        ACTION_THENELSE,    // ? : ;

        ACTION_PRINT,
        ACTION_PRINTSTACK,
        ACTION_PRINTVARS,
        ACTION_PRINTUPVALS,
        ACTION_BREAKPOINT,
        ACTION_ASSERT,
        ACTION_MKOBJ,       // $
        ACTION_MKLIST,      // '
        ACTION_HEAD,
        ACTION_TAIL,
        ACTION_PUSH,        // <<
        ACTION_POP,         // >>
        ACTION_EQ,          // ==
        ACTION_NE,          // !=
        ACTION_LT,          // <
        ACTION_LE,          // <=
        ACTION_GE,          // >=
        ACTION_GT,          // >

        ACTION_POS,          // +
        ACTION_NEG,          // -
        ACTION_ADD,          // ++
        ACTION_SUB,          // --
        ACTION_MUL,          // **
        ACTION_DIV,          // //
        ACTION_MOD,          // %%
        ACTION_POW,          // ^^
        ACTION_NOT,          // !
        ACTION_AND,          // &&
        ACTION_OR,          // ||

        ACTION_IS_INT,
        ACTION_IS_STR,
        ACTION_IS_SYM,
        ACTION_IS_LAMBDA,
        ACTION_IS_OBJ,
        ACTION_IS_NIL,
        ACTION_IS_LIST,
        ACTION_IS_BOOL,
        ACTION_IS_ERR,
        ACTION_REC,
        ACTION_FUNCTIOUS,
        ACTION_VERSION,
        ACTIONS
    };
#endif

#define SYMACTION_RANGE_START (ACTION_SETMETH)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)
