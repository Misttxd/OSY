#include <stdio.h>

#include "strtransform_lib.h"

int main(void)
{
    char line[1024];

    while (fgets(line, sizeof(line), stdin) != NULL) {
        transform_line(line);
    }

    return 0;
}
