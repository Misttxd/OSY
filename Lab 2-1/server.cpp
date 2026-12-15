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
        // Python bude číst příkaz z roury.
        dup2(pythonInputPipe[0], STDIN_FILENO);

        // Výsledek Pythonu půjde přímo klientovi.
        dup2(clientSocket, STDOUT_FILENO);

        close(pythonInputPipe[0]);
        close(pythonInputPipe[1]);
        close(clientSocket);

        //execlp("python3", "python3", nullptr);
        execlp("file", "file", nullptr);

        perror("execlp");
        _exit(1);
    }

    // Obsluha klienta pouze zapisuje do roury.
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
        // Python bude číst příkaz z roury.
        dup2(pythonInputPipe[0], STDIN_FILENO);

        // Výsledek Pythonu půjde přímo klientovi.
        dup2(clientSocket, STDOUT_FILENO);

        close(pythonInputPipe[0]);
        close(pythonInputPipe[1]);
        close(clientSocket);

        //execlp("python3", "python3", nullptr);
        execlp("sha1sum", "sha1sum", nullptr);

        perror("execlp");
        _exit(1);
    }

    // Obsluha klienta pouze zapisuje do roury.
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


    // Vytvoření socketu pro komunikaci přes TCP.
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    // Nastavení místní adresy a portu.
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5563);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Přiřazení nastavené adresy socketu.
    bind(serverSocket, (sockaddr *) &serverAddress, sizeof(serverAddress));

    // Povolení příchozích spojení.
    listen(serverSocket, 5);





    while (true)
    {
        printf("Čekám na klienta...\n");

        int clientSocket = accept(serverSocket, nullptr, nullptr);

        pid_t childPid = fork();


        if (childPid == 0)
        {
            // Potomek obsluhuje pouze svého klienta.
            close(serverSocket);

            printf("Klient se připojil.\n");
            handleClient(clientSocket);

            close(clientSocket);
            return 0;
        }

        // Rodič předal obsluhu klienta potomkovi.
        close(clientSocket);
    }

}
