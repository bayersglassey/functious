
#include "util/string_utils.h"
#include "includes.h"
#include "actions.h"

#if INTERFACE

#   define ACTION_BLOCK_ACTIONS_LEN 64
#   define GET_ACTION_DATA(action, T) *(T *)((action) + 1)

    struct action_block_t {
        char actions[ACTION_BLOCK_ACTIONS_LEN];
        struct action_block_t *next;
    };

    struct action_slice_t {
        const char *actions;
        int actions_len;

        struct action_slice_t *prev;
        struct action_slice_t *next;
    };

#endif

struct action_block_t *make_action_block(){
    struct action_block_t *action_block = malloc(sizeof(*action_block));
    if(action_block == NULL)return NULL;
    memset(action_block->actions, ACTION_NONE, ACTION_BLOCK_ACTIONS_LEN);
    action_block->next = NULL;
    return action_block;
}
struct action_slice_t *make_action_slice(const char *actions, int actions_len, struct action_slice_t *prev){
    struct action_slice_t *action_slice = malloc(sizeof(*action_slice));
    if(action_slice == NULL)return NULL;
    action_slice->actions = actions;
    action_slice->actions_len = actions_len;
    action_slice->prev = prev;
    action_slice->next = NULL;
    return action_slice;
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
        if(action == SYMACTION_RANGE_START){
            // Skip the nameactions
            action += SYMACTION_RANGE_END - SYMACTION_RANGE_START;
        }
        const char *keyword = action_keywords[(int)action];
        if(strncmp(code, keyword, code_len) == 0){
            // So far we only know that code is a prefix of keyword.
            // We don't know whether they're actually equal until we compare lengths.
            if(keyword[code_len] == '\0')return action;
        }
    }
    return ACTION_NONE;
}

char get_nameaction_from_code(const char *code, int code_len, char *ret_action, int *ret_prefix_len){
    // on success, returns 0 and sets *ret_action and *ret_prefix_len.
    // on failure, returns -1
    static const char *action_keywords[] = ACTION_KEYWORDS;
    char action;
    for(action = SYMACTION_RANGE_START; action < SYMACTION_RANGE_END; action++){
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

bool is_nameaction(char action){
    return (action >= SYMACTION_RANGE_START && action < SYMACTION_RANGE_END);
}

bool is_varaction(char action){
    return action == ACTION_SETVAR || action == ACTION_GETVAR || action == ACTION_GETUPVAL;
}

bool is_arraction(char action){
    return action == ACTION_EMKARR || action == ACTION_FEARR || action == ACTION_BEARR;
}

bool action_is_visible(char action){
    return action != ACTION_SRCINFO;
}

size_t get_action_size(char action){
    if(action == ACTION_LITERAL){
        return 1 + sizeof(char *);
    }else if(action == ACTION_COMMENT){
        return 1 + sizeof(const char *);
    }else if(action == ACTION_IMPORT){
        return 1 + sizeof(struct import_stack_node_t *);
    }else if(action == ACTION_MKLAMBDA){
        return 1 + sizeof(struct lambda_template_t *);
    }else if(action == ACTION_THENELSE){
        return 1 + sizeof(struct action_slice_t *) * 2;
    }else if(action == ACTION_SRCINFO){
        return 1 + sizeof(int) * 1; // code_row_i
    }else if(is_arraction(action)){
        return 1 + sizeof(struct arr_action_data_t);
    }else if(is_varaction(action)){
        return 1 + sizeof(int);
    }else if(is_nameaction(action)){
        return 1 + sizeof(struct name_entry_t *);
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
        print_value(GET_ACTION_DATA(action, char *));
    }else if(*action == ACTION_COMMENT){
        printf(" \"%s\"", GET_ACTION_DATA(action, const char *));
    }else if(*action == ACTION_IMPORT){
        struct import_stack_node_t *node = GET_ACTION_DATA(action, struct import_stack_node_t *);
        printf(" \"%s\"", node->filename);
    }else if(*action == ACTION_MKLAMBDA){
        printf(" ");
        print_lambda_template(GET_ACTION_DATA(action, struct lambda_template_t *));
    }else if(*action == ACTION_THENELSE){
        struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
        printf(" then=(");
        print_action_slice(thenelse_action_slices[0]);
        printf(") else=(");
        print_action_slice(thenelse_action_slices[1]);
        printf(")");
    }else if(is_arraction(*action)){
        struct arr_action_data_t *data = &GET_ACTION_DATA(action, struct arr_action_data_t);
        printf(" (min=%i, size=%i, max=%i)", data->min_size, data->size, data->max_size);
        printf(" ");
        print_action_slice(data->action_slices);
    }else if(is_varaction(*action)){
        printf(" #%i", GET_ACTION_DATA(action, int));
    }else if(is_nameaction(*action)){
        printf(" ");
        print_name_entry(stdout, GET_ACTION_DATA(action, struct name_entry_t *));
    }
}
void repr_action(int depth, const struct name_entry_t **var_names, const struct name_entry_t **upval_names, const char *action){
    const char *keyword = get_action_keyword(*action);
    if(*action == ACTION_LITERAL){
        repr_value(depth, GET_ACTION_DATA(action, char *));
    }else if(*action == ACTION_COMMENT){
        // print_tabs(depth); printf("#%s\n", GET_ACTION_DATA(action, const char *));
    }else if(*action == ACTION_IMPORT){
        struct import_stack_node_t *node = GET_ACTION_DATA(action, struct import_stack_node_t *);
        print_tabs(depth); printf("%%import %s", node->filename);
    }else if(*action == ACTION_MKLAMBDA){
        int new_depth = get_new_depth(depth);
        print_tabs(depth); printf("[");
        print_break(depth);

        struct lambda_template_t *template = GET_ACTION_DATA(action, struct lambda_template_t *);
        repr_action_slice(new_depth, template->var_names, template->upval_names, template->action_slices);

        print_break(depth);
        print_tabs(depth); printf("]");
    }else if(*action == ACTION_THENELSE){
        int new_depth = get_new_depth(depth);
        struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
        print_tabs(depth); printf("?");
        print_separator(depth);
        repr_action_slice(new_depth, var_names, upval_names, thenelse_action_slices[0]);
        print_separator(depth);
        print_tabs(depth); printf(":");
        print_separator(depth);
        repr_action_slice(new_depth, var_names, upval_names, thenelse_action_slices[1]);
        print_separator(depth);
        print_tabs(depth); printf(";");
    }else if(is_arraction(*action)){
        int new_depth = get_new_depth(depth);
        struct arr_action_data_t *data = &GET_ACTION_DATA(action, struct arr_action_data_t);

        print_tabs(depth); printf(*action == ACTION_EMKARR? "'(": *action == ACTION_FEARR? "<<(": *action == ACTION_BEARR? ">>(": "???");
        print_separator(depth);

        repr_action_slice(new_depth, var_names, upval_names, data->action_slices);

        print_separator(depth);
        print_tabs(depth); printf(")");
    }else if(*action == ACTION_GETVAR){
        int offset = GET_ACTION_DATA(action, int);
        print_tabs(depth); printf("%s", var_names[offset]->name);
    }else if(*action == ACTION_GETUPVAL){
        int offset = GET_ACTION_DATA(action, int);
        print_tabs(depth); printf("%s", upval_names[offset]->name);
    }else if(*action == ACTION_SETVAR){
        int offset = GET_ACTION_DATA(action, int);
        print_tabs(depth); printf("=%s", var_names[offset]->name);
    }else if(is_nameaction(*action)){
        struct name_entry_t *name = GET_ACTION_DATA(action, struct name_entry_t *);
        print_tabs(depth); printf("%s%s", keyword, name->name);
    }else{
        print_tabs(depth);
        if(isalpha(keyword[0])){
            printf("%%%s", keyword);
        }else{
            printf("%s", keyword);
        }
    }
}

void print_action_slice(const struct action_slice_t *action_slice){
    printf("Action Slice");
    if(action_slice == NULL){printf(" NULL"); return;}
    printf(" <");
    print_action(action_slice->actions);
    printf("> (%i)", action_slice->actions_len);
}
void repr_action_slice(int depth, const struct name_entry_t **var_names, const struct name_entry_t **upval_names, const struct action_slice_t *action_slice){
    bool first = true;
    while(action_slice != NULL){
        const char *actions = action_slice->actions;
        for(int i=0; i < action_slice->actions_len;){
            const char *action = actions + i;
            size_t action_size = get_action_size(*action);
            if(action_is_visible(*action)){
                if(first)first=false;
                else print_separator(depth);
            }
            repr_action(depth, var_names, upval_names, action);
            i += action_size;
        }
        action_slice = action_slice->next;
    }
}

void prettyprint_action_slices_core(const struct action_slice_t *action_slice, int depth, int *n_actions, int *actions_size){
    while(action_slice != NULL){
        int action_i = 0;
        int actions_len = action_slice->actions_len;
        while(action_i < actions_len){
            const char *action = action_slice->actions + action_i;
            size_t action_size = get_action_size(*action);

            if(*action == ACTION_MKLAMBDA){
                struct lambda_template_t *template = GET_ACTION_DATA(action, struct lambda_template_t * );
                int new_depth = depth + 1;
                printf("          : ");
                for(int i=0; i<new_depth; i++)printf("  ");
                printf("MKLAMBDA\n");
                prettyprint_action_slices_core(template->action_slices, new_depth, n_actions, actions_size);
            }else if(*action == ACTION_THENELSE){
                struct action_slice_t **thenelse_action_slices = &GET_ACTION_DATA(action, struct action_slice_t *);
                int new_depth = depth + 1;

                printf("          : ");
                for(int i=0; i<new_depth; i++)printf("  ");
                printf("THEN\n");
                prettyprint_action_slices_core(thenelse_action_slices[0], new_depth, n_actions, actions_size);

                printf("          : ");
                for(int i=0; i<new_depth; i++)printf("  ");
                printf("ELSE\n");
                prettyprint_action_slices_core(thenelse_action_slices[1], new_depth, n_actions, actions_size);
            }else if(is_arraction(*action)){
                struct arr_action_data_t *data = &GET_ACTION_DATA(action, struct arr_action_data_t);
                struct action_slice_t *action_slices = data->action_slices;
                int new_depth = depth + 1;

                printf("          : ");
                for(int i=0; i<new_depth; i++)printf("  ");
                printf(*action == ACTION_EMKARR? "EMKARR\n": *action == ACTION_FEARR? "FEARR\n": *action == ACTION_BEARR? "BEARR\n": "???\n");
                prettyprint_action_slices_core(action_slices, new_depth, n_actions, actions_size);
            }

            if(*action != ACTION_NONE && *action != ACTION_COMMENT){
                printf("    %3i %2i: ", *n_actions, action_i);
                (*n_actions)++;
                (*actions_size) += action_size;
            }else{
                printf("        %2i: ", action_i);
            }
            for(int i=0; i<depth; i++)printf("  ");
            print_action(action);
            printf("\n");

            action_i += action_size;
        }
        action_slice = action_slice->next;
    }
}
void prettyprint_action_slices(const struct action_slice_t *action_slice){
    printf("Action Slices:\n");
    int n_actions = 0;
    int actions_size = 0;

    prettyprint_action_slices_core(action_slice, 0, &n_actions, &actions_size);

    printf("Total actions: %i\n", n_actions);
    printf("Total size of actions: %i\n", actions_size);
}

void prettyprint_action_blocks(const struct action_block_t *action_block){
    printf("Action Blocks:\n");
    int n_actions = 0;
    int actions_size = 0;
    int n_action_blocks = 0;
    while(action_block != NULL){
        int action_i = 0;
        printf("     --- :  Action Block #%i:\n", n_action_blocks);
        while(action_i < ACTION_BLOCK_ACTIONS_LEN){
            const char *action = action_block->actions + action_i;
            size_t action_size = get_action_size(*action);
            if(*action != ACTION_NONE && *action != ACTION_COMMENT){
                printf("    %3i %2i: ", n_actions, action_i);
                n_actions++;
                actions_size += action_size;
            }else{
                printf("        %2i: ", action_i);
            }
            print_action(action);
            printf("\n");

            action_i += action_size;
        }
        action_block = action_block->next;
        n_action_blocks++;
    }
    printf("Total action blocks: %i\n", n_action_blocks);
    printf("Total actions: %i\n", n_actions);
    printf("Total size of actions: %i\n", actions_size);
}
