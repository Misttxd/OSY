//nefunkcni
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <ctype.h>

#include <string.h>

#include <string.h>
#include <vector>
#include <string>

typedef struct {
    int id;
    char name[64];
    int length;
    int matches[3];
} record_t;

int main(void)
{
    // [0] = cteni (read), [1] = zapis (write). Vytvorit pred fork().
    int roura[2];

    if (pipe(roura) == -1) //error
    {
        perror("pipe");
        return 1;
    }

    int roura2[2];

    if (pipe(roura2) == -1)
    {
        perror("pipe");
        close(roura[0]);
        close(roura[1]);
        return 1;
    }    

    int roura3[2];

    if (pipe(roura3) == -1)
    {
        perror("pipe");
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        return 1;
    }

    printf("[rodic] Spoustim potomka 1\n");
    fflush(stdout);
    // fork: potomek dostane 0, rodic PID potomka; oba pokracuji zde.
    pid_t pid = fork();


    std::vector<int> ids;
    std::vector<std::string> jmenas;
    std::vector<int> lenghts;
    std::vector<std::vector<int>> matches;

    if (pid == -1) //error
    {
        perror("fork");
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);
        return 1;
    }

    if (pid == 0) //potomek
    {
        // Potomek 1 cte z prvni roury a zapisuje do druhe.
        close(roura[1]);
        close(roura2[0]);
        close(roura3[0]);
        close(roura3[1]);

        char znak;
        char radek[128];
        int delka = 0;
        ssize_t pocet;

        int poradi = 1;

        // read: > 0 data, 0 konec vstupu, -1 chyba; prazdna otevrena roura ceka.
        while ((pocet = read(roura[0], &znak, 1)) > 0)
        {
            if (znak == '\n')
            {
                // LF ukoncuje radek; nulovy znak ukoncuje retezec pro %s.
                radek[delka] = '\0';

                printf("[potomek1] Prijal: \"%s\"\n", radek);

                for (int index = 0; index < delka; index++)
                {
                    radek[index] = tolower((unsigned char)radek[index]);
                }

                // snprintf sklada cislo a jmeno do pole, nikoli na obrazovku.
                char vystup[160];
                int pocetZnaku = snprintf(vystup, sizeof(vystup), "%d. %s\n", poradi, radek);

                if (pocetZnaku < 0 || pocetZnaku >= (int)sizeof(vystup))
                {
                    fprintf(stderr, "Nepodarilo se sestavit vystup\n");
                    return 1;
                }

                printf("[potomek1] Posilam: \"%d. %s\"\n", poradi, radek);

                if (write(roura2[1], vystup, pocetZnaku) != pocetZnaku)
                {
                    fprintf(stderr, "Nepodarilo se odeslat cely radek\n");
                    return 1;
                }

                poradi++;
                // Dalsi radek prepisuje pole zase od zacatku.
                delka = 0;
            }
            else
            {
                if (delka >= 127)
                {
                    fprintf(stderr, "Prilis dlouhy radek\n");
                    close(roura[0]);
                    return 1;
                }

                radek[delka] = znak;
                delka++;
            }
        }

        if (pocet == -1)
        {
            perror("read");
            close(roura[0]);
            return 1;
        }

        printf("[potomek] Uz neprijdou dalsi data\n");
        close(roura[0]);
        close(roura2[1]);
        return 0;
    }

    // Sem dojde pouze rodic, prvni potomek uz skoncil svou vetev.
    printf("[rodic] Spoustim potomka 2\n");
    fflush(stdout);
    pid_t pid2 = fork();

    if (pid2 == -1)
    {
        perror("fork");
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);
        wait(NULL);
        return 1;
    }

    if (pid2 == 0) // Potomek 2.
    {
        // Cte z druhe roury a zapisuje do treti.
        close(roura[0]);
        close(roura[1]);
        close(roura2[1]);
        close(roura3[0]);

        char znak;
        char radek[160];
        int delka = 0;
        ssize_t pocet;

        // read: > 0 data, 0 konec vstupu, -1 chyba; prazdna otevrena roura ceka.
        while ((pocet = read(roura2[0], &znak, 1)) > 0)
        {
            if (znak == '\n')
            {
                // LF ukoncuje radek; nulovy znak ukoncuje retezec pro %s.
                radek[delka] = '\0';
                printf("[potomek2] Prijal: \"%s\"\n", radek);

                // Najdeme mezeru za cislem; jmeno++ pak ukaze na samotne jmeno.
                char *jmeno = strchr(radek, ' ');

                if (jmeno == NULL)
                {
                    fprintf(stderr, "Radek nema ocekavany format\n");
                    close(roura2[0]);
                    return 1;
                }

                jmeno++;
                int delkaJmena = (int)strlen(jmeno);

                char vystup[192];
                int pocetZnaku = snprintf(vystup, sizeof(vystup), "%s (%d)\n", radek, delkaJmena);

                if (pocetZnaku < 0 || pocetZnaku >= (int)sizeof(vystup))
                {
                    fprintf(stderr, "Nepodarilo se sestavit vystup\n");
                    return 1;
                }

                printf("[potomek2] Posilam: \"%s (%d)\"\n", radek, delkaJmena);

                if (write(roura3[1], vystup, pocetZnaku) != pocetZnaku)
                {
                    fprintf(stderr, "Nepodarilo se odeslat cely radek\n");
                    return 1;
                }
                // Dalsi radek prepisuje pole zase od zacatku.
                delka = 0;
            }
            else
            {
                if (delka >= (int)sizeof(radek) - 1)
                {
                    fprintf(stderr, "Prilis dlouhy radek\n");
                    close(roura2[0]);
                    return 1;
                }

                radek[delka] = znak;
                delka++;
            }
        }

        if (pocet == -1)
        {
            perror("read");
            close(roura2[0]);
            return 1;
        }

        close(roura2[0]);
        close(roura3[1]);
        return 0;
    }

    // Tretiho potomka opet vytvari pouze rodic.
    printf("[rodic] Spoustim potomka 3\n");
    fflush(stdout);
    pid_t pid3 = fork();

    if (pid3 == -1)
    {
        perror("fork");
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);
        wait(NULL);
        wait(NULL);
        return 1;
    }

    if (pid3 == 0) // Potomek 3.
    {
        // Pouziva pouze cteci konec treti roury.
        close(roura[0]);
        close(roura[1]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[1]);

        char znak;
        char radek[192];
        int delka = 0;
        ssize_t pocet;

        // read: > 0 data, 0 konec vstupu, -1 chyba; prazdna otevrena roura ceka.
        while ((pocet = read(roura3[0], &znak, 1)) > 0)
        {
            if (znak == '\n')
            {
                // LF ukoncuje radek; nulovy znak ukoncuje retezec pro %s.
                radek[delka] = '\0';
                printf("[potomek3] Prijal: \"%s\"\n", radek);

                // 1 = dalsi znak zacina slovo, 0 = jsme uvnitr slova.
                int zacatekSlova = 1;

                for (int index = 0; index < delka; index++)
                {
                    if (isspace((unsigned char)radek[index]) != 0)
                    {
                        zacatekSlova = 1;
                    }
                    else
                    {
                        if (zacatekSlova == 1)
                        {
                            radek[index] = toupper((unsigned char)radek[index]);
                        }

                        zacatekSlova = 0;
                    }
                }

                printf("[potomek3] Vystup: \"%s\"\n", radek);
                // Dalsi radek prepisuje pole zase od zacatku.
                delka = 0;
            }
            else
            {
                if (delka >= (int)sizeof(radek) - 1)
                {
                    fprintf(stderr, "Prilis dlouhy radek\n");
                    close(roura3[0]);
                    return 1;
                }

                radek[delka] = znak;
                delka++;
            }
        }

        if (pocet == -1)
        {
            perror("read");
            close(roura3[0]);
            return 1;
        }

        close(roura3[0]);
        return 0;
    }

    if (pid > 0 && pid2 > 0 && pid3 > 0) // Rodic.
    {
        // Rodic pouze zapisuje.
        close(roura[0]);
        close(roura2[0]);
        close(roura2[1]);
        close(roura3[0]);
        close(roura3[1]);

        // Soubor otevirame pouze v rodici; "r" znamena cteni.
        FILE *soubor = fopen("jmena.txt", "r");

        if (soubor == NULL)
        {
            perror("jmena.txt");
            close(roura[1]);
            wait(NULL);
            wait(NULL);
            wait(NULL);
            return 1;
        }

        // 127 znaku jmena, pripadne CR a LF, a ukoncovaci nula.
        char radek[130];
        int chyba = 0;

        while (fgets(radek, sizeof(radek), soubor) != NULL)
        {
            // Odstranime konec radku, aby se nepocital do delky jmena.
            int delka = (int)strcspn(radek, "\r\n");
            radek[delka] = '\0';

            if (delka > 127)
            {
                fprintf(stderr, "Prilis dlouhy radek: maximum je 127 znaku\n");
                chyba = 1;
                break;
            }

            printf("[rodic] Ctu ze souboru: \"%s\"\n", radek);
            fflush(stdout);

            // Kazde jmeno posleme s LF, i kdyz v souboru na konci chybi.
            radek[delka] = '\n';
            int pocetBajtu = delka + 1;

            if (write(roura[1], radek, pocetBajtu) != pocetBajtu)
            {
                fprintf(stderr, "Nepodarilo se odeslat cely radek\n");
                chyba = 1;
                break;
            }
        }

        if (ferror(soubor) != 0)
        {
            perror("Cteni souboru");
            chyba = 1;
        }

        fclose(soubor);

        // Uz nic neposilame: potomci postupne doctou EOF a skonci.
        close(roura[1]);
        // Jedno wait prevezme ukonceni jednoho potomka.
        wait(NULL);
        wait(NULL);
        wait(NULL);

        return chyba;
    }

    return 0;
}
