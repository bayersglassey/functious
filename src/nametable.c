
#include <stdio.h>
#include <stdlib.h>

#include "nametable.h"
#include "util/util.h"
#include "util/string_utils.h"




struct fus_nametable_node_t *fus_nametable_node_create(char c){
    struct fus_nametable_node_t *node = malloc(sizeof(*node));
    if(node == NULL)return NULL;
    node->c = c;
    node->name.sym_i = -1;
    node->name.name = NULL;
    node->hit = NULL;
    node->miss = NULL;
    return node;
}

struct fus_nametable_t *fus_nametable_create(){
    struct fus_nametable_t *nametable = malloc(sizeof(*nametable));
    if(nametable == NULL)return NULL;
    nametable->nodes = NULL;
    nametable->n_syms = 0;
    nametable->sym_names = NULL;
    nametable->sym_names_size = 0;
    return nametable;
}

void fus_nametable_node_destroy(struct fus_nametable_node_t *node){
    /* TODO: Do something. */
}

void fus_nametable_destroy(struct fus_nametable_t *nametable){
    /* TODO: Do something. */
}

void fus_nametable_node_prettyprint(const struct fus_nametable_node_t *node, int depth){
    while(node != NULL){
        int i;
        if(node == NULL)return;

        for(i = 0; i < depth; i++)printf("  ");

        printf("-");
        if(node->c != '\0')printf(" <%c>", node->c);
        if(node->name.sym_i >= 0)printf(" (%i)", node->name.sym_i);
        printf("\n");

        fus_nametable_node_prettyprint(node->hit, depth + 1);
        node = node->miss;
    }
}

void fus_nametable_prettyprint(const struct fus_nametable_t *table){
    printf("Nametable:\n");
    fus_nametable_node_prettyprint(table->nodes, 0);
}

void fus_name_print(FILE *file, const struct fus_name_t *name){
    fprintf(file, "Name");
    if(name == NULL){fprintf(file, " NULL"); return;}
    fprintf(file, " sym_i=%i name=\"%s\"", name->sym_i, string_or_null(name->name));
}


int fus_nametable_add(struct fus_nametable_t *table, const char *name, int name_len, struct fus_nametable_node_t *node){

    // When you already know name is *not* in the table, this is
    // how you add it.
    // Updates table->sym_names, table->sym_names_size, table->n_syms
    // Sets node->name
    // Returns 0 on success, 1 on memory error

    int sym_i = table->n_syms;
    int i;

    if(sym_i >= table->sym_names_size){

        // Increase table's list of symbol names

        size_t new_sym_names_size = INT_MAX(table->sym_names_size * 2, MIN_SYM_NAMES_SIZE);

        const char **new_sym_names = realloc(table->sym_names, sizeof(*new_sym_names) * new_sym_names_size);
        if(new_sym_names == NULL)return 1;

        for(i = table->sym_names_size; i < new_sym_names_size; i++)new_sym_names[i] = NULL;
        table->sym_names_size = new_sym_names_size;
        table->sym_names = new_sym_names;
    }

    node->name.name = strndup(name, name_len);
    if(node->name.name == NULL)return 1;
    table->sym_names[sym_i] = node->name.name;
    table->n_syms++;

    node->name.sym_i = sym_i;
    return 0;
}


struct fus_nametable_node_t *fus_nametable_get_node(struct fus_nametable_t *table, const char *name, int name_len){

    /* NOTE: nametable names are null-terminated (which allows us to use the empty string as a name) */
    /* returns NULL on memory error */

    struct fus_nametable_node_t **node_ptr = &table->nodes;
    int name_i = 0;
    while(1){
        char c = (name_i >= name_len)? '\0' : name[name_i];
        struct fus_nametable_node_t *node = *node_ptr;
        if(node == NULL){
            node = fus_nametable_node_create(c);
            if(node == NULL)return NULL;
            *node_ptr = node;
            if(name_i >= name_len){
                if(fus_nametable_add(table, name, name_len, node))return NULL;
                return node;
            }
            node_ptr = &node->hit;
            name_i++;
        }else if(node->c == c){
            if(name_i >= name_len)return node;
            node_ptr = &node->hit;
            name_i++;
        }else{
            node_ptr = &node->miss;
        }
    }
}


int fus_nametable_get_y(struct fus_nametable_t *table, const char *name, int name_len){
    struct fus_nametable_node_t *node = fus_nametable_get_node(table, name, name_len);
    if(node == NULL)return -1;
    return node->name.sym_i;
}

const char *fus_nametable_get_name(struct fus_nametable_t *table, int y){
    if(y < 0 || y >= table->sym_names_size)return NULL;
    return table->sym_names[y];
}

