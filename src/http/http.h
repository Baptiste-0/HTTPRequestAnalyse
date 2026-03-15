#ifndef HTTP_H
#define HTTP_H

#include "../utils/string/string.h"

enum method
{
    GET,
    HEAD,
    OTHER
};

enum request_target
{
    ORIGIN,
    ABSOLUTE
};

struct http
{
    enum method method;
    enum request_target req_tar;
    struct string *url;
    struct string *host;
    char *version;
};

struct http *create_http(char *buffer, int bytes);
void http_destroy(struct http *http);

#endif /* ! HTTP_H */
