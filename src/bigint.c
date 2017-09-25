
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "bigint.h"


#define FUS_BIGINT_DIGIT_MAX ( 1)
#define FUS_BIGINT_DIGIT_MIN (-FUS_BIGINT_DIGIT_MAX)
#define FUS_BIGINT_DIGIT_RANGE (FUS_BIGINT_DIGIT_MAX - FUS_BIGINT_DIGIT_MIN + 1)

#define FUS_BIGINT_VERBOSE_TEST 1
#define FUS_BIGINT_VERBOSE_MUL 0



/*********************
 * MEMORY MANAGEMENT *
 *********************/

void fus_bigint_init(struct fus_bigint_t *bi){
    bi->refcount = 0;
    bi->i_len = 0;
    bi->i = NULL;
}

void fus_bigint_cleanup(struct fus_bigint_t *bi){
    if(bi == NULL)return;
    free(bi->i);
    fus_bigint_init(bi);
}

void fus_bigint_move(struct fus_bigint_t *bi0, struct fus_bigint_t *bi1){
    // bi0 -> bi1
    fus_bigint_cleanup(bi1);
    bi1->i_len = bi0->i_len;
    bi1->i = bi0->i;
    fus_bigint_init(bi0);
}


DEFINE_FUS_ATTACH(bigint)
DEFINE_FUS_DETACH(bigint)


int fus_bigint_resize(struct fus_bigint_t *bi, int new_i_len){
    int diff = new_i_len - bi->i_len;

    int *new_i = realloc(bi->i, sizeof(*new_i) * new_i_len);
    if(new_i == NULL)return 1;

    if(diff > 0){
        for(int j = bi->i_len; j < new_i_len; j++){
            new_i[j] = 0;
        }
    }

    bi->i = new_i;
    bi->i_len = new_i_len;

    return 0;
}



/***********
 * DISPLAY *
 ***********/

#define FUS_FPRINTF_LEFT_TO_RIGHT 0

void fus_bigint_core_fprintf(FILE *file, int i_len, int *i){
    fprintf(file, "[");
#if FUS_FPRINTF_LEFT_TO_RIGHT
    if(i_len >= 1){
        fprintf(file, "%i", i[0]);
    }
    for(int j = 1; j < i_len - 1; j++){
        fprintf(file, " %i", i[j]);
    }
#else
    if(i_len >= 1){
        fprintf(file, "%i", i[i_len - 1]);
    }
    for(int j = i_len - 2; j >= 0; j--){
        fprintf(file, " %i", i[j]);
    }
#endif
    fprintf(file, "]");
}

void fus_bigint_fprintf(FILE *file, struct fus_bigint_t *bi){
    fus_bigint_core_fprintf(file, bi->i_len, bi->i);
}


/*****************************
 * SETTING TO SPECIFIC VALUE *
 *****************************/

void fus_bigint_set_zero(struct fus_bigint_t *bi){
    for(int j = 0; j < bi->i_len; j++){
        bi->i[j] = 0;
    }
}

int fus_bigint_set_int(struct fus_bigint_t *bi, int i){
    bool is_neg = i < 0;
    int digit_index = 0;

    if(is_neg){i = -i;}
    while(i > 0){
        if(digit_index >= bi->i_len){
            if(fus_bigint_resize(bi, digit_index + 1))return 1;
        }

        int digit = (i - FUS_BIGINT_DIGIT_MIN) % FUS_BIGINT_DIGIT_RANGE + FUS_BIGINT_DIGIT_MIN;
        bi->i[digit_index] = is_neg? -digit: digit;

        i = (i - digit) / FUS_BIGINT_DIGIT_RANGE;
        digit_index++;
    }
    while(digit_index < bi->i_len){
        bi->i[digit_index] = 0;
        digit_index++;
    }
    return 0;
}



/*****************
 * SIGN FLIPPING *
 *****************/

void fus_bigint_pos(struct fus_bigint_t *bi){
    /* noop */
}

void fus_bigint_neg(struct fus_bigint_t *bi){
    for(int j = 0; j < bi->i_len; j++){
        bi->i[j] = -bi->i[j];
    }
}


/**************************
 * ADDITION & SUBTRACTION *
 **************************/

int fus_bigint_add_digit(struct fus_bigint_t *bi0, int digit_index, int i1){
    int acc = i1;
    for(; acc != 0; digit_index++){
        if(digit_index >= bi0->i_len){
            if(fus_bigint_resize(bi0, digit_index + 1))return 1;
        }

        int digit = bi0->i[digit_index] + acc;

        acc = 0;
        if(digit > FUS_BIGINT_DIGIT_MAX){
            digit -= FUS_BIGINT_DIGIT_RANGE;
            acc = 1;
        }else if(digit < FUS_BIGINT_DIGIT_MIN){
            digit += FUS_BIGINT_DIGIT_RANGE;
            acc = -1;
        }

        bi0->i[digit_index] = digit;
    }
    return 0;
}

int fus_bigint_add(struct fus_bigint_t *bi0, struct fus_bigint_t *bi1){
    int digit_index = 0;
    int acc = 0;
    for(; acc != 0 || digit_index < bi1->i_len; digit_index++){
        if(digit_index >= bi0->i_len){
            if(fus_bigint_resize(bi0, digit_index + 1))return 1;
        }

        int digit = bi0->i[digit_index] + acc;
        if(digit_index < bi1->i_len){
            digit += bi1->i[digit_index];
        }

        acc = 0;
        if(digit > FUS_BIGINT_DIGIT_MAX){
            digit -= FUS_BIGINT_DIGIT_RANGE;
            acc = 1;
        }else if(digit < FUS_BIGINT_DIGIT_MIN){
            digit += FUS_BIGINT_DIGIT_RANGE;
            acc = -1;
        }

        bi0->i[digit_index] = digit;
    }
    return 0;
}

int fus_bigint_sub(struct fus_bigint_t *bi0, struct fus_bigint_t *bi1){
    fus_bigint_neg(bi0);
    if(fus_bigint_add(bi0, bi1))return 1;
    fus_bigint_neg(bi0);
    return 0;
}


/******************
 * MULTIPLICATION *
 ******************/

int fus_bigint_mul(struct fus_bigint_t *bi0, struct fus_bigint_t *bi1){
    struct fus_bigint_t bi2;
    fus_bigint_init(&bi2);

#if FUS_BIGINT_VERBOSE_MUL >= 1
    printf("MUL:\n");
    printf("  "); fus_bigint_fprintf(stdout, bi0); printf("\n");
    printf("  "); fus_bigint_fprintf(stdout, bi1); printf("\n");
#endif

    for(int j = 0; j < bi0->i_len; j++){
        for(int k = 0; k < bi1->i_len; k++){
            int digit_index = j + k;
            int digit = bi0->i[j] * bi1->i[k];
#if FUS_BIGINT_VERBOSE_MUL >= 1
            printf("    (%i, %i) %i: %i\n", j, k, digit_index, digit);
#endif
            fus_bigint_add_digit(&bi2, digit_index, digit);
#if FUS_BIGINT_VERBOSE_MUL >= 1
            printf("      "); fus_bigint_fprintf(stdout, &bi2); printf("\n");
#endif
        }
    }

#if FUS_BIGINT_VERBOSE_MUL >= 1
    printf(" ="); fus_bigint_fprintf(stdout, &bi2); printf("\n");
#endif

    fus_bigint_move(&bi2, bi0);
    return 0;
}



/******************
 * TEST UTILITIES *
 ******************/

bool fus_bigint_test_arraycmp(const char *func, int line, struct fus_bigint_t *bi, int expected_i_len, int *expected_i){
    if(expected_i_len != bi->i_len){
        goto fail;
    }

    for(int j = 0; j < bi->i_len; j++){
        if(bi->i[j] != expected_i[j]){
            goto fail;
        }
    }

#if FUS_BIGINT_VERBOSE_TEST >= 1
    printf("%s: %i: OK\n", func, line);
#endif
    return true;

fail:
    printf("%s: %i: FAIL\n", func, line);
    printf("  GOT:      "); fus_bigint_fprintf(stdout, bi); printf("\n");
    printf("  EXPECTED: "); fus_bigint_core_fprintf(stdout, expected_i_len, expected_i); printf("\n");
    return false;
}

void fus_bigint_test_title(const char *title){
#if FUS_BIGINT_VERBOSE_TEST >= 1
    printf("\n");
    printf("# %s:\n", title);
#endif
}



/**************
 * TEST SUITE *
 **************/

int fus_bigint_test_suite(int argv, char *argc[]){
    struct fus_bigint_t bi0, bi1;

    fus_bigint_init(&bi0);
    fus_bigint_init(&bi1);

    fus_bigint_test_title("set_int");

    fus_bigint_set_int(&bi0, 0);
    {int i_len = 0, i[] = {}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_set_int(&bi0, 2);
    {int i_len = 2, i[] = {-1, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_set_int(&bi0, -9);
    {int i_len = 3, i[] = {0, 0, -1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_test_title("pos & neg");

    fus_bigint_pos(&bi0);
    {int i_len = 3, i[] = {0, 0, -1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_neg(&bi0);
    {int i_len = 3, i[] = {0, 0, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_test_title("add");

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 0);
    fus_bigint_set_int(&bi1, 1);
    fus_bigint_add(&bi0, &bi1);
    {int i_len = 1, i[] = {1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 1);
    fus_bigint_set_int(&bi1, 1);
    fus_bigint_add(&bi0, &bi1);
    {int i_len = 2, i[] = {-1, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 13);
    fus_bigint_set_int(&bi1, 1);
    fus_bigint_add(&bi0, &bi1);
    {int i_len = 4, i[] = {-1, -1, -1, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, -13);
    fus_bigint_set_int(&bi1, -1);
    fus_bigint_add(&bi0, &bi1);
    {int i_len = 4, i[] = {1, 1, 1, -1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 4);
    fus_bigint_set_int(&bi1, -5);
    fus_bigint_add(&bi0, &bi1);
    {int i_len = 3, i[] = {-1, 0, 0}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_test_title("sub");

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 4);
    fus_bigint_set_int(&bi1, 5);
    fus_bigint_sub(&bi0, &bi1);
    {int i_len = 3, i[] = {-1, 0, 0}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_test_title("mul");

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 1);
    fus_bigint_set_int(&bi1, 1);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 1, i[] = {1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 1);
    fus_bigint_set_int(&bi1, -1);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 1, i[] = {-1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, -1);
    fus_bigint_set_int(&bi1, 1);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 1, i[] = {-1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 1);
    fus_bigint_set_int(&bi1, 3);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 2, i[] = {0, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 3);
    fus_bigint_set_int(&bi1, 3);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 3, i[] = {0, 0, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 4);
    fus_bigint_set_int(&bi1, 5);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 4, i[] = {-1, 1, -1, 1}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0); fus_bigint_cleanup(&bi1);
    fus_bigint_set_int(&bi0, 5);
    fus_bigint_set_int(&bi1, -5);
    fus_bigint_mul(&bi0, &bi1);
    {int i_len = 5, i[] = {-1, 1, 0, -1, 0}; fus_bigint_test_arraycmp(__func__, __LINE__, &bi0, i_len, i);}

    fus_bigint_cleanup(&bi0);
    fus_bigint_cleanup(&bi1);

    return 0;
}
