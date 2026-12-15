#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <math.h>

int main(int argc, char *argv[])
{

    int n = atoi(argv[1]);

    int roura1[2];
    pipe(roura1);

    pid_t pidN = fork();
    
    if (strcmp("square", argv[2]) == 0 && pidN == 0)
    {
        dup2(roura1[1], STDOUT_FILENO);
        close(roura1[0]);
        close(roura1[1]);

        if(pidN == 0)
        {
            char program[] = "./calcpipeEVEN";
            char *argumenty[] = {
                program,
                argv[1],
                argv[2], //doesn't matter
                argv[2],
                nullptr
            };

            execvp(argumenty[0], argumenty);
            return 1;
        }
    }

    else if (strcmp("sqrt", argv[2]) == 0)
    {
        dup2(roura1[1], STDOUT_FILENO);
        close(roura1[0]);
        close(roura1[1]);

        if(pidN == 0)
        {
            char program[] = "./calcpipeEVEN";
            char staticky[] = "EVEN";
            char *argumenty[] = {
                program,
                argv[1],
                staticky, //doesn't matter
                argv[2],
                nullptr
            };

            execvp(argumenty[0], argumenty);
            return 1;
        }
        
    }
    else if (strcmp("neg", argv[2]) == 0)
    {
        dup2(roura1[1], STDOUT_FILENO);
        close(roura1[0]);
        close(roura1[1]);

        if(pidN == 0)
        {
            char program[] = "./calcpipeEVEN";
            char staticky[] = "EVEN";
            char *argumenty[] = {
                program,
                argv[1],
                staticky, //doesn't matter
                argv[2],
                nullptr
            };

            execvp(argumenty[0], argumenty);
            return 1;
        }
        
    }

    int cisloIN;
    int cisla[2];
    int index = 0;

    dup2(roura1[0], STDIN_FILENO);
    close(roura1[0]);
    close(roura1[1]);

    while (scanf("%d", &cisloIN) == 1)
    {
        cisla[index] = cisloIN;
        index ++;
    }

    // for (int cislo : cisla){             //debug
    //     printf("%d\n", cislo);
    // }

    printf("Even: %d\n", cisla[0]);
    printf("Odd: %d\n", cisla[1]);
    printf("Total: %d\n", cisla[0] + cisla[1]);
    printf("Difference: %d\n", abs(cisla[0] - cisla[1]));

    return 0;
}