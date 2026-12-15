#include <arpa/inet.h>
#include <cstdio>
#include <unistd.h>
#include <string.h>

#include <sys/wait.h>

#include <mqueue.h>
#include <fcntl.h>
#include <poll.h>

#include <sys/mman.h>

#include <signal.h>
#include <poll.h>
#include <cstring>

const int PORT = 5568;
const int MAX_CLIENTS = 100;



const int history_size = 5;

char history[history_size][300];

int historyCounter;



enum Type
{
    MSG_CHAT,
    MSG_HISTORY_REQUEST,
    MSG_HISTORY_RESPONSE,
    MSG_STORE,
    MSG_GET_HISTORY
};

struct Message
{
    Type type;
    int senderSocket; //identifikator klienta
    int length;
    char text[300];
    char history[history_size][300];
};

struct Client
{
    int socket;
    char nickname[32];
    int PID;
};

Client clients[MAX_CLIENTS];
int clientCount = 0;


void handleClient(int socket, mqd_t *fronta)
{
    int clientSocket = socket;


    /*nickname*/
    const char prompt[] = "Zadej nick: ";
    write(clientSocket, prompt, sizeof(prompt) - 1);

    char nickname[32];
    int nicknameLength = read(
        clientSocket,
        nickname,
        sizeof(nickname) - 1);

    // Odstraníme Enter, který klient poslal společně s nickem.
    if (nickname[nicknameLength - 1] == '\n')
    {
        nicknameLength--;
    }

    nickname[nicknameLength] = '\0';


    char buffer[256];
    int length;

    Message zprava = {};

    while ((length = read(clientSocket, buffer, sizeof(buffer) - 1)) > 0)
    {
        buffer[length] = '\0';

        char message[300];
        int messageLength = snprintf(message, sizeof(message), "%s: %s", nickname, buffer);



        char command[300];

        /* int parsed = */sscanf(buffer, "%s ", command);

        dprintf(STDOUT_FILENO, "command: %s \n", command);

        if(strcmp(command, "/history") == 0)
        {
            dprintf(STDOUT_FILENO, "\nFUNGUJE!!\n");
            zprava.type = MSG_HISTORY_REQUEST;
            zprava.senderSocket = clientSocket;
            zprava.length = messageLength;
            strcpy(zprava.text, message);

            mq_send(*fronta, (const char *)&zprava, sizeof(zprava), 0);
        }
        else 
        {
            zprava.type = MSG_CHAT;
            zprava.senderSocket = clientSocket;
            zprava.length = messageLength;
            strcpy(zprava.text, message);

            mq_send(*fronta, (const char *)&zprava, sizeof(zprava), 0);
        }
        






        
    }

    close(clientSocket);

    return;
}

int main()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    bind(serverSocket, (sockaddr *)&serverAddress, sizeof(serverAddress));
    listen(serverSocket, 5);

    printf("Server posloucha na portu %d.\n", PORT);




    mq_attr attributes;

    bzero(&attributes, sizeof(attributes));
    attributes.mq_flags = 0;
    attributes.mq_maxmsg = 8;
    attributes.mq_msgsize = sizeof(Message);


    mqd_t fronta = mq_open("/chat_queue14", O_RDWR | O_CREAT, 0660, &attributes);

    mq_attr attributes2;

    bzero(&attributes2, sizeof(attributes2));
    attributes2.mq_flags = 0;
    attributes2.mq_maxmsg = 8;
    attributes2.mq_msgsize = sizeof(Message);
    mqd_t frontaHistory = mq_open("/history_queue14", O_RDWR| O_CREAT, 0660, &attributes2);

    auto historie = static_cast<char **>(mmap(nullptr, sizeof(history), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0));

    pid_t historyHandler = fork();

    if (historyHandler == 0) //history handler process
    {

        const int history_size2 = 5;

        char history2[history_size2][300];

        int historyCounter2;

        mqd_t fronta = mq_open("/chat_queue14", O_RDWR , 0660, &attributes);
        mqd_t frontaHistory2 = mq_open("/history_queue14", O_RDWR, 0660, &attributes2);

        while(true)
        {
            Message zprava;

            mq_receive(frontaHistory2, (char *)&zprava, sizeof(zprava), nullptr);

            if (zprava.type == MSG_STORE)
            {
                
                if (historyCounter2 >= history_size2)
                {
                    for (int i = 0; i < history_size2; i++)
                    {
                        strcpy(historie[i], historie[i + 1]);
                    }
                    historyCounter2 = history_size2 - 1;
                }

                strcpy(historie[historyCounter2], zprava.text);
                historyCounter2++;
            }

            Message odezva;
            odezva.type = MSG_HISTORY_RESPONSE;

            if (zprava.type == MSG_GET_HISTORY)
            {
                memcpy(odezva.history, history2, sizeof(history2));

                mq_send(fronta, (const char *)&zprava, sizeof(zprava), 0);
            }
        }

        return 0;        
    }


    pollfd sources[4];

    sources[0].fd = serverSocket;
    sources[0].events = POLLIN;

    sources[1].fd = fronta;
    sources[1].events = POLLIN;

    sources[2].fd = STDIN_FILENO;
    sources[2].events = POLLIN;

    sources[3].fd = frontaHistory;
    sources[3].events = POLLIN;

    while (true)
    {
        poll(sources, 4, 1000);

        if (sources[3].revents & POLLIN)
        {
            Message zprava;

            mq_receive(frontaHistory, (char *)&zprava, sizeof(zprava), nullptr);

            dprintf(STDOUT_FILENO, "\nPRISLA ZPRAVA!!\n");
            dprintf(zprava.senderSocket, "\n--- HISTORIE CHATU ---\n");
            for (int i = 0; i < history_size; i++)
            {
                dprintf(zprava.senderSocket, "%s", history[i]);
            }
            dprintf(zprava.senderSocket, "--- KONEC HISTORIE ---\n");
        }

        if (sources[0].revents & POLLIN)
        {
            int clientSocket;
            clientSocket = accept(serverSocket, nullptr, nullptr);

            clients[clientCount].socket = clientSocket; // nový socket klienta do pole
            clients[clientCount].nickname[0] = '\0';
            
            clientCount++;

            pid_t potomek = fork();
            clients[clientCount - 1].PID = potomek;

            if (potomek == 0)
            {

                close(serverSocket);

                for (int i = 0; i < clientCount; i++)
                {
                    if (clients[i].socket != clientSocket)
                    {
                        close(clients[i].socket);
                    }
                }

                handleClient(clientSocket, &fronta);

                return 0;
            }
        }

        if(sources[1].revents & POLLIN)
        {
            Message zprava;

            mq_receive(fronta, (char *) &zprava, sizeof(zprava), nullptr);

            write(STDOUT_FILENO, zprava.text, zprava.length);


            if(zprava.type == MSG_CHAT)
            {

                if (historyCounter >= history_size)
                {
                    for (int i = 0; i < history_size; i++)
                    {
                        strcpy(history[i], history[i + 1]);
                    }
                    historyCounter = history_size - 1;
                }

                strcpy(history[historyCounter], zprava.text);
                historyCounter++;

                for (int i = 0; i < clientCount; i++)
                {
                    if (clients[i].socket != zprava.senderSocket)
                    {
                        write(
                            clients[i].socket,
                            zprava.text,
                            zprava.length);
                    }
                }
            }

            else if (zprava.type == MSG_HISTORY_REQUEST)
            {

                mq_send(frontaHistory, (const char *)&zprava, sizeof(zprava), 0);

                for (int i = 0; i < history_size; i++)
                {
                    dprintf(zprava.senderSocket, "%s", historie[i]);
                }
                



                // dprintf(zprava.senderSocket, "\nhistory:\n");
                // for (int i = 0; i < history_size; i++)
                // {
                //     dprintf(zprava.senderSocket, "%s", history[i]);
                // }

                // dprintf(STDOUT_FILENO, "\nPRISLA ZPRAVA!!\n");
                // dprintf(zprava.senderSocket, "\n--- HISTORIE CHATU ---\n");
                // for (int i = 0; i < history_size; i++)
                // {
                //     dprintf(zprava.senderSocket, "%s", history[i]);
                // }
                // dprintf(zprava.senderSocket, "--- KONEC HISTORIE ---\n");
                
            }
            else if (zprava.type == MSG_HISTORY_RESPONSE)
            {

                dprintf(zprava.senderSocket, "\n--- HISTORIE CHATU ---\n");
                for (int i = 0; i < history_size; i++)
                {
                    dprintf(zprava.senderSocket, "%s", zprava.history[i]);
                }
                dprintf(zprava.senderSocket, "--- KONEC HISTORIE ---\n");
            }
        }

        if (sources[2].revents & POLLIN)
        {
            char buffer[256];
            int length = read(STDIN_FILENO, buffer, sizeof(buffer) - 1);

            if (length <= 0)
            {
                break;
            }

            buffer[length] = '\0';

            char message[300];
            int messageLength = snprintf(message, sizeof(message), "Server: %s", buffer);

            for (int i = 0; i < clientCount; i++)
            {
                write(clients[i].socket, message, messageLength);
            }
        }

        pid_t ukoncenyPotomek;

        while ((ukoncenyPotomek = waitpid(-1, nullptr, WNOHANG)) > 0)
        {
            for (int i = 0; i < clientCount; i++)
            {
                if (clients[i].PID == ukoncenyPotomek)
                {
                    close(clients[i].socket);

                    clients[i] = clients[clientCount - 1];
                    clientCount--;

                    break;
                }
            }
        }
    }

    mq_close(fronta);
    mq_close(fronta);
    mq_unlink("/chat_queue");
    close(serverSocket);

    return 0;
}
