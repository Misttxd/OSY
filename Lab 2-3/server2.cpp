#include <arpa/inet.h>
#include <cstdio>
#include <unistd.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <signal.h>
#include <poll.h>
#include <cstring>

#include <cstdlib>

#define LIGHT "💡"

const int PORT = 5574;

int xRozmerGlobal = 9;
int yRozmerGlobal = 9;

void print_scrabble(int out, const char pole[9][9])
{
    dprintf(out, "  A B C D E F G H I\n");

    for (int r = 0; r < 9; r++)
    {
        dprintf(out, "%d", r + 1);

        for (int c = 0; c < 9; c++)
        {
            dprintf(out, " %c", pole[r][c]);
        }

        dprintf(out, "\n");
    }
}

struct Hra
{
    char pole[9][9];
    int pocetTahu;
    pid_t hraci[10];
    sem_t zamekMist;
    sem_t tahy[10];
};

// With the list locked, find the next occupied slot in the circle.
void predejTah(Hra *hra, int misto, int n)
{
    for (int posun = 1; posun <= n; posun++)
    {
        int dalsi = (misto + posun) % n;

        if (hra->hraci[dalsi] != 0)
        {
            sem_post(&hra->tahy[dalsi]);
            break;
        }
    }
}

// Read one line from the socket and only keep the start of an overly long move.
int nactiTah(int soket, char tah[7]) // CHANGE
{
    int delka = 0;
    char znak;
    while (read(soket, &znak, 1) == 1)
    {
        if (znak == '\n')
        {
            if (delka == 6 && tah[5] == '\r')
            {
                return 5;
            }
            return delka;
        }
        if (delka < 7)
        {
            tah[delka++] = znak;
        }
    }
    return -1;
}

int main(int argc, char *argv[])
{
    // After a client disconnects the child must still release its slot, even when writing to the socket.
    signal(SIGPIPE, SIG_IGN);
    // The system cleans up finished children automatically.
    signal(SIGCHLD, SIG_IGN);

    int n = 10;
    // The startup argument sets the table capacity, default is 10.
    if (argc > 1)
    {
        n = atoi(argv[1]);
    }

    if (n < 3 || n > 10)
    {
        printf("Kapacita musi byt od 3 do 10.\n");
        return 1;
    }

    int xRozmer;
    int yRozmer;

    /* int parsed =*/sscanf(argv[2], "%dx%d", &xRozmer, &yRozmer); // FUTURE TOD

    // Create shared memory before fork so all children use the same game.
    auto hra = static_cast<Hra *>(mmap(nullptr, sizeof(Hra), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0));

    // The lock is shared between processes and starts with one available permit.
    sem_init(&hra->zamekMist, 1, 1);

    // Each slot has its own shared semaphore, starting without a turn permit.
    for (int i = 0; i < n; i++)
    {
        sem_init(&hra->tahy[i], 1, 0);
    }

    auto pole = hra->pole;

    for (int r = 0; r < 9; r++)
    {
        for (int c = 0; c < 9; c++)
        {
            pole[r][c] = '.';
        }
    }

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    bind(serverSocket, (sockaddr *)&serverAddress, sizeof(serverAddress));
    listen(serverSocket, 5);

    printf("Server posloucha na portu %d.\n", PORT);
    FILE * soubor = fopen("log.txt", "wt");

    while (true)
    {
        
        int clientSocket;
        clientSocket = accept(serverSocket, nullptr, nullptr);

        // char rozmery[64];
        // int rozmeryLength = read(clientSocket, rozmery, sizeof(rozmery) - 1);

        // rozmery[rozmeryLength] = '\0';

        // int xRozmer;
        // int yRozmer;

        // int parsed = sscanf(rozmery, "%dx%d", &xRozmer, &yRozmer);

        pid_t potomek = fork();

        if (potomek == 0)
        {
            close(serverSocket);
            int misto = -1;

            // Lock the player list so two processes can't take the same slot.
            sem_wait(&hra->zamekMist);

            // In one pass find the first free slot and check if someone is already playing.
            bool prvniHrac = true;
            for (int i = 0; i < n; i++)
            {
                if (hra->hraci[i] != 0)
                {
                    prvniHrac = false;
                }
                else if (misto == -1)
                {
                    misto = i;
                }
            }

            char vstupniPole[9][9];
            if (misto != -1)
            {
                hra->hraci[misto] = getpid();
                // Send a copy of the board so it doesn't change while being printed.
                memcpy(vstupniPole, pole, sizeof(vstupniPole));
                // The first connected player gets the first turn permit.
                if (prvniHrac)
                {
                    sem_post(&hra->tahy[misto]);
                }
            }
            // Unlock the list so another process can work with it.
            sem_post(&hra->zamekMist);

            if (misto == -1)
            {
                dprintf(clientSocket, "Vsechna mista jsou obsazena.\n");
                close(clientSocket);
                return 0;
            }

            dprintf(clientSocket, "Mas misto %d.\n", misto + 1);

            // print_scrabble(clientSocket, vstupniPole);

            char tah[7];
            pollfd spojeni{clientSocket, POLLRDHUP, 0};
            bool mamTah = false;

            int i = 1;
            while (true)
            {

                // While waiting for the permit also check if the client disconnected.
                while (!(mamTah = (sem_trywait(&hra->tahy[misto]) == 0)))
                {
                    if (poll(&spojeni, 1, 100) > 0)
                    {
                        break;
                    }
                }
                if (!mamTah)
                {
                    break;
                }

                int sizePoleX = sizeof(pole) + 1;
                int sizePoleY = sizeof(pole[1]);
                int lightsOn = 0;

                for (int i = 0; i < sizePoleX; i++)
                {
                    for (int y = 0; y < sizePoleY; y++)
                    {
                        if (pole[i][y] == 'S')
                        {
                            lightsOn++;
                        }
                    }
                }

                dprintf(clientSocket, "========== OSY LIGHTS ==========\n");
                print_scrabble(clientSocket, pole);

                dprintf(clientSocket, "Turn: %d / 50 \n", hra->pocetTahu);
                dprintf(clientSocket, "Lights ON : %d\n", lightsOn);
                dprintf(clientSocket, "Player PID: %d\n ", hra->hraci[misto]);

                if (hra->pocetTahu == 50)
                {
                    dprintf(clientSocket, "50 tahu, konec hry.\n");
                    break;
                }

                dprintf(clientSocket, "Jsi na tahu.\n");

                int delka = nactiTah(clientSocket, tah);

                printf("\n %s %d wwwwwwwwwww\n ", tah, i);
                fprintf(soubor, "Player PID : % d , tah: %s\n ", hra->hraci[misto], tah);

                printf("\nPlayer PID : % d , tah: %s\n ", hra->hraci[misto], tah);

                // Check coordinates before using them as array indices.
                // if (delka != 5 || tah[1] != '-' || tah[3] != '-' ||
                //     tah[0] < 'A' || tah[0] > 'I' || tah[2] < '1' || tah[2] > '9' ||
                //     tah[4] < 'A' || tah[4] > 'Z' ||
                //     pole[tah[2] - '1'][tah[0] - 'A'] != '.')
                // {
                //     dprintf(clientSocket, "Invalid move or occupied cell. Try again.\n");
                //     sem_post(&hra->tahy[misto]);
                //     continue;
                // }

                sem_wait(&hra->zamekMist);
                int xCord = tah[2] - '1';
                int yCord = tah[0] - 'A';

                bool done = 1;

                for (int i = 0; i < sizePoleX; i++)
                {

                    for (int y = 0; y < sizePoleY; y++)
                    {
                        if (hra->pole[i][y] == '.')
                        {
                            done = 0;
                        }
                    }
                }
                if (done == 1)
                {
                    dprintf(clientSocket, "\nKONEC!!!!!!!!!!!!!!!\n");
                }

                // if (pole[xCord][yCord] == 'S') //TOD
                // {
                //     for (int i = 0; i < sizePoleX; i++)
                //     {
                //         pole[xCord][i] = '.';
                //     }
                //     for (int i = 0; i < sizePoleX; i++)
                //     {
                //         pole[i][yCord] = '.';
                //     }
                // }
                // else if (pole[xCord][yCord] == '.')
                // {
                //     for (int i = 0; i < sizePoleX; i++)
                //     {
                //         pole[xCord][i] = 'S';
                //     }
                //     for (int i = 0; i < sizePoleX; i++)
                //     {
                //         pole[i][yCord] = 'S';
                //     }
                // }

                // // for (int i = 0; i < sizePoleX; i++)
                // // {
                // //     if (pole[xCord][i] == '.')
                // //     {
                // //         pole[xCord][i] = 'S';
                // //     }
                // //     else if (pole[xCord][i] == 'S')
                // //     {
                // //         pole[xCord][i] = '.';
                // //     }
                // // }
                // // for (int i = 0; i < sizePoleY; i++)
                // // {
                // //     pole[i][yCord] = 'S';

                // //     if (pole[i][yCord] == '.')
                // //     {
                // //         pole[i][yCord] = 'S';
                // //     }
                // //     else if (pole[i][yCord] == 'S')
                // //     {
                // //         pole[i][yCord] = '.';
                // //     }
                // // }

                for (int i = 0; i < sizePoleX; i++)
                {
                    if (hra->pole[i][yCord] == '.')
                    {
                        hra->pole[i][yCord] = 'S';
                    }
                    else if (hra->pole[i][yCord] == 'S')
                    {
                        hra->pole[i][yCord] = '.';
                    }
                }

                for (int i = 0; i < sizePoleY; i++)
                {
                    if (hra->pole[xCord][i] == '.')
                    {
                        hra->pole[xCord][i] = 'S';
                    }
                    else if (hra->pole[xCord][i] == 'S')
                    {
                        hra->pole[xCord][i] = '.';
                    }
                }
                // reverse the selected point
                if (hra->pole[xCord][yCord] == '.')
                {
                    hra->pole[xCord][yCord] = 'S';
                }
                else if (hra->pole[xCord][yCord] == 'S')
                {
                    hra->pole[xCord][yCord] = '.';
                }

                hra->pocetTahu++;
                sem_post(&hra->zamekMist);
                print_scrabble(clientSocket, hra->pole);

                // Choose the next player under the lock so slot occupancy can't change meanwhile.
                sem_wait(&hra->zamekMist);
                predejTah(hra, misto, n);
                sem_post(&hra->zamekMist);
                i++;
            }

            // After releasing the slot, pass the turn only if it belonged to this player.
            sem_wait(&hra->zamekMist);
            hra->hraci[misto] = 0;
            if (mamTah || sem_trywait(&hra->tahy[misto]) == 0)
            {
                predejTah(hra, misto, n);
            }
            sem_post(&hra->zamekMist);

            close(clientSocket);

            
            return 0;
            
        }
        fclose(soubor);
        close(clientSocket);
    }
}
