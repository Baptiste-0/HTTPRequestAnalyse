#define _POSIX_C_SOURCE 200112L

#include "config/config.h"
#include "daemon/daemon.h"
#include "logger/logger.h"
#include "server/server.h"
#include "utils/string/string.h"

int main(int argc, char *argv[])
{
    struct config *config = parse_configuration(argc, argv);
    if (!config)
    {
        log_msg(stderr, "Create config - failed");
        return 2;
    }
    if (config->log)
        log_true();
    log_open(config->log_file);
    int daem = 0;
    switch (config->daemon)
    {
    case NO_OPTION:
        break;
    case START:
        daem = daemon_start(config);
        config_destroy(config);
        if (daem == 1)
            return 1;
        return 0;
    case RESTART:
        daemon_stop(config);
        daem = daemon_start(config);
        config_destroy(config);
        if (daem == 1)
            return 1;
        return 0;
    case STOP:
        daemon_stop(config);
        config_destroy(config);
        return 0;
    case NONE:
        config_destroy(config);
        return 2;
    default:
        break;
    }

    int socket_fd = create_and_bind(config->servers->ip, config->servers->port);
    if (socket_fd == -1)
        errx(1, "something happened");

    start_server(socket_fd, config);
    close(socket_fd);

    config_destroy(config);
    return 0;
}
