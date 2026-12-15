#include <arpa/inet.h>
#include <cstdio>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <pthread.h>

#include <string.h>
#include <vector>

#define SIZE 8
#define MINES 10
using namespace std;


// -1 = mine, 0 to 8 = number of adjacent mines
int board[SIZE][SIZE];

// 0 = hidden, 1 = revealed
int revealed[SIZE][SIZE];

// Unicode symbols for the different states
const char *symbols[] = {
    "⬜", "１", "２", "３", "４",
    "５", "６", "７", "８"
};




#define HIDDEN "🟦"
#define MINE   "💣"
#define FLAG   "🚩"

// Counts mines in the eight adjacent cells
int count_neighbors(int row, int col) {
    int count = 0;

    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0)
                continue;

            int r = row + dr;
            int c = col + dc;

            if (r >= 0 && r < SIZE &&
                c >= 0 && c < SIZE &&
                board[r][c] == -1)
                count++;
        }
    }

    return count;
}

// Randomly places mines and calculates cell values
void init_board(void) {
    memset(board, 0, sizeof(board));
    memset(revealed, 0, sizeof(revealed));

    int placed = 0;

    while (placed < MINES) {
        int r = rand() % SIZE;
        int c = rand() % SIZE;

        if (board[r][c] == -1)
            continue;

        board[r][c] = -1;
        placed++;
    }

    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (board[r][c] != -1)
                board[r][c] = count_neighbors(r, c);
        }
    }
}

// Prints the board
// show_all = 1 shows all values including mines
// show_all = 0 shows only revealed cells
void print_board(int out, int show_all) {
    dprintf(out, "   ");

    for (int c = 0; c < SIZE; c++)
        dprintf(out, "  %c", 'A' + c);

    dprintf(out, "\n");

    for (int r = 0; r < SIZE; r++) {
        dprintf(out, "%2d ", r + 1);

        for (int c = 0; c < SIZE; c++) {
            const char *symbol = HIDDEN;

            if (show_all || revealed[r][c]) {
                int v = board[r][c];

                if (v == -1)
                    symbol = MINE;
                else
                    symbol = symbols[v];
            }

            dprintf(out, " %s", symbol);
        }

        dprintf(out, "\n");
    }
}

int check_finish()
{
    for (int i = 0; i < SIZE; i++)
    {
        for (int y = 0; i < SIZE; i++)
        {
            if (board[i][y] != -1 && revealed[i][y] != 1)
            {
                continue;
            }
            else 
            {
                return 0;
            }
        }
        
    }
    return 1;
    
}






const int PORT = 5558;
const int MAX_CLIENTS = 100;


struct Client
{
    int socket;
    char nickname[32];
};
Client clients[MAX_CLIENTS];

int clientCount = 0;


// A separate thread reads the server console and sends its messages to all clients.
void *handleServerInput(void *)
{
    char buffer[256];
    int length;

    while ((length = read(STDIN_FILENO, buffer, sizeof(buffer) - 1)) > 0)
    {
        // Turn the bytes we read into a terminated C string.
        buffer[length] = '\0';

        char message[300];
        int messageLength = snprintf(message, sizeof(message), "Server: %s", buffer);

        for (int i = 0; i < clientCount; i++)
        {
            write(clients[i].socket, message, messageLength);
        }
    }

    return nullptr;
}


void *handleClient(void *argument) //required format so it works with threads
{
    // Convert the generic thread argument back to the client socket number.
    int clientSocket = *(int *)argument;



    char hello[64];
    int helloLength = read(
        clientSocket,
        hello,
        sizeof(hello) - 1);

    hello[helloLength] = '\0';


    if (hello[helloLength - 1] == '\n')
    {
        helloLength--;
    }

    hello[helloLength] = '\0';

    write(clientSocket, hello, helloLength);

    char nickname[32];
    snprintf(nickname, sizeof(nickname), "%s", hello + 6);

    for (int i = 0; i < clientCount; i++)
    {
        if (clients[i].socket == clientSocket)
        {
            snprintf(
                clients[i].nickname,
                sizeof(clients[i].nickname),
                "%s",
                nickname);
            break;
        }
    }

    dprintf(clientSocket, "\n=== Minesweeper ===\n");
    print_board(clientSocket, 0);


    /*nickname*/


    char buffer[256];
    int length;

    while ((length = read(clientSocket, buffer, sizeof(buffer) - 1)) > 0)
    {
        buffer[length] = '\0';

        char message[100];
        int messageLength = snprintf(message, sizeof(message), "%s: %s", nickname, buffer);

        char cmd1[200];
        char cmd2;
        int cmd3;

        int parsed = sscanf(buffer, "%s %c %d", cmd1, &cmd2, &cmd3);

        int preklad = 0;

        if(cmd2 == 'A')
        {
            preklad = 0;
        }
        else if(cmd2 == 'B')
        {
            preklad = 1;
        }
        else if(cmd2 == 'C')
        {
            preklad = 2;
        }
        else if(cmd2 == 'D')
        {
            preklad = 3;
        }
        else if(cmd2 == 'E')
        {
            preklad = 4;
        }
        else if(cmd2 == 'F')
        {
            preklad = 5;
        }
        else if(cmd2 == 'G')
        {
            preklad = 6;
        }
        else if(cmd2 == 'H')
        {
            preklad = 7;
        }


        //dprintf(STDOUT_FILENO, "first: %s second: %d third: %d \n", cmd1, cmd2, cmd3);

        char boardCMD[] = "BOARD\n";
        char openCMD[] = "OPEN";


        write(STDOUT_FILENO, buffer, length);
        if(strcmp(buffer, boardCMD) == 0)
        {
            print_board(clientSocket, 0);
        }


        else if(strcmp(cmd1, openCMD) == 0){
            printf("%d\n", board[cmd3][preklad]);

            

            if(board[preklad][cmd3] == -1)
            {
                revealed[cmd3][preklad]= 1;
                print_board(clientSocket, 0);
                dprintf(clientSocket, "bumbac");

                for (int i = 0; i < clientCount; i++) // when the client disconnects (read returns 0) remove it from the array
                {
                    if (clients[i].socket != clientSocket)
                    {
                        print_board(clients[i].socket, 0);
                    }
                }

                shutdown(clientSocket, SHUT_WR);
                close(clientSocket);
                return nullptr;
            }

            else 
            {
                revealed[cmd3][preklad] = 1;

                for (int i = 0; i < clientCount; i++) // when the client disconnects (read returns 0) remove it from the array
                {
                    if (clients[i].socket != clientSocket)
                    {
                        print_board(clients[i].socket, 0);
                    }
                }

                dprintf(STDOUT_FILENO, "policko: %d\n", revealed[preklad][cmd3]);
                print_board(clientSocket, 0);
            }

        }
        // else if(strcmp(buffer, ))



        for (int i = 0; i < clientCount; i++) //goes through all stored sockets
        {
            if (clients[i].socket != clientSocket)
            {
                write(clients[i].socket, message, messageLength); // Sends the others a message with the sender's nick added.
            }
        }
        //write(STDOUT_FILENO, message, messageLength); // print bytes to the server terminal
    }

    for (int i = 0; i < clientCount; i++) // when the client disconnects (read returns 0) remove it from the array
    {
        if (clients[i].socket == clientSocket)
        {
            // Move the last client into the free slot, the list order doesn't matter.
            clients[i] = clients[clientCount - 1];
            clientCount--;
            break;
        }
    }
    close(clientSocket);

    return nullptr;
}

// void *handleClient(void *argument) //required format so it works with threads
// {
//     // Convert the generic thread argument back to the client socket number.
//     int clientSocket = *(int *)argument;


//     /*nickname*/
//     const char prompt[] = "Enter nick: ";
//     write(clientSocket, prompt, sizeof(prompt) - 1);

//     char nickname[32];
//     int nicknameLength = read(
//         clientSocket,
//         nickname,
//         sizeof(nickname) - 1);

//     // Remove Enter that the client sent along with the nick.
//     if (nickname[nicknameLength - 1] == '\n')
//     {
//         nicknameLength--;
//     }

//     nickname[nicknameLength] = '\0';

//     for (int i = 0; i < clientCount; i++)
//     {
//         if (clients[i].socket == clientSocket)
//         {
//             snprintf(
//                 clients[i].nickname,
//                 sizeof(clients[i].nickname),
//                 "%s",
//                 nickname);
//             break;
//         }
//     }

//     /*nickname*/


//     delete (int *)argument; // The socket number is copied, we don't need the dynamically created int anymore.
//     char buffer[256];
//     int length;

//     while ((length = read(clientSocket, buffer, sizeof(buffer) - 1)) > 0)
//     {
//         buffer[length] = '\0';

//         char message[300];
//         int messageLength = snprintf(message, sizeof(message), "%s: %s", nickname, buffer);

//         for (int i = 0; i < clientCount; i++) //goes through all stored sockets
//         {
//             if (clients[i].socket != clientSocket)
//             {
//                 write(clients[i].socket, message, messageLength); // Sends the others a message with the sender's nick added.
//             }
//         }
//         write(STDOUT_FILENO, message, messageLength); // print bytes to the server terminal
//     }

//     for (int i = 0; i < clientCount; i++) // when the client disconnects (read returns 0) remove it from the array
//     {
//         if (clients[i].socket == clientSocket)
//         {
//             // Move the last client into the free slot, the list order doesn't matter.
//             clients[i] = clients[clientCount - 1];
//             clientCount--;
//             break;
//         }
//     }
//     close(clientSocket);

//     return nullptr;
// }

int main()
{
    srand(time(NULL));

    init_board();

    dprintf(STDOUT_FILENO, "=== DEBUG: Complete board ===\n");
    print_board(STDOUT_FILENO, 1);

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    bind(serverSocket, (sockaddr *)&serverAddress, sizeof(serverAddress));
    listen(serverSocket, 5);

    printf("Server posloucha na portu %d.\n", PORT);

    // Create this thread only once so waiting for keyboard input doesn't block accept().
    pthread_t serverInputThread;
    pthread_create(&serverInputThread, nullptr, handleServerInput, nullptr);
    pthread_detach(serverInputThread);

    while (true)
    {   
        //cool new way to write this (normally without the first line and without the pointer)
        int *clientSocket = new int;
        *clientSocket = accept(serverSocket, nullptr, nullptr);

        clients[clientCount].socket = *clientSocket; // new client socket into the array
        clients[clientCount].nickname[0] = '\0';
        clientCount++;

        
        // more or less the equivalent of fork. But here it's threads
        pthread_t thread;
        pthread_create(&thread, nullptr, handleClient, clientSocket);
        pthread_detach(thread);
    }
}
