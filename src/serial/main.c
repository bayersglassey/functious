
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/util.h"
#include "fus/serializer.h"


int main(int n_args, char *args[]){

    for(int i = 1; i < n_args; i++){
        if(strcmp(args[i], "-f") == 0){
            i++;
            char *filename = args[i];
            char *buffer = load_file(filename);
            if(buffer == NULL)return 1;
            // RET_IF_NZ(fus_vm_exec(vm, buffer));
            free(buffer);
        }else if(strcmp(args[i], "-c") == 0){
            i++;
            char *code = args[i];
            // RET_IF_NZ(fus_vm_exec(vm, code));
        }else{
            printf("Unrecognized option: %s\n", args[i]); return 2;
        }
    }


    return 0;
}
