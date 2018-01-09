
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"
#include "fus/nametable.h"
#include "fus/action.h"
#include "fus/value.h"
#include "fus/fun.h"



int main(int n_args, char *args[]){
    struct fus_serializer_t *serializer;
    RET_IF_NZ(fus_serializer_argparse(FUS_SERIALIZER_FRAME_TYPE_PAREN, n_args, args, &serializer));

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));

    printf("REPR:\n");
    fus_value_repr(stdout, value, serializer->nametable, 2); printf("\n");

    if(!fus_value_is_arr(value, FUS_BUILTIN_CODE)){
        ERR_INFO();
        fprintf(stderr, "Expected code\n");
        return 2;
    }

    struct fus_arr_t *fun = create_fun(value.u.a);

    int e = 0;
    while(e == 0){
        fus_value_repr(stdout, fus_value_arr(fun), serializer->nametable, 0); printf("\n");
        e = step(fun);
    }
    if(e == 3)printf("RETURNING:\n");
    else printf("EXITING WITH CODE %i:\n", e);
    fus_value_repr(stdout, fus_value_arr(fun), serializer->nametable, 0); printf("\n");

    printf("OK!\n");
    return 0;
}
