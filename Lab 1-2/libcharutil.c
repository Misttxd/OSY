#include "libcharutil.h"

int is_lower(char c)
{
    if (c >= 'a' && c <= 'z'){
        return 1;
    }
    return 0;
}

int is_upper(char c)
{

     if (c >= 'A' && c <= 'Z'){
        return 1;
    }
    return 0;
}

char to_lower(char c)
{
    char c_n = c - 'A' + 'a';
    return c_n;
}

char to_upper(char c)
{
    char c_n = c - 'a' + 'A';
    return c_n;
}
