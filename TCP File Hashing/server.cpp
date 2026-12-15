#include <cstdio>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include <signal.h>

#include <cstring>
#include <string>
#include <sys/wait.h>
#include <fstream>

void runFile(int clientSocket, const char *pythonCommand)
{
    int pythonInputPipe[2];

    pipe(pythonInputPipe);

    pid_t pythonPid = fork();


    if (pythonPid == 0)
    {
        // Python will read the command from the pipe.
        dup2(pythonInputPipe[0], STDIN_FILENO);

        // Python's output goes straight to the client.
        dup2(clientSocket, STDOUT_FILENO);

        close(pythonInputPipe[0]);
        close(pythonInputPipe[1]);
        close(clientSocket);

        //execlp("python3", "python3", nullptr);
        execlp("file", "file", nullptr);

        perror("execlp");
        _exit(1);
    }

    // The client handler only writes to the pipe.
    close(pythonInputPipe[0]);

    // write(pythonInputPipe[1], pythonCommand, strlen(pythonCommand)); // OG
    write(pythonInputPipe[1], pythonCommand, strlen(pythonCommand));

    close(pythonInputPipe[1]);

    waitpid(pythonPid, nullptr, 0);
}

void runPython(int clientSocket, const char *pythonCommand)
{
    int pythonInputPipe[2];
    int fileInputPipe[2];

    pipe(pythonInputPipe);
    pipe(fileInputPipe);

    char radek[256];


    FILE * soubor;
    soubor = fopen(pythonCommand, "rb");
    fgets(radek, sizeof(radek), soubor);


    pid_t pythonPid = fork();



    if (pythonPid == 0)
    {
        // Python will read the command from the pipe.
        dup2(pythonInputPipe[0], STDIN_FILENO);

        // Python's output goes straight to the client.
        dup2(clientSocket, STDOUT_FILENO);

        close(pythonInputPipe[0]);
        close(pythonInputPipe[1]);
        close(clientSocket);

        //execlp("python3", "python3", nullptr);
        execlp("sha1sum", "sha1sum", nullptr);

        perror("execlp");
        _exit(1);
    }

    // The client handler only writes to the pipe.
    close(pythonInputPipe[0]);

    // write(pythonInputPipe[1], pythonCommand, strlen(pythonCommand)); // OG
    write(pythonInputPipe[1], radek, sizeof(radek));

    close(pythonInputPipe[1]);

    waitpid(pythonPid, nullptr, 0);
}


void handleClient(int clientSocket)
{
    signal(SIGCHLD, SIG_DFL);

    std::string input;
    std::string pythonBatch;
    std::string testBatch;
    int exampleCount = 0;

    int switchh = 0;


    char receivedData[256];

    while (true)
    {
        ssize_t bytesRead = read(clientSocket, receivedData, sizeof(receivedData));

        if (bytesRead == 0)
        {
            printf("Klient se odpojil.\n");
            break;
        }

        if (bytesRead == -1)
        {
            perror("read");
            break;
        }

        for (int index = 0; index < bytesRead; index++)
        {
            char receivedChar = receivedData[index];

            if (receivedChar == '\r')
            {
                continue;
            }

            if (receivedChar != '\n')
            {
                input += receivedChar;
                continue;
            }

            if (input.empty())
            {
                continue;
            }

            if (strcmp(input.c_str(), "q") == 0)
            {
                switchh = 1;
            }

            if(switchh == 0)
            {
                pythonBatch += "print(\"" + input + "=\", " + input + ")\n";
                testBatch += input;
            }



            input.clear();
        }

       if (switchh == 1)
       {
            runPython(clientSocket, testBatch.c_str());
            runFile(clientSocket, testBatch.c_str());

            testBatch.clear();
        }

            
        
    }
}

int main()
{
    signal(SIGCHLD, SIG_IGN);


    // Create a socket for TCP communication.
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    // Set the local address and port.
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5563);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind the configured address to the socket.
    bind(serverSocket, (sockaddr *) &serverAddress, sizeof(serverAddress));

    // Allow incoming connections.
    listen(serverSocket, 5);





    while (true)
    {
        printf("Čekám na klienta...\n");

        int clientSocket = accept(serverSocket, nullptr, nullptr);

        pid_t childPid = fork();


        if (childPid == 0)
        {
            // The child only handles its own client.
            close(serverSocket);

            printf("Klient se připojil.\n");
            handleClient(clientSocket);

            close(clientSocket);
            return 0;
        }

        // The parent handed the client over to the child.
        close(clientSocket);
    }

}
