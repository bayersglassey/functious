#ifndef _FUNCTIOUS_UTIL_H_
#define _FUNCTIOUS_UTIL_H_

int INT_MIN(int a, int b);
int INT_MAX(int a, int b);

int INT_POW(int base, int exp);
int INT_QUO(int a, int b);
int INT_REM(int a, int b);

#define RET_IF_NZ(x) {int e=(x); if(e){fprintf(stderr, "%s: %i: RET_IF_NZ returning %i\n", __func__, __LINE__, e); return e;}}

#define ERR_INFO() fprintf(stderr, "%s: %i: ", __func__, __LINE__)

char *load_file(const char *filename);

#endif