
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"
#include "fus/nametable.h"
#include "fus/action_info.h"
#include "fus/value.h"



int main(int n_args, char *args[]){

    struct fus_nametable_t *nametable;
    struct fus_action_info_t action_infos[FUS_ACTIONS];
    fus_action_infos_init(action_infos);
    nametable = fus_nametable_create();
    struct fus_serializer_t *serializer = fus_serializer_create(action_infos, nametable);
    RET_IF_NZ(fus_serializer_push_frame(serializer, FUS_SERIALIZER_FRAME_TYPE_PAREN));

    for(int i = 1; i < n_args; i++){
        if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *s = load_file(filename);
            if(s == NULL)return 1;
            fus_serializer_load(serializer, s);
            RET_IF_NZ(fus_serializer_serialize(serializer));
            free(s);
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *s = args[i];
            fus_serializer_load(serializer, s);
            RET_IF_NZ(fus_serializer_serialize(serializer));
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }

    if(serializer->frame->parent != NULL){
        ERR_INFO(); fprintf(stderr, "Unclosed block\n"); return 2;
        return 2;
    }

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
    printf("REPR: "); fus_value_repr(stdout, value, nametable, action_infos, 0); printf("\n");

    printf("REPR:\n");
    fus_value_repr(stdout, value, nametable, action_infos, 2); printf("\n");

    int x, y, z, w;
    struct fus_value_t val1, val2;
    RET_IF_NZ(fus_value_scan(value, "'(i '(i y) *)", &x, &y, &z, &val1));
    printf("SCANNED: %i, %i, %i, ", x, y, z); fus_value_repr_atom(stdout, val1, nametable, action_infos); printf("\n");

    printf("OK!\n");
    return 0;
}
