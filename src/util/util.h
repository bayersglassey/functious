#ifndef _FUNCTIOUS_UTIL_H_
#define _FUNCTIOUS_UTIL_H_

#define INT_MIN(a, b) ((a)<=(b)?(a):(b))
#define INT_MAX(a, b) ((a)>=(b)?(a):(b))

#define RET_IF_LTZ(x) {int e=(x); if(e<0)return e;}

#endif