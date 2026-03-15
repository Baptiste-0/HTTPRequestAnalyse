#include "logger.h"

// comme ça je peux choper le fd du log file de nimporte ou
static int *get_log_fd(void)
{
    static int fd = -1;
    return &fd;
}

static bool *get_log(void)
{
    static bool b = false;
    return &b;
}

void log_true(void)
{
    bool *b = get_log();
    *b = true;
}

void log_open(const char *path)
{
    int *fd = get_log_fd();
    bool *b = get_log();
    if (*fd == -1 && *b)
    {
        *fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    }
}

void log_msg(FILE *out, const char *msg, ...)
{
    int *fd = get_log_fd();
    va_list args;
    va_start(args, msg);
    bool *b = get_log();
    out = stdout;
    if (*b)
    {
        if (*fd != -1 && *b)
        {
            char buf[1024];
            vsnprintf(buf, sizeof(buf), msg, args);
            write(*fd, buf, strlen(buf));
            write(*fd, "\n", 1);
        }
        else
        {
            vfprintf(out, msg, args);
            fprintf(out, "\r\n");
        }
    }
    va_end(args);
}

void log_close(void)
{
    int *fd = get_log_fd();
    if (*fd != -1)
    {
        close(*fd);
        *fd = -1;
    }
}
