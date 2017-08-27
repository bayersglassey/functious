
# Functious

## What is it

Functious is a tiny, purely-functional language.  
Its only goal is to provide pure functions and immutable data.  
Values and code are trivially serializable, so that programs and data structures can be examined and passed around as text.  
It has a simple C interface with which values can be created and inspected, functions can be called, memory usage can be monitored, etc.  

At this stage in development, the focus is on stability and correctness.  
Therefore the only available syntax is a high-level bytecode.  
Once the bytecode reaches a certain level of maturity, it will be used to write a compiler
for a language with a nicer syntax, compiling to the bytecode.  


## Why does it exist

I found myself trying to build large, dynamic data structures in pure C, and apply transformations to them.  
I didn't enjoy it.  

Applying pure functions to data structures would seem like a good use case for purely functional languages.  
But there doesn't seem to be a widely accepted "minimalist" functional language.  
Haskell and OCaml are the big names, but they're bulky.  
Scheme calls itself functional, but has side-effects <mumble>and too many parentheses sorry</mumble>.  
We seem to be missing a language which is like the (None, bool, int, str, dict, list, lambda) fragment of Python,
but with serializable lambdas and no side-effects.  
In other words, something like "JSON with lambdas", but as a serious language (?).  
Functious wants to be that language.  
"Serious language" may be a stretch goal, but "not just a toy" is a guiding principle.  

Functious only has abstract data types, such as integers, lists, objects, and pure functions.  
Accordingly, there is no native representation for things like files, I/O, time, etc.  
Unlike Python, it can not be extended with types written by the user in C.  
Unlike Haskell, it does not provide hooks for calling unsafe code at runtime.  
Every call to Functious code accepts a Functious value as its input, and returns a Functious value as its output
(or reports a fatal error such as out-of-memory).  
Every Functious value can be dumped to, and loaded from, a text representation: plain Functious code which will re-create the value when run.  


## Current status

The bytecode is nearing completion.  
Some few key opcodes and features are not yet implemented.  
Errors and debugging tools are in the works, and included in the tests.  

The test runner is `runtests.sh`.  
The test suite is in `/tests`, with each subdirectory representing a test.  
For information on how tests work, see `runtests.sh --help`.  
By default, the runner also attempts to load all `.fus` files in `/lib`.  

In the `/lib` subdirectory are various libraries written in Functious.  
Most of them include tests, implemented as Functious assertions at the end of the file.  
The test suite includes all these libraries, so they stay up to date with the language.  
They therefore may also serve somewhat as tutorials.  

The official documentation is in `/docs` and this README.  
However, these are incomplete and can go out of date.  
Therefore, please consider the tests and libraries a reliable alternate source of documentation!  


## Installation & quick start

The code is very small, so there's no makefile yet.  
The following should get you a working executable:  

`gcc -o fusi src/*/*.c src/*.c`

The following runs the test suite:  

`./runtests.sh`

The interpreter is called `fusi`. (If there were a compiler, it would be called `fusc`).  
Simplest usage: `fusi FILE`  
Source files have the `.fus` extension.  
See `fusi --help` for command-line arguments.  
Have a look at some libraries in `/lib` to get the flavour, or read the docs in `/docs`.  
