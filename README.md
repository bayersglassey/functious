
# Functious

## What is it

Functious is a tiny, purely-functional language.  
Its only goal is to provide pure functions and immutable data: it requires a host language for everything else.  
It has a simple C interface with which values can be created and inspected, functions called, memory usage monitored, etc.  
Finally, all values are trivially serializable as plaintext.  

## Documentation

Not much at the moment.  

[List of native types and their bytecode ops](docs/actions.txt)

## Installation & quick start

The main library is in src/fus/, and doesn't have a main().  
There are two test apps included, which make use of the library, and define their own main().  
These are the CLI app in /src/cli/, and the GUI app (using the SDL library) in /src/sdl/.  
There is a short "compile" script which will use GCC to produce an executable "main".  
For example:

    `compile cli && main`

And

    `compile sdl && main`
