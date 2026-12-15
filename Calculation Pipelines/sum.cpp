#include <stdio.h>

int main()
{
    double cislo;
    double soucet = 0;

    while (scanf("%lf", &cislo) == 1)
    {
        soucet += cislo;
    }

    printf("%g\n", soucet);

    return 0;
}
