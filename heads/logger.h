#ifndef LOGGER_H
#define LOGGER_H

typedef enum {
    METHOD_NONE = 0,
    METHOD_OX   = 1,
    METHOD_CX   = 2,
    METHOD_PMX  = 3,
    METHOD_GNX  = 4
} Method;

void PrintLog(const char *format, ...);
void PrintAlways(const char *format, ...);
void EnableLogFromArgs(int argc, char *argv[]);
Method GetMethod(void);

#endif