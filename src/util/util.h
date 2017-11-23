#ifndef _FUNCTIOUS_UTIL_H_
#define _FUNCTIOUS_UTIL_H_

int INT_MIN(int a, int b);
int INT_MAX(int a, int b);

int INT_POW(int base, int exp);
int INT_QUO(int a, int b);
int INT_REM(int a, int b);

#define RET_IF_NZ(x) {int e=(x); if(e)return e;}
#define RET_NULL_IF_NZ(x) {if(x)return NULL;}

#endif