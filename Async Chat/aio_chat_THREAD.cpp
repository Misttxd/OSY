#include <aio.h>
#include <arpa/inet.h>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#include <cstdio>

#define QUIT_COMMAND     "quit"
#define BUFFER_SIZE      512
#define MAX_DESCRIPTORS  1024

const int PORT = 5568;
const char * SERVER_IP = "127.0.0.1";

int notificationPipe[2];
pthread_mutex_t clientsMutex = PTHREAD_MUTEX_INITIALIZER;

struct CompletedRead
{
    aiocb *request;
    int bytesRead;
};

struct Client
{
    aiocb *request;
    char buffer[BUFFER_SIZE];
    bool active;
};

std::vector< char[BUFFER_SIZE] > readBuffers(MAX_DESCRIPTORS);
std::vector< aiocb > readRequests(MAX_DESCRIPTORS);
bool clientStatus[MAX_DESCRIPTORS];


void *messageThread(void *)
{
    bool localTest = 0;
    while (true)
    {
        
        CompletedRead completedRead;
        read(notificationPipe[0], &completedRead, sizeof(completedRead));
        

        aiocb *finishedRequest = completedRead.request;
        int bytesRead = completedRead.bytesRead;

        
        pthread_mutex_lock(&clientsMutex);

        if (bytesRead <= 0)
        {
            close(finishedRequest->aio_fildes);
            finishedRequest->aio_fildes = -1;
            pthread_mutex_unlock(&clientsMutex);
            continue;
        }

        

        char *receivedData = (char *)finishedRequest->aio_buf;

        printf("recieved data: %s", receivedData);

        char command[300];
        int count = 0;

        /* int parsed = */ sscanf(receivedData, "%s %d", command, &count);

        printf("command: %s\n", command);

        

        

        if (strcmp(command, "quit") == 0)
        {

            printf("\nstane se QUIT\n");
            _exit(EXIT_SUCCESS);
        }

        if (strcmp(command, "list") == 0)
        {
            printf("\nClients: \n");

            for (int clientFd = STDERR_FILENO + 1; clientFd < MAX_DESCRIPTORS; clientFd++)
            {
                if (readRequests[clientFd].aio_fildes != -1 && clientStatus[clientFd] == 1)
                {
                    printf("FD %d: active \n", readRequests[clientFd].aio_fildes);
                }
                else if (readRequests[clientFd].aio_fildes != -1 && clientStatus[clientFd] == 0)
                {
                    printf("FD %d: paused  \n", readRequests[clientFd].aio_fildes);
                }
            }
            printf("SENDER FD %d:  \n", readRequests[finishedRequest->aio_fildes].aio_fildes);
        }

        if (readRequests[finishedRequest->aio_fildes].aio_fildes == 0)
        {
            if (strcmp(command, "pause") == 0)
            {
                clientStatus[count] = 0;
            }
            if (strcmp(command, "resume") == 0)
            {
                clientStatus[count] = 1;
                aio_read(&readRequests[count]);
            }
        }

        localTest = clientStatus[readRequests[finishedRequest->aio_fildes].aio_fildes];


        if (localTest == 0 && readRequests[finishedRequest->aio_fildes].aio_fildes != 0)
        {
            printf("\nPOKRACOVANI\n");
            // pthread_mutex_unlock(&clientsMutex);
            //continue;
        }

        else if (localTest == 1 && readRequests[finishedRequest->aio_fildes].aio_fildes != 0)
        {
            write(STDOUT_FILENO, receivedData, bytesRead);

            for (int clientFd = STDERR_FILENO + 1; clientFd < MAX_DESCRIPTORS; clientFd++)
            {
                if (readRequests[clientFd].aio_fildes != -1)
                {
                    write(readRequests[clientFd].aio_fildes, receivedData, bytesRead);
                }
            }
            // printf("\nTEST: 1: %d, 2: %d\n", finishedRequest->aio_fildes, readRequests[finishedRequest->aio_fildes].aio_fildes);

            aio_read(finishedRequest);
            pthread_mutex_unlock(&clientsMutex);
        }

        if (readRequests[finishedRequest->aio_fildes].aio_fildes == 0)
        {
            write(STDOUT_FILENO, receivedData, bytesRead);

            for (int clientFd = STDERR_FILENO + 1; clientFd < MAX_DESCRIPTORS; clientFd++)
            {
                if (readRequests[clientFd].aio_fildes != -1)
                {
                    write(readRequests[clientFd].aio_fildes, receivedData, bytesRead);
                }
            }
            // printf("\nTEST: 1: %d, 2: %d\n", finishedRequest->aio_fildes, readRequests[finishedRequest->aio_fildes].aio_fildes);

            aio_read(finishedRequest);
            pthread_mutex_unlock(&clientsMutex);
        }
        pthread_mutex_unlock(&clientsMutex);
    }

    return nullptr;
}

void handler_THREAD(sigval value)
{
    aiocb *finishedRequest = (aiocb *)value.sival_ptr;

    CompletedRead completedRead;
    completedRead.request = finishedRequest;
    completedRead.bytesRead = aio_return(finishedRequest);

    write(notificationPipe[1], &completedRead, sizeof(completedRead));
}

int main()
{
    signal(SIGPIPE, SIG_IGN);

    int listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr);

    int reuseAddress = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &reuseAddress, sizeof(reuseAddress));

    if (bind(listenSocket, (const sockaddr *)&serverAddress, sizeof(serverAddress)) < 0 ||
        listen(listenSocket, 1) < 0)
    {
        return EXIT_FAILURE;
    }

    pipe(notificationPipe);

    pthread_t thread;
    pthread_create(&thread, nullptr, messageThread, nullptr);
    pthread_detach(thread);

    for (int fd = 0; fd < MAX_DESCRIPTORS; fd++)
    {
        aiocb &request = readRequests[fd];
        request.aio_fildes = -1;
        request.aio_buf = readBuffers[fd];
        request.aio_nbytes = BUFFER_SIZE;
        request.aio_sigevent.sigev_notify = SIGEV_THREAD;
        request.aio_sigevent.sigev_notify_function = handler_THREAD;
        request.aio_sigevent.sigev_notify_attributes = nullptr;
        request.aio_sigevent.sigev_value.sival_ptr = &request;
    }

    readRequests[STDIN_FILENO].aio_fildes = STDIN_FILENO;
    aio_read(&readRequests[STDIN_FILENO]);

    while (true)
    {
        int clientSocket = accept(listenSocket, nullptr, nullptr);

        pthread_mutex_lock(&clientsMutex);
        readRequests[clientSocket].aio_fildes = clientSocket;
        aio_read(&readRequests[clientSocket]);

        clientStatus[clientSocket] = 1;
        printf("\n%d\n", clientSocket);
        pthread_mutex_unlock(&clientsMutex);
    }
}
