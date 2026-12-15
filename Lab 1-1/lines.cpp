#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>

using namespace std;

int main(int argc, char const *argv[])
{

    if (argc != 2 || atoi(argv[1]) <= 0)
    {

        fprintf(stderr, "Error: invalid argument\n");
        return 1;
    }

    vector<string> radky;

    int N = atoi(argv[1]);

    if (strcmp(argv[0] + 2, "head") == 0)
    {
        char *radek = NULL;
        size_t velikost = 0;

        while (getline(&radek, &velikost, stdin) != -1)
        {
            radky.push_back(radek);
        }

        free(radek);

        int pocet = N;

        if ((int)radky.size() < N)
        {
            pocet = radky.size();
        }

        for (int i = 0; i < pocet; i++)
        {
            printf("%s", radky[i].c_str());
        }
    }

    else if (strcmp(argv[0] + 2, "tail") == 0)
    {
        printf("tail\n");

        char *radek = NULL;
        size_t velikost = 0;

        while (getline(&radek, &velikost, stdin) != -1)
        {
            radky.push_back(radek);
        }

        free(radek);

        int pocet = radky.size();

        int zacatek = pocet - N;

        if (zacatek < 0)
        {
            zacatek = 0;
        }

        for (int i = zacatek; i < pocet; i++)
        {
            printf("%s", radky[i].c_str());
        }
    }

    else
    {
        fprintf(stderr, "ERROR: invalid program name\n");
        return 1;
    }
    return 0;
}
