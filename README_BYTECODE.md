
# Functious bytecode

This readme is just an outline for now...  

## Syntax

The bytecode language has a text representation, and is designed to be reasonably easy to write by hand.  
The plan is to write the compiler for Functious in it.  

All tokens must be separated by whitespace, with the partial exception of parentheses/brackets/braces:  
The opening symbol can be immediately followed by non-whitespace, and the closing symbol can be immediately preceded by non-whitespace.  
For example, the following is valid: `a (b c d) e`  

Comments begin with `#` and go to end of line: `1 2 #this is a comment`  

Each opcode is represented by a single token, with 1 exception: functions are written `[ <function body> ]`.  
For instance, here is a function which increments its argument: `[1 ..+]`  

Parentheses can be used to indicate a certain "stack effect" (to use Forth terminology).  
They don't generate opcodes or anything -- they're essentially a kind of comment, or static typing mechanism.  
Specifically, executing `( ... )` on a given stack must have the effect of pushing a single value onto the stack.  
For instance, the following lines of bytecode are equivalent, but have increasingly well-documented stack effects:  
`obj .x obj .y ..+ =sum`  
`(obj .x obj .y ..+) =sum`  
`((obj .x) (obj .y) ..+) =sum`  
`(((obj) .x) ((obj) .y) ..+) =sum` (this is taking things a bit far, but still correct)  

## Example

Given the following Functious code:  

```
    my_function = o: o.(sum = o.x + o.y)
    my_object = $(
        x = 1
        y = 2
    )
    another_object = my_function @ my_object
```

The compiled bytecode would look something like (or probably exactly like):  

```
    [=o
        o (o .x o .y ..+) =.sum
    ] =my_function

    ?obj
        1 =.x
        2 =.y
    =my_object

    my_object my_function @ =another_object
```

## Opcodes ("actions")

In the source, I've called opcodes "actions".  
They are listed in `src/bytecode/actions.h`.  
Some actions take a single argument:  

* The `ACTION_LITERAL` opcode is followed by a value (a `struct value_t`).

* The opcodes in range `ACTION_NAME_RANGE_START` - `ACTION_NAME_RANGE_END` are followed by an offset (probably just going to be `int`).
