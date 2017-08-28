
#define BUILTIN "%"

#define ACTION_TITLES { \
    "None", "Apply", "MakeLambda", "Literal", "Comment", "Err", "True", "False", "Void", \
    "SetProp", "PopProp", "GetProp", "SetVar", "GetVar", "GetUpval", \
    "Dup", "Drop", "Swap", "Nip", "Tuck", "Over", "ThenElse", "Import", \
    \
    "Print", "PrintStack", "PrintVars", "PrintUpvals", "Breakpoint", "Assert", \
    "MakeObj", "MakeArray", "EnterMakeArray", "EnterArrayFront", "EnterArrayBack", "MakePair", "BreakPair", \
    "SetArray", "GetArray", "PopArray", "PushArrayFront", "PopArrayFront", "PushArrayBack", "PopArrayBack", "ArrayLength", "Concatenate", \
    \
    "EQ", "NE", "LT", "LE", "GE", "GT", \
    "Pos", "Neg", "Add", "Sub", "Mul", "Div", "Mod", "Pow", "Not", "And", "Or", \
    "IsInt", "IsStr", "IsSym", "IsLambda", "IsObj", "IsArray", \
    "IsPair", "IsBool", "IsErr", "IsVoid", "Rec", "SourceInfo", \
    \
    "Str2Arr", "Arr2Str" \
};

#define ACTION_KEYWORDS { \
    "", "@", "", "", "", BUILTIN "err", BUILTIN "true", BUILTIN "false", BUILTIN "void", \
    "=.", "..", ".", "=", "", "", \
    BUILTIN "dup", BUILTIN "drop", BUILTIN "swap", BUILTIN "nip", BUILTIN "tuck", BUILTIN "over", "", "", \
    \
    BUILTIN "print", BUILTIN "printstack", BUILTIN "printvars", BUILTIN "printupvals", BUILTIN "breakpoint", BUILTIN "assert", \
    "$", "'", "", "", "", "=,,", ",,", \
    "=.'", ".'", "..'", "=<<", "<<", "=>>", ">>", BUILTIN "len", BUILTIN "concat", \
    \
    "==", "!=", "<", "<=", ">=", ">", \
    "+", "-", "++", "--", "**", "//", "%%", "^^", "!", "&&", "||", \
    BUILTIN "is_int", BUILTIN "is_str", BUILTIN "is_sym", BUILTIN "is_lambda", BUILTIN "is_obj", BUILTIN "is_arr", \
    BUILTIN "is_pair", BUILTIN "is_bool", BUILTIN "is_err", BUILTIN "is_void", BUILTIN "rec", "", \
    \
    BUILTIN "str2arr", BUILTIN "arr2str" \
};

#define ACTION_STACK_EFFECTS { \
    0, -1, 1, 1, 0, 1, 1, 1, 1, \
    -1, 1, 0, -1, 1, 1, \
    1, -1, 0, -1, 1, 1, 0, 1, \
    \
    -1, 0, 0, 0, 0, -1, \
    1, 1, 0, 0, 0, -1, 1, \
    -2, -1, 0, -1, 1, -1, 1, 0, -1, \
    \
    -1, -1, -1, -1, -1, -1, \
    0, 0, -1, -1, -1, -1, -1, -1, 0, -1, -1, \
    0, 0, 0, 0, 0, 0, \
    0, 0, 0, 0, 1, 0, \
    \
    0, 0 \
};

#if INTERFACE
    enum action_e {
        ACTION_NONE,
        ACTION_APPLY,       // @
        ACTION_MKLAMBDA,    // [...]
        ACTION_LITERAL,     // 123 "abc" `x
        ACTION_COMMENT,     // # comment
        ACTION_ERR,
        ACTION_TRUE,
        ACTION_FALSE,
        ACTION_VOID,

        ACTION_SETPROP,     // =.x
        ACTION_POPPROP,     // ..x
        ACTION_GETPROP,     // .x

        ACTION_SETVAR,      // =x
        ACTION_GETVAR,      // x
        ACTION_GETUPVAL,    // x

        ACTION_DUP,    // x -> x x
        ACTION_DROP,   // x ->
        ACTION_SWAP,   // x y -> y x
        ACTION_NIP,    // x y -> y
        ACTION_TUCK,   // x y -> y x y
        ACTION_OVER,   // x y -> x y x

        ACTION_THENELSE,    // ? : ;
        ACTION_IMPORT,

        ACTION_PRINT,
        ACTION_PRINTSTACK,
        ACTION_PRINTVARS,
        ACTION_PRINTUPVALS,
        ACTION_BREAKPOINT,
        ACTION_ASSERT,

        ACTION_MKOBJ,         // $
        ACTION_MKARR,         // '
        ACTION_EMKARR,        // '(...)
        ACTION_FEARR,         // <<(...)
        ACTION_BEARR,         // >>(...)
        ACTION_MKPAIR,        // =,,
        ACTION_BRKPAIR,       //  ,,
        ACTION_SETARR,        // =.'
        ACTION_GETARR,        //  .'
        ACTION_POPARR,        // ..'
        ACTION_FPUSHARR,      // =<<
        ACTION_FPOPARR,       //  <<
        ACTION_BPUSHARR,      // =>>
        ACTION_BPOPARR,       //  >>
        ACTION_LEN,
        ACTION_CONCAT,

        ACTION_EQ,           // ==
        ACTION_NE,           // !=
        ACTION_LT,           // <
        ACTION_LE,           // <=
        ACTION_GE,           // >=
        ACTION_GT,           // >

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
        ACTION_OR,           // ||

        ACTION_IS_INT,
        ACTION_IS_STR,
        ACTION_IS_SYM,
        ACTION_IS_LAMBDA,
        ACTION_IS_OBJ,
        ACTION_IS_ARR,
        ACTION_IS_PAIR,
        ACTION_IS_BOOL,
        ACTION_IS_ERR,
        ACTION_IS_VOID,
        ACTION_REC,
        ACTION_SRCINFO,

        ACTION_STR2ARR,
        ACTION_ARR2STR,

        ACTIONS
    };
#endif

#define SYMACTION_RANGE_START (ACTION_SETPROP)
#define SYMACTION_RANGE_END   (ACTION_GETPROP + 1)

