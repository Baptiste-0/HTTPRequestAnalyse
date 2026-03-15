#include "respond.h"

char *get_date(void)
{
    char *buffer = malloc(sizeof(char) * BUFFER_SIZE);
    if (!buffer)
        return NULL;
    time_t now = time(NULL);
    struct tm *gmt = gmtime(&now);

    strftime(buffer, 1024, "Date: %a, %d %b %Y %H:%M:%S GMT", gmt);
    return buffer;
}

void http_respond(struct http *http, struct config *config, int client_fd)
{
    // char buffer[BUFFER_SIZE] = { 0 };
    int code = 200;
    char *msg;
    char *buffer = malloc(sizeof(char) * BUFFER_SIZE);
    int fd = -1;
    if (!buffer)
        return;
    if (http)
    {
        char *concat =
            malloc(sizeof(char)
                   * (http->url->size + strlen(config->servers->root_dir) + 1));
        if (!concat)
        {
            free(buffer);
            return;
        }
        concat[http->url->size + strlen(config->servers->root_dir)] = 0;
        concat = memcpy(concat, config->servers->root_dir,
                        strlen(config->servers->root_dir));
        for (size_t i = 0; i < http->url->size; i++)
            concat[strlen(config->servers->root_dir) + i] = http->url->data[i];
        fd = open(concat, O_RDONLY);
        free(concat);
    }
    if (!http)
    {
        code = 400;
        msg = "Bad Request";
    }
    else if (http->method == OTHER)
    {
        code = 405;
        msg = "Method Not Allowed";
    }
    else if (strcmp(http->version, "1.1"))
    {
        code = 505;
        msg = "HTTP Version Not Supported";
    }
    else
    {
        if (errno == ENOENT)
        {
            code = 404;
            msg = "Not Found";
        }
        else if (errno == EACCES)
        {
            code = 403;
            msg = "Forbidden";
        }
        else
        {
            code = 200;
            msg = "OK";
        }
    }
    // DATE [SERV_NAME] received REQUEST_TYPE on 'TARGET' from CLIENT_IP  --
    // server
    server_log(code, msg, config, http);
    // DATE [SERV_NAME] responding with STATUS_CODE to CLIENT_IP for
    // REQUEST_TYPE on 'TARGET'
    client_log(code, http, config);
    if (http)
        snprintf(buffer, BUFFER_SIZE, "HTTP/%s %d %s", http->version, code,
                 msg);
    else
        snprintf(buffer, BUFFER_SIZE, "HTTP/1.1 %d %s", code, msg);
    char *date = get_date();
    int size = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);
    if (size == -1)
        size = 0;

    char *head = malloc(sizeof(char) * BUFFER_SIZE);
    if (!head)
    {
        free(date);
        close(fd);
        free(buffer);
        return;
    }
    if (date)
    {
        snprintf(head, BUFFER_SIZE,
                 "%s\r\n%s\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",
                 buffer, date, size);
        log_msg(stderr, head);
        respond(client_fd, head, strlen(head));
        if (http && http->method == GET && code == 200)
            send_file(fd, client_fd);
        free(date);
    }
    close(fd);
    free(head);
    free(buffer);
}
