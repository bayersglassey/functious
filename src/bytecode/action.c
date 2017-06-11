
#include "../util/string_utils.h"
#include "includes.h"
#include "actions.h"

#if INTERFACE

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

int get_action_stack_effect(char action){
    // Returns the "stack effect" of the action (just in terms of how much it grows/shrinks)
    int action_stack_effects[] = ACTION_STACK_EFFECTS;
    if(action < 0 || action >= ACTIONS)return 0; // error, but we have no way to report that, so... sane default!
    return action_stack_effects[(int)action];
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

char get_symaction_from_code(const char *code, int code_len, char *ret_action, int *ret_prefix_len){
    // on success, returns 0 and sets *ret_action and *ret_prefix_len.
    // on failure, returns -1
    static const char *action_keywords[] = ACTION_KEYWORDS;
    char action;
    for(action=0; action<ACTIONS; action++){
        const char *keyword = action_keywords[(int)action];
        if(keyword[0] != '\0'){
            size_t keyword_len = strlen(keyword);
            if(code_len >= keyword_len && strncmp(code, keyword, keyword_len) == 0){
                *ret_action = action;
                *ret_prefix_len = keyword_len;
                return 0;
            }
        }
    }
    return -1;
}

bool is_symaction(char action){
    return (
        (action >= SYMACTION_RANGE_START && action < SYMACTION_RANGE_END)
        || action == ACTION_GETVAR || action == ACTION_GETUPVAL
    );
}

bool is_varaction(char action){
    return action == ACTION_SETVAR || action == ACTION_GETVAR || action == ACTION_GETUPVAL;
}

bool is_actionaction(char action){
    return action == ACTION_SKIP_CODE;
}

size_t get_action_size(char action){
    if(action == ACTION_LITERAL){
        return 1 + sizeof(struct value_t *);
    }else if(action == ACTION_MKLAMBDA){
        return 1 + sizeof(struct lambda_template_t *);
    }else if(is_actionaction(action)){
        return 1 + sizeof(char *);
    }else if(is_varaction(action)){
        return 1 + sizeof(int);
    }else if(is_symaction(action)){
        return 1 + sizeof(struct sym_t *);
    }else{
        return 1;
    }
}

struct lambda_template_t *get_action_lambda_template(const char *action){
    return *(struct lambda_template_t **)(action + 1);
}

char *get_action_action(const char *action){
    return *(char **)(action + 1);
}

struct value_t *get_action_value(const char *action){
    return *(struct value_t **)(action + 1);
}

struct sym_t *get_action_sym(const char *action){
    return *(struct sym_t **)(action + 1);
}

int get_action_var_i(const char *action){
    return *(int *)(action + 1);
}

void set_action_lambda_template(char *action, struct lambda_template_t *value){
    *(struct lambda_template_t **)(action + 1) = value;
}

void set_action_action(char *action, char *value){
    *(char **)(action + 1) = value;
}

void set_action_value(char *action, struct value_t *value){
    *(struct value_t **)(action + 1) = value;
}

void set_action_sym(char *action, struct sym_t *sym){
    *(struct sym_t **)(action + 1) = sym;
}

void set_action_var_i(char *action, int var_i){
    *(int *)(action + 1) = var_i;
}

void print_action(const char *action){
    printf("Action");
    if(action == NULL){printf(" NULL"); return;}
    printf(" %s", get_action_title(*action));
    if(*action == ACTION_LITERAL){
        printf(" ");
        print_value(get_action_value(action));
    }else if(*action == ACTION_MKLAMBDA){
        printf(" ");
        print_lambda_template(get_action_lambda_template(action));
    }else if(is_actionaction(*action)){
        printf(" <");
        print_action(get_action_action(action));
        printf(">");
    }else if(is_varaction(*action)){
        printf(" #%i", get_action_var_i(action));
    }else if(is_symaction(*action)){
        printf(" ");
        print_sym(get_action_sym(action));
    }
}

void prettyprint_action_blocks(const struct action_block_t *action_block){
    printf("Action Blocks:\n");
    int n_actions = 0;
    int n_action_blocks = 0;
    while(action_block != NULL){
        int action_i = 0;
        printf("  Action Block #%i\n", n_action_blocks);
        while(action_i < ACTION_BLOCK_ACTIONS_LEN){
            const char *action = action_block->actions + action_i;
            if(*action != ACTION_NONE){
                printf("    %3i %2i: ", n_actions, action_i);
                print_action(action);
                printf("\n");
            }else{
                printf("    --- %2i: ---\n", action_i);
            }
            action_i += get_action_size(*action);
            if(*action != ACTION_NONE)n_actions++;
        }
        action_block = action_block->next;
        n_action_blocks++;
    }
    printf("Total action blocks: %i\n", n_action_blocks);
    printf("Total actions: %i\n", n_actions);
}
