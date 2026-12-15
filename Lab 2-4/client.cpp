#include <arpa/inet.h>
#include <poll.h>
#include <cstdio>
#include <unistd.h>

const int PORT = 5568;
const char * SERVER_IP = "127.0.0.1";

int main()
{
    int socketToServer = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr);

    connect(socketToServer, (sockaddr *)&serverAddress, sizeof(serverAddress));

    printf("Pripojeno k serveru.\n");

    pollfd sources[2];
    sources[0].fd = STDIN_FILENO;
    sources[0].events = POLLIN;
    
    sources[1].fd = socketToServer;
    sources[1].events = POLLIN;

    while (true)
    {
        poll(sources, 2, -1);

        char buffer[256];

        if (sources[0].revents & POLLIN)
        {
            int length = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (length <= 0)
            {
                break;
            }

            write(socketToServer, buffer, length);
        }

        if (sources[1].revents & POLLIN)
        {
            int length = read(socketToServer, buffer, sizeof(buffer));
            if (length <= 0)
            {
                break;
            }

            write(STDOUT_FILENO, buffer, length);
        }
    }

    close(socketToServer);
    return 0;
}
