#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>

int main(int, char **argv)
{
    srand(time(nullptr));

    addrinfo addressRequest{};
    addressRequest.ai_family = AF_INET;
    addressRequest.ai_socktype = SOCK_STREAM;

    addrinfo *serverAddresses;
    getaddrinfo(argv[1], nullptr, &addressRequest, &serverAddresses);

    sockaddr_in serverAddress = *(sockaddr_in *)serverAddresses->ai_addr;
    serverAddress.sin_port = htons(atoi(argv[2]));
    freeaddrinfo(serverAddresses);

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    connect(serverSocket, (sockaddr *)&serverAddress, sizeof(serverAddress));

    pollfd inputSources[2]{};
    inputSources[0].fd = STDIN_FILENO;
    inputSources[0].events = POLLIN;
    inputSources[1].fd = serverSocket;
    inputSources[1].events = POLLIN;

    while (true)
    {
        int pollResult = poll(inputSources, 2, -1);

        char buffer[256];

        if (inputSources[0].revents & (POLLIN | POLLHUP))
        {
            ssize_t bytesRead = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (bytesRead <= 0) break;

            write(serverSocket, buffer, bytesRead);
        }

        if (inputSources[1].revents & (POLLIN | POLLHUP))
        {
            ssize_t bytesRead = read(serverSocket, buffer, sizeof(buffer));
            if (bytesRead <= 0) break;

            write(STDOUT_FILENO, buffer, bytesRead);
        }
    }

    close(serverSocket);
    return 0;
}
