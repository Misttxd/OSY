// Zjednodusena studijni verze: platne argumenty, uspesne systemove volani.
// Spusteni: ./calcpipe 10 even square -> 220
// Oproti 05: bez kontroly argc, rezimu, fork, pipe, dup2, execvp a waitpid.
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{

    int roura[2];
    int roura2[2];
    int roura3[2];
    pipe(roura);
    pipe(roura2);
    pipe(roura3);

     pid_t pidN = fork();

    if(pidN == 0)
    {

        char program[] = "./calcpipeODD";
        //char staticky[] = "10"; 
        char *argumenty[] = {
            program,
            argv[1],
            argv[2],
            argv[2],
            nullptr
        };

        execvp(argumenty[0], argumenty);
        
    }


    // gen: printf zapisuje pres stdout do prvni roury.
    pid_t pid1 = fork();
    if (pid1 == 0)
    {
        dup2(roura[1], STDOUT_FILENO);
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);

        char program[] = "./gen";
        char *argumenty[] = {program, argv[1], nullptr};
        execvp(argumenty[0], argumenty);
        // Uspesne execvp sem nikdy nepokracuje.
        return 1;
    }
    close(roura[1]); // Rodic: dalsi potomci uz tento konec nededi.

    // filter: scanf z prvni roury, printf do druhe.
    pid_t pid2 = fork();
    if (pid2 == 0)
    {
        dup2(roura[0], STDIN_FILENO);
        dup2(roura2[1], STDOUT_FILENO);
        close(roura[0]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);

        char program[] = "./filter";
        char staticky[] = "even";
        //char *argumenty[] = {program, argv[2], nullptr};
        char *argumenty[] = {
            program,
            staticky,
            nullptr
        };
        execvp(argumenty[0], argumenty);
        return 1;
    }
    close(roura[0]);
    close(roura2[1]);

    // transform: scanf z druhe roury, printf do treti.
    pid_t pid3 = fork();
    if (pid3 == 0)
    {
        dup2(roura2[0], STDIN_FILENO);
        dup2(roura3[1], STDOUT_FILENO);
        close(roura2[0]);
        close(roura3[0]);
        close(roura3[1]);

        char program[] = "./transform";
        char *argumenty[] = {program, argv[2], nullptr};
        execvp(argumenty[0], argumenty);
        return 1;
    }
    close(roura2[0]);
    close(roura3[1]);

    // sum: scanf z treti roury, printf zustava do terminalu.
    pid_t pid4 = fork();
    if (pid4 == 0)
    {
        dup2(roura3[0], STDIN_FILENO);
        close(roura3[0]);

        char program[] = "./sum";
        char *argumenty[] = {program, nullptr};
        execvp(argumenty[0], argumenty);
        return 1;
    }
    close(roura3[0]); // Rodic uz nema otevreny zadny konec rour.

   

    // Vsechny procesy uz bezi; teprve ted na ne cekame.
    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);
    waitpid(pid3, nullptr, 0);
    waitpid(pid4, nullptr, 0);
    return 0;
}
