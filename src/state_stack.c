
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "state_stack.h"
#include "value.h"
#include "nametable.h"




/*********************
 * STATE STACK ENTRY *
 *********************/

/* TODO: Don't worry about attach, detach in this low-level stuff.
Let's make this stuff as simple as possible, and move all the refcount
stuff into fus_state_t. (...?) */

void fus_state_stack_entry_init(struct fus_state_stack_entry_t *entry){
    entry->y = -1;
    entry->value = fus_value_void(0);
}

void fus_state_stack_entry_cleanup(struct fus_state_stack_entry_t *entry){
    if(entry == NULL)return;
    fus_value_detach(entry->value, 1);
    fus_state_stack_entry_init(entry);
}

void fus_state_stack_entry_get(struct fus_state_stack_entry_t *entry, struct fus_value_t *value_ptr){
    *value_ptr = entry->value;
    fus_value_attach(entry->value, 1);
}

void fus_state_stack_entry_set(struct fus_state_stack_entry_t *entry, struct fus_value_t value){
    entry->value = value;
    fus_value_attach(value, 1);
}



/***************
 * STATE STACK *
 ***************/

/* TODO: Figure out the best way to set up entry names.
 * Push them one at a time? Specify them all along with a resize?
 */

void fus_state_stack_init(struct fus_state_stack_t *stack){
    stack->n_entries = 0;
    stack->entries_size = 0;
    stack->entries = NULL;
}

void fus_state_stack_cleanup(struct fus_state_stack_t *stack){
    if(stack == NULL)return;
    for(int i = 0; i < stack->n_entries; i++){
        fus_state_stack_entry_cleanup(&stack->entries[i]);
    }
    free(stack->entries);
    fus_state_stack_init(stack);
}

int fus_state_stack_resize(struct fus_state_stack_t *stack, int new_n_entries){
    int diff = new_n_entries - stack->n_entries;

    if(diff > 0){
        /* reallocate stack->entries, doubling the length of its array until large enough */

        int new_entries_size = stack->n_entries || 1;
        while(new_entries_size < new_n_entries)new_entries_size *= 2;

        struct fus_state_stack_entry_t *new_entries = realloc(
            stack->entries, sizeof(*new_entries) * new_entries_size);
        if(new_entries == NULL)return 1;

        for(int i = stack->entries_size; i < new_entries_size; i++){
            fus_state_stack_entry_init(&new_entries[i]);
        }

        stack->entries = new_entries;
        stack->entries_size = new_entries_size;
    }

    if(diff < 0){
        for(int i = stack->n_entries + diff; i < stack->n_entries; i++){
            fus_state_stack_entry_cleanup(&stack->entries[i]);
        }
    }

    stack->n_entries = new_n_entries;
    return 0;
}

void fus_state_stack_get(struct fus_state_stack_t *stack, int i, struct fus_value_t *value_ptr){
    fus_state_stack_entry_get(&stack->entries[i], value_ptr);
}

void fus_state_stack_set(struct fus_state_stack_t *stack, int i, struct fus_value_t value){
    fus_state_stack_entry_set(&stack->entries[i], value);
}

int fus_state_stack_push(struct fus_state_stack_t *stack, struct fus_value_t value){
    int old_n_entries = stack->n_entries;
    int new_n_entries = old_n_entries + 1;
    if(fus_state_stack_resize(stack, new_n_entries))return 1;
    fus_state_stack_set(stack, new_n_entries - 1, value);
    return 0;
}

int fus_state_stack_pop(struct fus_state_stack_t *stack, struct fus_value_t *value_ptr){
    int old_n_entries = stack->n_entries;
    if(old_n_entries < 1){
        return 1;
    }
    int new_n_entries = old_n_entries - 1;
    struct fus_value_t value = stack->entries[old_n_entries - 1].value;
    fus_value_attach(value, 1);
    if(fus_state_stack_resize(stack, new_n_entries)){
        fus_value_detach(value, 1);
        return 1;
    }
    *value_ptr = value;
    return 0;
}

int index_of(const char *s, int c){
    char *s2 = strchr(s, c);
    if(s2 == NULL)return -1;
    return s2 - s;
}

bool fus_state_stack_match_signature(struct fus_state_stack_t *stack, const char *s){
    /*
        Expects a stack signature, that is, a string s whose characters
        represent types.
        The string represents the stack (with TOS at right).
    */
    int index = 0;
    char c;

    while(c = s[index], c != '\0'){
        if(index >= stack->n_entries)return false;
        int type = index_of(FUS_TYPE_SIGNATURE, c);
        struct fus_state_stack_entry_t entry = stack->entries[index];
        if(c != '*' && type != entry.value.type)return false;
        index++;
    }
    return true;
}

void fus_state_stack_print_signature(FILE *file, struct fus_state_stack_t *stack){
    for(int i = 0; i < stack->n_entries; i++){
        struct fus_state_stack_entry_t entry = stack->entries[i];
        fputc(FUS_TYPE_SIGNATURE[entry.value.type], file);
    }
}

void fus_state_stack_print(FILE *file, struct fus_state_stack_t *stack){
    fprintf(file, "state_stack");
    if(stack == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " %i / %i entries", stack->n_entries, stack->entries_size);
}

