#include "daemon.h"

int is_alive(pid_t pid)
{
    if (kill(pid, 0) == 0)
        return 1;
    if (errno == EPERM)
        return 1;
    return 0;
}

void daemon_stop(struct config *config)
{
    int fd = open(config->pid_file, O_RDWR);
    if (fd == -1)
    {
        log_msg(stderr, "Daemon stop failed - opening file\n");
        return;
    }
    char buf[32] = { 0 };
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n == -1 || n == 0)
    {
        close(fd);
        return;
    }
    pid_t cpid = atoi(buf);
    if (is_alive(cpid))
    {
        kill(cpid, SIGINT);
    }
    close(fd);
    log_close();
    remove(config->pid_file);
}

int daemon_start(struct config *config)
{
    log_true();
    /*if(!config->log_file)
    {
        config->log_file = malloc(sizeof(char) * 10);
        config->log_file = strcpy(config->log_file, "HTTPd.log");
        log_open(config->log_file);
    }*/
    log_open(config->log_file);
    int fd = open(config->pid_file, O_RDWR | O_CREAT, 0644);
    char buf[32] = { 0 };
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n != 0)
    {
        if (n == -1)
        {
            close(fd);
            log_msg(stderr, "Daemon start failed - read file\n");
            return 1;
        }
        pid_t cpid = atoi(buf);
        if (is_alive(cpid))
        {
            close(fd);
            log_msg(stderr, "Daemon start failed - Daemon already running\n");
            return 1;
        }
    }

    int socket_fd = create_and_bind(config->servers->ip, config->servers->port);
    if (socket_fd == -1)
    {
        log_msg(stderr, "Daemon start failed - socket failed\n");
        return 1;
    }

    pid_t val = fork();
    if (!val)
    {
        int pid = getpid();
        int len = snprintf(buf, sizeof(buf), "%d", pid);
        lseek(fd, 0, SEEK_SET);
        write(fd, buf, len);
        close(fd);

        start_server(socket_fd, config);
        close(socket_fd);

        log_close();
        if (config->log_file)
            remove(config->log_file);
        return 0;
    }
    else
    {
        close(fd);
    }
    return 0;
}
