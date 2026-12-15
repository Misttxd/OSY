#include <stdio.h>
#include <string.h>
#include <math.h>

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Pouziti: %s square|sqrt|neg\n", argv[0]);
        return 1;
    }

    double cislo;

    while (scanf("%lf", &cislo) == 1)
    {

        if (strcmp("square", argv[1]) == 0)
        {
            double output = cislo * cislo;
            printf("%.2lf\n", output);
        }
        else if (strcmp("sqrt", argv[1]) == 0)
        {
            double output = sqrt(cislo);
            printf("%.2lf\n", output);
        }
        else if (strcmp("neg", argv[1]) == 0)
        {
            double output = cislo * (-1);
            printf("%.2lf\n", output);
        }
    }

    return 0;
}