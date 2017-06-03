
It's early yet, but we might as well have a README!

# Functious

Functious is a tiny, purely-functional scripting language, embeddable in C.  
Its only goal is to provide pure functions and immutable data.  

# Installation & quick start

Just compile and run. There's a `compile` script which uses `gcc` and produces an executable called `main`.  
Running `main` with no arguments shows the various options.  

```
    ./compile
    ./main
```

UPDATE: Actually at the moment I'm working on the bytecode compiler.  
It's set up as a separate program with its own entry point, so compile and run like this:  

```
    ./compile_bytecode
    ./main
```

The bytecode has its own (text-based) syntax.  
The compiler can read from files or command-line arguments (using the `-c` option).  
I'm using `.fts` as a file extension for Functious source, but the compiler will accept any file.  

```
    ./main myfile1.fts myfile2.fts

    # equivalently:
    ./main -f myfile1.fts -f myfile2.fts

    ./main -c '
        1 =x 2 =y
    ' -c '
        ?obj x y ..+ =.sum =my_obj
    '

    ./main -f mylibrary.fts -c '
        my_library .function =f
        3 f @
    '
```

The bytecode [has its own README](../src/README_BYTECODE.md).

# Example

Functious has no IO primitives, only abstract data types: but we can use those to model an IO system.  
Here's such a model, which looks similar to Haskell's IO system (but without monads, thank God):  

```
    # using only function, object, and string literals, let's model an IO system:

    line_io_syscall = type: line: continuation: $(
        type = type
        line = line
        continuation = continuation
    )

    exit = return_value: $(
        type = "exit"
        return_value = return_value
    )

    getline = line_io_syscall @ "getline"
    putline = line_io_syscall @ "putline"


    # use it like this:

    getline @ "Enter some text: " @ text:
    putline @ ("The text was: ".append @ text) @ ():
    exit @ 0
```

Again, this code doesn't actually do any IO.  
What it does is evaluate to the following object:  

```
    $(
        type = "getline"
        line = "Enter some text: "
        continuation = text: $(
            type = "putline"
            line = "The text was: ".append @ text
            continuation = (): $(
                type = "exit"
                return_value = 0
            )
        )
    )
```

To make this do real IO, we would write an event loop in C which deconstructed such objects, and did various things based on the `type` string.  
For instance, when `type` is `"putline"`, we should presumably print the value of `line`, then call `continuation` with a nil argument, and loop.  

## Syntax

For now, the syntax consists of the bare minimum necessary to get the language off the ground.  
Operators like `+` and `-` can come later; for now they can be expressed as `x.add@y`, `x.sub@y`, etc.  

### Application

`f @ x`, `(x: x) @ '(1 2 3)`, etc.  

### Reverse Application

`x @@ f` is the same as `f @ x`.

### Dot

`p.x`, `1.add @ 2`, etc.  

### Assignment

`x = 1`.

## Literals & Native Types

### Integers

`123`, `0`, etc.  
No negative integer literals at the moment; -3 would be `3.neg`.  

### Strings

`"Abc 123"`, `"Line 1\nLine 2"`, `"Backslash: \\"`, `"s = \"string\".reverse"` etc.  
The only only valid escape sequences at the moment are `\n`, `\"`, and `\\`.  

### Lists

`'()`, `'(1 2 3)`, etc.  
Lists are more or less equivalent to objects: `'(1 2)` is like `$(h=1 t=$(h=2 t=$()))`.  

### Functions

`x: x`, `x: '(x x)`, `'(x y): x.add@y`, `$(x y): x.add@y`, etc.  
All functions take 1 argument and return 1 value.  
Multiple arguments/return values are achieved via pattern-matching on objects and lists.  

### Objects

`$()`, `$(x=1 y=2)`, etc.  

* Syntax for getting an attribute: `a.b`. For example, `$(x=1 y=2).y` is the same as `2`.

* Syntax for setting an attribute: `a.(b = c)`. For example, `$(x=1 y=2).(y=3 z=4)` is the same as `$(x=1 y=3 z=4)`.

* Syntax for methods: `$(self:  a = ...)`. For example, `$(self: x=1 y=2 sum=self.x.add@(self.y))`.

### Nil

`()`.  
The equivalent of C's `NULL`, Lua's `nil`, LISP's `'()`, etc.  
Can be pattern-matched against, which gives us a way to express functions which take no argument: `f = (): ...`, called with `f@()`.  
