#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Pouziti: %s even|odd\n", argv[0]);
        return 1;
    }

    int cislo;

    while (scanf("%d", &cislo) == 1)
    {
        if(strcmp("even", argv[1]) == 0)
        {
            if ((cislo%2 )== 0){
                printf("%d\n", cislo);
                continue;
            }
        }
        else if(strcmp("odd", argv[1]) == 0)
        {
            if ((cislo%2) != 0)
            {
                printf("%d\n", cislo);
                continue;
            }
            
        }
    }

    return 0;
}