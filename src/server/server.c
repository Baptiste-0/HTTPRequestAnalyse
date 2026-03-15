#include "server.h"

static volatile sig_atomic_t running = 1;

void handle_sigint(int sig)
{
    (void)sig;
    running = 0; // Demande d'arrêter la boucle
}

void send_file(int fd, int client_fd)
{
    struct stat st;
    fstat(fd, &st);
    sendfile(client_fd, fd, NULL, st.st_size);
}

void respond(int client_fd, const char *buffer, ssize_t bytes)
{
    ssize_t total = 0;
    ssize_t sent = 0;
    while (total != bytes)
    {
        sent = send(client_fd, buffer, bytes, 0);
        if (sent == -1)
        {
            log_msg(stderr, "Send failed\n");
            return;
        }

        total += sent;
    }
}

static char *get_ip_client(void)
{
    static char ip[ADDR_STRLEN];
    return ip;
}

void client_log(int code, struct http *http, struct config *config)
{
    char *res = get_date();
    if (!res)
    {
        free(res);
        return;
    }
    struct string tmp = { .data = res, .size = strlen(res) };
    char *ip_client = get_ip_client();
    // DATE [SERV_NAME] responding with STATUS_CODE to CLIENT_IP for
    // REQUEST_TYPE on 'TARGET'
    string_concat_str(&tmp, " [", 2);
    string_concat_str(&tmp, config->servers->ip, strlen(config->servers->ip));
    string_concat_str(&tmp, "] responding with ", 18);
    char scode[4];
    sprintf(scode, "%d", code);
    string_concat_str(&tmp, scode, 3);
    string_concat_str(&tmp, " to ", 4);
    string_concat_str(&tmp, ip_client, strlen(ip_client));
    if (code != 400)
    {
        string_concat_str(&tmp, " for ", 5);
        if (http->method == GET)
            string_concat_str(&tmp, "GET on '", 8);
        else if (http->method == HEAD)
            string_concat_str(&tmp, "HEAD on '", 9);
        else
            string_concat_str(&tmp, "UNKNOWN on '", 12);
        string_concat_str(&tmp, http->url->data, http->url->size);
        string_concat_str(&tmp, "'", 1);
    }
    string_concat_str(&tmp, "\r\n", 3);
    log_msg(stdout, tmp.data);
    // respond(client_fd, tmp.data, tmp.size);
    free(tmp.data);
}

void server_log(int code, char *msg, struct config *config, struct http *http)
{
    // allouer a 1024
    char *res = get_date();
    if (!res)
    {
        free(res);
        return;
    }
    struct string tmp = { .data = res, .size = strlen(res) };
    char *ip_client = get_ip_client();
    // DATE [SERV_NAME] received REQUEST_TYPE on 'TARGET' from CLIENT_IP
    string_concat_str(&tmp, " [", 2);
    string_concat_str(&tmp, config->servers->ip, strlen(config->servers->ip));
    string_concat_str(&tmp, "] received ", 11);
    if (code == 200)
    {
        if (http->method == GET)
            string_concat_str(&tmp, "GET on '", 8);
        else
            string_concat_str(&tmp, "HEAD on '", 9);
        string_concat_str(&tmp, http->host->data, http->host->size);
        string_concat_str(&tmp, "' from ", 7);
    }
    else
    {
        string_concat_str(&tmp, msg, strlen(msg));
        string_concat_str(&tmp, " from ", 6);
    }
    // + 1 pour \0
    string_concat_str(&tmp, ip_client, strlen(ip_client) + 1);
    log_msg(stdout, tmp.data);
    free(tmp.data);
}

void communicate(int client_fd, struct config *config)
{
    ssize_t bytes = 0;
    char buffer[BUFFER_SIZE];
    while ((bytes = recv(client_fd, buffer, BUFFER_SIZE, 0)) > 0)
    {
        // if http alors envoyer rep, sinon rep de base
        struct http *http = create_http(buffer, bytes);
        http_respond(http, config, client_fd);
        http_destroy(http);
        if (client_fd != -1)
            close(client_fd);
    }
}

void start_server(int server_socket, struct config *config)
{
    if (listen(server_socket, SOMAXCONN) == -1)
        return;
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1)
    {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
    while (running)
    {
        struct sockaddr_storage client_addr;
        socklen_t addr_len = sizeof(client_addr);

        int cfd =
            accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);
        if (cfd != -1)
        {
            char ipstr[ADDR_STRLEN];

            if (client_addr.ss_family == AF_INET)
            {
                struct sockaddr_in *s = (struct sockaddr_in *)&client_addr;
                inet_ntop(AF_INET, &s->sin_addr, ipstr, sizeof(ipstr));
            }

            char *ip = get_ip_client();
            snprintf(ip, ADDR_STRLEN, "%s", ipstr);

            communicate(cfd, config);
            close(cfd);
        }
    }
}

int create_and_bind(const char *node, const char *service)
{
    struct addrinfo hints = { 0 };
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    struct addrinfo *res = NULL;
    if (getaddrinfo(node, service, &hints, &res) == -1)
    {
        log_msg(stderr, "create_and_bind: failed getaddrinfo\n");
        return -1;
    }

    int sockfd = -1;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next)
    {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1)
            continue;

        // permet de rebind le meme port pour le prochain si déjà bind
        int re_bind = -1;
        setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &re_bind, sizeof(re_bind));
        if (bind(sockfd, p->ai_addr, p->ai_addrlen) != -1)
            break;
        close(sockfd);
        sockfd = -1;
    }
    freeaddrinfo(res);
    return sockfd;
}
