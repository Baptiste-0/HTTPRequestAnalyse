#include "config.h"

// gere la mark en meme temps
char *new_string(char *src, int mark[], int m_i)
{
    size_t size = strlen(src);
    char *new = malloc(sizeof(char) * (size + 1));
    if (!new)
    {
        mark[m_i] = -1;
        return NULL;
    }
    mark[m_i] = 1;
    new = strcpy(new, src);
    return new;
}

int parse_switch(char ch, char *arg, struct config *config, int mark[])
{
    switch (ch)
    {
        // mandatory
    case 'p':
        config->pid_file = new_string(arg, mark, 0);
        break;
    case 's':
        config->servers->server_name = string_create(arg, strlen(arg));
        if (!config->servers->server_name)
            mark[1] = -1;
        else
            mark[1] = 1;
        break;
    case 'o':
        config->servers->port = new_string(arg, mark, 2);
        break;
    case 'i':
        config->servers->ip = new_string(arg, mark, 3);
        break;
    case 'r':
        config->servers->root_dir = new_string(arg, mark, 4);
        break;
        // optional
    case 'l':
        config->log_file = new_string(arg, mark, 5);
        break;
    case 'g':
        if (!strcmp(arg, "true"))
            config->log = true;
        else
            config->log = false;
        mark[6] = 1;
        break;
    case 'd':
        config->servers->default_file = new_string(arg, mark, 7);
        break;
    default:
        return 0;
    }
    return 1;
}

int parse(int argc, char *argv[], struct config *config,
          struct option options[])
{
    int mark[9] = { 0 };
    char ch;
    while ((ch = getopt_long(argc, argv, "psoirlgda", options, NULL)) != -1)
    {
        switch (ch)
        {
        case 'a':
            mark[8] = 1;
            if (!strcmp(optarg, "start"))
                config->daemon = START;
            else if (!strcmp(optarg, "stop"))
                config->daemon = STOP;
            else if (!strcmp(optarg, "restart"))
                config->daemon = RESTART;
            else
                config->daemon = NONE;
            break;
        default:
            if (!parse_switch(ch, optarg, config, mark))
                return 0;
        }
    }
    // les 5 premiers clés sont les mandatorys
    for (int i = 0; i <= 4; i++)
    {
        if (mark[i] != 1)
            return 0;
    }
    if (!mark[6])
        config->log = true;
    if (!mark[7])
    {
        config->servers->default_file = new_string("index.html", mark, 7);
        // erreur est gérer après si y'en a une dans la fonction
    }
    if (!mark[5])
    {
        if (mark[8])
            config->log_file = new_string("HTTPd.log", mark, 5);
        else
            config->log_file = NULL;
    }
    if (mark[5] == -1 || mark[7] == -1)
        return 0;
    return 1;
}
// Tout initialiser a NULL permet de destroy sans pb si le parser c arreter au
// milieu, comme NULL les if fonctionnent
void init_serv(struct server_config *serv_config)
{
    serv_config->server_name = NULL;
    serv_config->port = NULL;
    serv_config->ip = NULL;
    serv_config->root_dir = NULL;
    serv_config->default_file = NULL;
}

void init_config(struct config *config, struct server_config *serv_config)
{
    config->pid_file = NULL;
    config->log_file = NULL;
    config->servers = NULL;
    config->servers = serv_config;
    config->daemon = NO_OPTION;
}

struct config *parse_configuration(int argc, char *argv[])
{
    struct server_config *serv_config = malloc(sizeof(struct server_config));
    if (!serv_config)
        return NULL;
    init_serv(serv_config);
    struct config *config = malloc(sizeof(struct config));
    if (!config)
    {
        free(serv_config);
        return NULL;
    }
    init_config(config, serv_config);
    struct option options[] = { { "pid_file", required_argument, NULL, 'p' },
                                { "server_name", required_argument, NULL, 's' },
                                { "port", required_argument, NULL, 'o' },
                                { "ip", required_argument, NULL, 'i' },
                                { "root_dir", required_argument, NULL, 'r' },
                                { "log_file", required_argument, NULL, 'l' },
                                { "log", required_argument, NULL, 'g' },
                                { "default_file", required_argument, NULL,
                                  'd' },
                                { "daemon", required_argument, NULL, 'a' },
                                { NULL, 0, NULL, 0 } };
    int parsing = parse(argc, argv, config, options);
    if (!parsing)
    {
        config_destroy(config);
        return NULL;
    }
    return config;
}

void config_destroy(struct config *config)
{
    if (!config)
        return;
    // serveur
    if (config->servers)
    {
        string_destroy(config->servers->server_name);
        if (config->servers->port)
            free(config->servers->port);
        if (config->servers->ip)
            free(config->servers->ip);
        if (config->servers->root_dir)
            free(config->servers->root_dir);
        if (config->servers->default_file)
            free(config->servers->default_file);
        free(config->servers);
    }

    // config
    if (config->pid_file)
        free(config->pid_file);
    if (config->log_file)
        free(config->log_file);
    free(config);
}
