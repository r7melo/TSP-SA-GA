#include "logger.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static int g_log_enabled = 0;

void EnableLogFromArgs(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) 
        if (strcmp(argv[i], "-log") == 0) 
            g_log_enabled = 1;
}

void PrintLog(const char *format, ...) {
    if (!g_log_enabled) return;

    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}
