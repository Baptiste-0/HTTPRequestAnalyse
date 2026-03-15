#include "string.h"

#define MIN(A, B) (((A) < (B)) ? (A) : (B))

struct string *string_create(const char *str, size_t size)
{
    struct string *new = malloc(sizeof(struct string));
    if (!new)
        return NULL;
    new->size = size;
    new->data = malloc(sizeof(char) * size);
    if (!new->data)
    {
        free(new);
        return NULL;
    }

    for (size_t i = 0; i < size; i++)
        new->data[i] = str[i];
    return new;
}

int string_compare_n_str(const struct string *str1, const char *str2, size_t n)
{
    size_t i = 0;
    while (i < str1->size && i < n)
    {
        int res = str1->data[i] - str2[i];
        if (res != 0)
            return res;
        i++;
    }
    if (i != n)
    {
        if (i == str1->size)
        {
            return -1;
        }
    }
    return 0;
}

void string_concat_str(struct string *str, const char *to_concat, size_t size)
{
    if (!size)
        return;

    str->data = realloc(str->data, sizeof(char) * (str->size + size));
    if (!str->data)
    {
        // je me sert de cette fonction que pour log et ça <= permet de faire
        // descendre lerreur tt en bas sans rien faire
        str->size = 0;
        return;
    }
    size_t i2 = 0;
    for (size_t i = str->size; i < size + str->size; i++, i2++)
        str->data[i] = to_concat[i2];

    str->size += size;
}

void string_destroy(struct string *str)
{
    if (str)
    {
        if (str->data)
            free(str->data);
        free(str);
    }
}
