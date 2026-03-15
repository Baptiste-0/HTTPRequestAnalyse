#ifndef SERVER_H
#define SERVER_H

#define _POSIX_C_SOURCE 200112L

#include <arpa/inet.h>
#include <err.h>
#include <errno.h>
#include <netdb.h>
#include <signal.h>
#include <stddef.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "../config/config.h"
#include "../http/http.h"
#include "../http/respond.h"
#include "../logger/logger.h"

#define BUFFER_SIZE 1024

#define ADDR_STRLEN 16

void send_file(int fd, int server_socket);
void respond(int client_fd, const char *buffer, ssize_t bytes);
void client_log(int code, struct http *http, struct config *config);
void server_log(int code, char *msg, struct config *config, struct http *http);
void communicate(int client_fd, struct config *config);
void start_server(int server_socket, struct config *config);
int create_and_bind(const char *node, const char *service);

#endif /* ! SERVER_H */
