#include "logger.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static int g_log_enabled = 0;
static Method g_method = METHOD_NONE;

static Method ParseMethod(const char *name) {
    if (strcmp(name, "ox") == 0)  return METHOD_OX;
    if (strcmp(name, "cx") == 0)  return METHOD_CX;
    if (strcmp(name, "pmx") == 0) return METHOD_PMX;
    if (strcmp(name, "gnx") == 0) return METHOD_GNX;
    return METHOD_NONE;
}

void EnableLogFromArgs(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-log") == 0) {
            g_log_enabled = 1;
        } else if ((strcmp(argv[i], "-method") == 0 || strcmp(argv[i], "-m") == 0) && i + 1 < argc) {
            g_method = ParseMethod(argv[++i]);
        }
    }
}

Method GetMethod(void) {
    return g_method;
}

void PrintLog(const char *format, ...) {
    if (!g_log_enabled) return;

    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}

void PrintAlways(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}