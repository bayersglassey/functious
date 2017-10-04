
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

The following should get you a working executable:  

`gcc -o main src/*.c src/util/*.c`
