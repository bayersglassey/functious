
# Functious

## What is it

Functious is a tiny, purely-functional language.  
Its only goal is to provide pure functions and immutable data.  
Values and code are trivially serializable, so that programs and data structures can be examined and passed around as text.  
It has a simple C interface with which values can be created and inspected, functions can be called, memory usage can be monitored, etc.  
Wrapper libraries can therefore be written to hook Functious APIs which model I/O etc up to "the real thing".  
But the language itself is severely limited by design.  

At this stage in development, the focus is on stability and correctness.  
Therefore the only available syntax is a high-level bytecode.  
Once the bytecode reaches a certain level of maturity, it will be used to write a compiler
for a language with a nicer syntax, compiling to the bytecode.  


## Why does it exist

I found myself trying to build large, dynamic data structures in pure C, and apply transformations to them.  
I didn't enjoy it.  

Applying pure functions to data structures would seem like a good use case for a purely functional language.  
But there doesn't seem to be a widely accepted "minimalist" functional language.  
The serious ones all seem quite bulky, and seem to be in competition with general-purpose imperative languages.  
Functious, on the other hand, is meant to be embedded in a host language, with all communication
occurring via static data structures.  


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
