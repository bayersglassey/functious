
# Types

### VOID

```
%void
```

### BOOL

### INT

### ERR

### SYM

```
`name
```

### OBJ

```
($ 1 =.x 2 =.y) =obj
obj .x # 1
obj .y # 2
```

### ARR

```
(' 10 =>> 20 =>>) =arr
arr 0 .' # 10
arr 1 .' # 20
arr << # (' 20 =>>) 10
arr >> # (' 10 =>>) 20
```

### LAMBDA

```
[=n (n 0 ==) ? 1 : (n 2 **) ;]
```

### STR

```
"A string with escaped \"quotes\" and new\nlines"
```
