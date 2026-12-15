#include <arpa/inet.h>
#include <cstdio>
#include <unistd.h>
#include <pthread.h>

const int PORT = 5574;
const char * SERVER_IP = "127.0.0.1";

// This thread waits for server messages and prints them to the terminal.
void *readFromServer(void *argument)
{
    int socketToServer = *(int *)argument;

    char buffer[1024];
    int length;

    while ((length = read(socketToServer, buffer, sizeof(buffer))) > 0)
    {
        write(STDOUT_FILENO, buffer, length);
    }

    return nullptr;
}

int main()
{
    int socketToServer = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr);

    connect(socketToServer, (sockaddr *)&serverAddress, sizeof(serverAddress));

    printf("Pripojeno k serveru.\n");

    /*
    printf("Enter nick: ");
    fflush(stdout);

    char nickname [32];
    int delka = read(STDIN_FILENO, nickname, sizeof(nickname)-1);
    nickname[delka] = '\0';

    char hello[64];
    int delkaHello = snprintf(hello, sizeof(hello), "HELLO %s", nickname);

    write(socketToServer, hello, delkaHello);
    */

    pthread_t serverThread;
    pthread_create(&serverThread, nullptr, readFromServer, &socketToServer);

    char buffer[256];
    int length;

    while ((length = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0)
    {
        write(socketToServer, buffer, length);
    }

    shutdown(socketToServer, SHUT_WR);
    pthread_join(serverThread, nullptr);
    close(socketToServer);
    return 0;
}
