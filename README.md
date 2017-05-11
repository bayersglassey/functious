
It's early yet, but we might as well have a README!

# Functious

Functious is a tiny, purely-functional scripting language, embeddable in C.  
Its only goal is to provide pure functions and immutable data.  
To that end, it has no concept of IO: the Functious C library will provide only the means to compile, evaluate, and examine Functious values.  

Given such a language, it's still possible to model a purely-functional IO system.  
Here's such a system, written in Functious, which looks kind of like Haskell's IO system (but without monads, thank God):  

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

This code doesn't actually do any IO, because Functious can't do IO.  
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

To make this do real IO, we would need to write an event loop in C which deconstructed this kind of functious object,
and did various things based on the `type` string.  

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
