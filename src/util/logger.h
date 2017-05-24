#ifndef _FUNCTIOUS_LOGGER_H
#define _FUNCTIOUS_LOGGER_H

/*

To use the logger, you need to define FILE* functious_logger somewhere and point it at a stream.
Obvious choices are stdout and stderr; if things get serious, create a log file.

*/


#ifdef DEBUG

    #include <stdio.h>

    #include "util.h"

    #define FUNCTIOUS_LOG_LEVEL 0 // redefine as needed

    #define FUNCTIOUS_LOG(level, s, ...) do{ \
        if(FUNCTIOUS_LOG_LEVEL >= level){ \
            fprintf(functious_logger, "Log from %s:%s:%d: " s "\n", __FILE__, __func__, __LINE__, ##__VA_ARGS__); \
        } \
    }while(0)

    extern FILE *functious_logger;

#else

    #define FUNCTIOUS_LOG(level, s, ...) do{}while(0);

#endif



#endif