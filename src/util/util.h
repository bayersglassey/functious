#ifndef _FUNCTIOUS_UTIL_H_
#define _FUNCTIOUS_UTIL_H_

#define INT_MIN(a, b) ((a)<=(b)?(a):(b))
#define INT_MAX(a, b) ((a)>=(b)?(a):(b))

int INT_POW(int base, int exp);
int INT_QUO(int a, int b);
int INT_REM(int a, int b);

#define RET_IF_LTZ(x) {int e=(x); if(e<0)return e;}

#endif