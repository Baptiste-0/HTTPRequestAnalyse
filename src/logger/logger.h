#ifndef LOGGER_H
#define LOGGER_H

#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void log_true(void);
void log_open(const char *path);
void log_msg(FILE *out, const char *msg, ...);
void log_close(void);

#endif /* ! LOGGER_H */
