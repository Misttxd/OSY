// Simplified study version: valid arguments, successful system calls.
// Run: ./calcpipe 10 even square -> 220
// Compared to 05: no checks for argc, mode, fork, pipe, dup2, execvp or waitpid.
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


    // gen: printf writes through stdout to the first pipe.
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
        // A successful execvp never continues here.
        return 1;
    }
    close(roura[1]); // Parent: later children won't inherit this end.

    // filter: scanf from the first pipe, printf to the second.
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

    // transform: scanf from the second pipe, printf to the third.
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

    // sum: scanf from the third pipe, printf still goes to the terminal.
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
    close(roura3[0]); // The parent has no pipe ends open anymore.

   

    // All processes are running now; only now do we wait for them.
    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);
    waitpid(pid3, nullptr, 0);
    waitpid(pid4, nullptr, 0);
    return 0;
}
