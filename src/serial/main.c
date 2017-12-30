
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"
#include "fus/nametable.h"
#include "fus/action_info.h"
#include "fus/value.h"


int main(int n_args, char *args[]){
    struct fus_serializer_t *serializer;
    RET_IF_NZ(fus_serializer_argparse(FUS_SERIALIZER_FRAME_TYPE_PAREN, n_args, args, &serializer));

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
    printf("REPR: "); fus_value_repr(stdout, value, serializer->nametable, serializer->action_infos, 0); printf("\n");

    printf("REPR:\n");
    fus_value_repr(stdout, value, serializer->nametable, serializer->action_infos, 2); printf("\n");

    /*
    int x, y, z, w;
    struct fus_value_t val1, val2;
    RET_IF_NZ(fus_value_scan(value, "'(i '(i y) *)", &x, &y, &z, &val1));
    printf("SCANNED: %i, %i, %i, ", x, y, z); fus_value_repr_atom(stdout, val1, serializer->nametable, serializer->action_infos); printf("\n");
    */

    printf("OK!\n");
    return 0;
}
