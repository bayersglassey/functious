
# Functious

Functious is a tiny, purely-functional language.  
Its only goal is to provide pure functions and immutable data.  
Values and code are trivially serializable, so that programs and data structures can be passed around as text.  
It has a simple C interface, allowing values to be inspected, created, and transformed.  


# Installation & quick start

Functious is just entering the alpha stage. I'm trying to figure out how best to package it.  
For now, the following should get you a working executable:  

```gcc -o fusi src/*/*.c src/*.c```

The interpreter is called `fusi` and a compiler would be called `fusc`.  
Source files have the `.fus` extension.  
See `fusi --help` for command-line arguments.  
To compile and run code from stdin, use `fusi -`.  
It stops reading from stdin once it encounters 2 consecutive blank lines.  
You can copy-paste the following (followed by 2 blank lines) as a test:  

```
# Basic types:

"Hello World"    # string
(1 2 3 ')        # list
($ 1 =.x 2 =.y)  # object

[=x [=y (x y ')]] =pair  # function
pair "A" @ "B" @
# result should be: ("A" "B" ')
```
