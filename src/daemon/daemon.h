#ifndef DAEMON_H
#define DAEMON_H

#define _POSIX_C_SOURCE 200112L

#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

#include "../config/config.h"
#include "../logger/logger.h"
#include "../server/server.h"

int daemon_start(struct config *config);
void daemon_stop(struct config *config);

#endif /* ! DAEMON_H */
