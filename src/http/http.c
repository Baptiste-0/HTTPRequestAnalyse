#include "http.h"

enum method wich_method(char *buffer, int bytes, int *i)
{
    if (*i >= bytes)
        return OTHER;
    struct string tmp = { .size = bytes, .data = buffer };
    if (!string_compare_n_str(&tmp, "GET ", 4))
    {
        (*i) += 4;
        return GET;
    }
    else if (!string_compare_n_str(&tmp, "HEAD ", 5))
    {
        (*i) += 5;
        return HEAD;
    }
    while (*i < bytes && buffer[*i] != ' ')
        (*i)++;
    (*i)++;
    return OTHER;
}

struct string *get_url(char *buffer, int bytes, int *i, struct http *http)
{
    struct string tmp = { .size = bytes, .data = buffer };
    int ct;
    if (http->req_tar == ABSOLUTE)
    {
        if (string_compare_n_str(&tmp, "http://", 7))
            (*i) += 7;
        else
            return NULL;
        ct = *i;
        while (ct + 1 < bytes && !isblank(buffer[ct]) && buffer[ct] != '/')
        {
            if (buffer[ct] == '\r' && buffer[ct + 1] == '\n')
                return NULL;
            ct++;
        }
        // nom de l'host vide ou pas de / apres host
        if (ct + 1 < bytes || (*i) == ct || buffer[ct] != '/'
            || isblank(buffer[ct]))
            return NULL;
        http->host = string_create(buffer + (*i), ct - (*i));
        if (!http->host)
            return NULL;
        (*i) = ct;
    }
    ct = *i;
    while (ct + 1 < bytes && buffer[ct] != ' ')
    {
        if (buffer[ct] == '\0'
            || (buffer[ct] == '\r' && buffer[ct + 1] == '\n'))
            return NULL;
        ct++;
    }
    if (ct + 1 >= bytes)
        return NULL;
    struct string *new = malloc(sizeof(struct string));
    if (!new)
        return NULL;
    new->data = malloc(sizeof(char) * (ct - (*i)));
    if (!new->data)
    {
        string_destroy(new);
        return NULL;
    }
    new->size = ct - (*i);
    new->data = memcpy(new->data, buffer + (*i), ct - (*i));
    (*i) = ct + 1;
    if ((http->req_tar == ABSOLUTE && new->size == 7)
        || (http->req_tar == ORIGIN && new->size == 1))
    {
        string_concat_str(new, "index.html", strlen("index.html"));
    }

    return new;
}

char *get_version(char *buffer, int bytes, int *i)
{
    struct string *tmp = malloc(sizeof(struct string));
    if (!tmp)
        return NULL;
    tmp->size = bytes - (*i);
    tmp->data = buffer + (*i);
    if (string_compare_n_str(tmp, "HTTP/", 5))
    {
        free(tmp);
        return NULL;
    }
    free(tmp);
    (*i) += 5;
    int ct = *i;
    while (ct + 1 < bytes && !isblank(buffer[ct]))
    {
        if (buffer[ct] == '\0'
            || (buffer[ct] == '\r' && buffer[ct + 1] == '\n'))
            break;
        ct++;
    }
    if (ct + 1 >= bytes || buffer[ct] == '\0'
        || ct - (*i) != 3) // format: (DIGIT).(DIGIT) => 3 characters
        return NULL;

    char *new = malloc(sizeof(char) * 4);
    if (!new)
        return NULL;
    // ct - 1 prcq buf[ct] == '\r'
    new = memcpy(new, buffer + (*i), 3);
    new[3] = 0;
    (*i) += 3;
    if (*i + 1 >= bytes || !(buffer[*i] == '\r' && buffer[(*i) + 1] == '\n'))
    {
        free(new);
        return NULL;
    }
    (*i) += 2;

    return new;
}
// return la longueur de la ligne et -1 si une erreur
int valid_field(char *buffer, int bytes, int i)
{
    if (buffer[i] == '\r' && buffer[i + 1] == '\n')
        if (i + 2 >= bytes)
            return i + 2;
    int db_point = 0;
    while (i + 1 < bytes && !(buffer[i] == '\r' && buffer[i + 1] == '\n'))
    {
        if ((buffer[i] == ' ' || buffer[i] == '\0') && !db_point)
            return -1;
        if (buffer[i] == ':')
        {
            db_point++;
            i++;
        }
        i++;
    }
    if (i + 1 >= bytes || !db_point)
        return -1;
    // + 2 prcq \r\n et je veux la fin de la ligne
    return i + 2;
}

struct string *get_host(char *buffer, int bytes, int *i)
{
    struct string *new = NULL;
    int new_data = 0;
    while (*i < bytes)
    {
        struct string *tmp = malloc(sizeof(struct string));
        if (!tmp)
        {
            string_destroy(new);
            return NULL;
        }
        tmp->size = bytes - (*i);
        tmp->data = buffer + (*i);
        if (!string_compare_n_str(tmp, "Host:", 5) && !new_data)
        {
            free(tmp);
            (*i) += 5;
            if (buffer[*i] == ' ')
                (*i)++;
            int ct = *i;
            while (ct + 1 < bytes && !isblank(buffer[ct]))
            {
                if (buffer[ct] == '\r' && buffer[ct + 1] == '\n')
                    break;
                ct++;
            }
            // doit avoir encore minimum 2 characters pour que ce soit valide
            // dans tt les cas
            if (ct + 2 >= bytes
                || (isblank(buffer[ct])
                    && (buffer[ct + 1] != '\r' || buffer[ct + 2] != '\n')))
            {
                string_destroy(new);
                return NULL;
            }

            // meme chose pour ct - 2 avec \r le +1 et ' '
            new = string_create(buffer + (*i), ct - (*i));
            if (!new)
                return NULL;
            new_data = 1;

            *i = ct + 2;
        }
        else
        {
            free(tmp);
            *i = valid_field(buffer, bytes, *i);
            if (*i == -1)
            {
                string_destroy(new);
                return NULL;
            }
        }
    }

    return new;
}

// init permet a destroy de pas faire nimporte quoi, les NULL sont reconnus
// comme pas encore def et pas var aleatoire
void http_init(struct http *http)
{
    http->url = NULL;
    http->host = NULL;
    http->version = NULL;
}

struct http *create_http(char *buffer, int bytes)
{
    int i = 0;
    struct http *new = malloc(sizeof(struct http));
    if (!new)
        return NULL;

    http_init(new);
    new->method = wich_method(buffer, bytes, &i);

    new->req_tar = ABSOLUTE;
    if (buffer[i] == '/')
        new->req_tar = ORIGIN;

    new->url = get_url(buffer, bytes, &i, new);
    if (!new->url)
    {
        http_destroy(new);
        return NULL;
    }
    new->version = get_version(buffer, bytes, &i);
    if (!new->version)
    {
        http_destroy(new);
        return NULL;
    }
    if (new->req_tar == ORIGIN)
    {
        new->host = get_host(buffer, bytes, &i);
        if (!new->host || !new->host->data)
        {
            http_destroy(new);
            return NULL;
        }
    }
    else
    {
        while (i < bytes)
        {
            i = valid_field(buffer, bytes, i);
            if (i == -1)
            {
                http_destroy(new);
                return NULL;
            }
        }
    }
    return new;
}

void http_destroy(struct http *http)
{
    if (http)
    {
        string_destroy(http->url);
        string_destroy(http->host);
        if (http->version)
            free(http->version);
        free(http);
    }
}
