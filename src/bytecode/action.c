
#include "../util/string_utils.h"
#include "includes.h"
#include "actions.h"

#if INTERFACE
#   include <stdlib.h> /* size_t */

#   define ACTION_BLOCK_ACTIONS_LEN 32

    struct action_block_t {
        char actions[ACTION_BLOCK_ACTIONS_LEN];
        struct action_block_t *next;
    };
#endif

struct action_block_t *make_action_block(struct action_block_t *next){
    struct action_block_t *action_block = malloc(sizeof(*action_block));
    if(action_block == NULL)return NULL;
    memset(action_block->actions, ACTION_NONE, ACTION_BLOCK_ACTIONS_LEN);
    action_block->next = next;
    return action_block;
}

const char *get_action_title(char action){
    static const char *action_titles[] = ACTION_TITLES;
    if(action < 0 || action >= ACTIONS)return "<ERROR: bad action>";
    return action_titles[(int)action];
}

const char *get_action_keyword(char action){
    static const char *action_keywords[] = ACTION_KEYWORDS;
    if(action < 0 || action >= ACTIONS)return "<ERROR: bad action>";
    return action_keywords[(int)action];
}

char get_action_from_code(const char *code, int code_len){
    static const char *action_keywords[] = ACTION_KEYWORDS;
    char action;
    for(action=0; action<ACTIONS; action++){
        const char *keyword = action_keywords[(int)action];
        if(strncmp(code, keyword, code_len) == 0){
            // So far we only know that code is a prefix of keyword.
            // We don't know whether they're actually equal until we compare lengths.
            if(keyword[code_len] == '\0')return action;
        }
    }
    return ACTION_NONE;
}

char get_action_name_from_code(const char *code, int code_len){
    static const char *action_keywords[] = ACTION_KEYWORDS;
    char action;
    for(action=0; action<ACTIONS; action++){
        const char *keyword = action_keywords[(int)action];
        if(keyword[0] != '\0'){
            size_t keyword_len = strlen(keyword);
            if(code_len >= keyword_len + 1 && strncmp(code, keyword, keyword_len) == 0){
                return action;
            }
        }
    }
    return ACTION_NONE;
}

size_t get_action_size(char action){
    if(action == ACTION_LITERAL){
        return 1 + sizeof(struct value_t **);
    }else if(
        (action >= ACTION_NAME_RANGE_START && action < ACTION_NAME_RANGE_END)
        || action == ACTION_GETVAR || action == ACTION_GETUPVAL
    ){
        return 1 + sizeof(struct sym_t *);
    }else{
        return 1;
    }
}

void print_action(const char *action){
    printf("Action");
    if(action == NULL){printf(" NULL"); return;}
    printf(" %s", get_action_title(*action));
    if(*action == ACTION_LITERAL){
        printf(" ");
        print_value(*(struct value_t **)(action+1));
    }else if(*action >= ACTION_NAME_RANGE_START && *action < ACTION_NAME_RANGE_END){
        // struct sym_t *sym = (struct sym_t *)(action + 1);
        // printf(" %s(%i)", string_or_NULL(sym->name), sym->sym_i);
    }
}
