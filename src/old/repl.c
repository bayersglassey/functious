
#include <stdio.h>
#include "includes.h"

#define FUS_LINE_BUFSIZE 256

int fus_getline(FILE *f, char *s){
    char *s2 = fgets(s, FUS_LINE_BUFSIZE, f);
    return s2 != NULL;
}

int fus_repl(){
    printf("Welcome to the REPL.\n");

    struct nametable_t *nametable = make_nametable();

    struct fus_state_t state;
    fus_init_state(&state, stderr, nametable);
    {
        fus_state_push_int(&state, 1);
        fus_state_push_int(&state, 2);
        fus_state_swap(&state);
        int i;
        fus_state_pop_int(&state, &i);
        printf("Got int: %i, expected: 1\n", i);
    }
    fus_cleanup_state(&state);

    return 0;
}

