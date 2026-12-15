#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Pouziti: %s N\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);

    for (int i = 1; i<=n; i++)
    {
        printf("%d\n", i);
    }

    return 0;
}