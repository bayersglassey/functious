

struct fus_value_t fus_obj_get_i(struct fus_obj_t *o, int i){
    return fus_arr_get(&o->vals, i);
}

void fus_obj_set_i(struct fus_obj_t *o, int i, struct fus_value_t value){
    fus_arr_set(&o->vals, i, value);
}

void fus_obj_set_keyval_i(struct fus_obj_t *o, int i, int y, struct fus_value_t value){
    fus_arr_set(&o->keys, i, fus_value_sym(y));
    fus_arr_set(&o->vals, i, value);
}

int fus_obj_findkey(struct fus_obj_t *o, int y){
    for(int i = 0, n_keys = fus_arr_len(&o->keys); i < n_keys; i++){
        if(fus_arr_get(&o->keys, i).u.y == y)return i;
    }
    return -1;
}

int fus_obj_set_y(struct fus_obj_t *o, int y, struct fus_value_t value){
    int i = fus_obj_findkey(o, y);
    if(i > 0){
        fus_arr_set(&o->vals, i, value);
        return 0;
    }
    RET_IF_NZ(fus_arr_push_r(&o->keys, fus_value_sym(y)));
    RET_IF_NZ(fus_arr_push_r(&o->vals, value));
    return 0;
}

