
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"
#include "fus/nametable.h"
#include "fus/action_info.h"
#include "fus/walk.h"


void repr(struct fus_value_t value){
    struct fus_walk_t walk = fus_walk_start(value);
    printf("REPR:\n");
    while(walk.state != FUS_WALK_STATE_DONE){
        for(int i = 0; i < walk.depth + 1; i++)printf("  ");
        if(walk.state == FUS_WALK_STATE_OPEN){
            printf("(\n");
        }else if(walk.state == FUS_WALK_STATE_CLOSE){
            printf(")\n");
        }else{
            printf("x\n");
        }
        walk = fus_walk_next(walk);
    }
}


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
            free(s);
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *s = args[i];
            fus_serializer_load(serializer, s);
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }

    RET_IF_NZ(fus_serializer_serialize(serializer));

    struct fus_value_t value;
    RET_IF_NZ(fus_serializer_pop_frame(serializer, &value));
    printf("GOT: "); fus_value_repr(stdout, action_infos, nametable, value, 0, 0, true); printf("\n");

    repr(value);

    printf("OK!\n");
    return 0;
}
