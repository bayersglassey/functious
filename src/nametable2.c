

#define FUS_SYM_Y_EMPTY      0
#define FUS_SYM_Y_NAMETABLE  1
#define FUS_SYM_Y_ENTRIES    2
#define FUS_SYM_Y_ENTRY      3
#define FUS_SYM_Y_NAME       4
#define FUS_SYM_Y_NODES      5
#define FUS_SYM_Y_NODE       6
#define FUS_SYM_Y_C          7
#define FUS_SYM_Y_Y          8
#define FUS_SYM_Y_HIT        9

int fus_nametable_create(struct fus_value_t *nametable_ptr){
    struct fus_value_t nametable = fus_value_obj();
    struct fus_value_t entries = fus_value_arr();
    struct fus_value_t nodes = fus_value_arr();
    *nametable_ptr = nametable;
    nametable.tag = FUS_SYM_Y_NAMETABLE;
    RET_IF_NZ(
        fus_obj_set_sym(&nametable.u.a, NULL, FUS_SYM_Y_ENTRIES, entries) ||
        fus_obj_set_sym(&nametable.u.a, NULL, FUS_SYM_Y_NODES, nodes)
    );
    return 0;
}

int fus_nametable_entry_create(struct fus_value_t *entry_ptr, const char *name){
    struct fus_value_t entry = fus_value_obj();
    entry.tag = FUS_SYM_Y_ENTRY;
    RET_IF_NZ(
        fus_obj_set_sym(&entry.u.a, NULL, FUS_SYM_Y_NAME, fus_value_str(name))
    );
    if(entry_ptr != NULL)*entry_ptr = entry;
    return 0;
}

int fus_nametable_node_create(struct fus_value_t *node_ptr, char c){
    struct fus_value_t node = fus_value_obj();
    node.tag = FUS_SYM_Y_NODE;
    RET_IF_NZ(
        fus_obj_set_sym(&node.u.a, NULL, FUS_SYM_Y_C, fus_value_chr(c)) ||
        fus_obj_set_sym(&node.u.a, NULL, FUS_SYM_Y_Y, fus_value_sym(0)) ||
        fus_obj_set_sym(&node.u.a, NULL, FUS_SYM_Y_HIT, fus_value_void())
    );
    if(node_ptr != NULL)*node_ptr = node;
    return 0;
}

