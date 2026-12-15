#include <stddef.h>
#include <stdio.h>

#include <stdlib.h>

#include "../libcharutil.h"
#include "../strtransform_lib.h"

void transform_line(char *line)
{
    int i;

    for (i = 0; line[i] != '\0'; i++) {
        if (is_lower(line[i])) {
            line[i] = to_upper(line[i]);
        } else if (is_upper(line[i])) {
            line[i] = to_lower(line[i]);
        }
    }

    printf("%s", line);
}
