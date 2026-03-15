#ifndef RESPOND_H
#define RESPOND_H

#include <time.h>

#include "../config/config.h"
#include "../logger/logger.h"
#include "../server/server.h"

#define ADDR_STRLEN 16

char *get_date(void);
void http_respond(struct http *http, struct config *config, int client_fd);

#endif /* ! RESPOND_H */
