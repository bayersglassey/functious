
# Functious

Functious is a tiny, purely-functional language.  
Its only goal is to provide pure functions and immutable data.  
Values and code are trivially serializable, so that programs and data structures can be passed around as text.  
It has a simple C interface, allowing values to be inspected, created, and transformed.  

At this stage in development, the focus is on stability and correctness.  
Therefore the only available syntax is a high-level bytecode.  
Once all data structures and basic features of the interpreter are complete,
a compiler will be written (in the bytecode) for a language with a nicer syntax, with the bytecode as the target language.  


# Installation & quick start

The code is very small, so there's no makefile yet.  
The following should get you a working executable:  

```gcc -o fusi src/*/*.c src/*.c```

The following runs the test suite (a very simple shell script):  

```./runtests.sh```

The interpreter is called `fusi`. (If there were a compiler, it would be called `fusc`).  
Source files have the `.fus` extension.  
See `fusi --help` for command-line arguments.  

```
# Basic types:

"Hello World"    # string
'(1 2 3)         # list
($ 1 =.x 2 =.y)  # object
1 2 <<           # pair

[=x [=y x y <<]] =pair  # function
pair "A" @ "B" @
# result should be: ("A" "B" <<)
```
