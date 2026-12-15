#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

void modeToString(mode_t mode, char permissions[10])
{
    permissions[0] = (mode & S_IRUSR) ? 'r' : '-';
    permissions[1] = (mode & S_IWUSR) ? 'w' : '-';
    permissions[2] = (mode & S_IXUSR) ? 'x' : '-';

    permissions[3] = (mode & S_IRGRP) ? 'r' : '-';
    permissions[4] = (mode & S_IWGRP) ? 'w' : '-';
    permissions[5] = (mode & S_IXGRP) ? 'x' : '-';

    permissions[6] = (mode & S_IROTH) ? 'r' : '-';
    permissions[7] = (mode & S_IWOTH) ? 'w' : '-';
    permissions[8] = (mode & S_IXOTH) ? 'x' : '-';
    permissions[9] = '\0';
}

off_t copyData(int sourceFile, int destFile)
{
    char buffer[4096];
    off_t copied = 0;

    while (1)
    {
        ssize_t bytesRead = read(sourceFile, buffer, sizeof(buffer));
        if (bytesRead == -1)
        {
            perror("read");
            return -1;
        }
        if (bytesRead == 0)
        {
            break;
        }

        ssize_t written = 0;
        while (written < bytesRead)
        {
            ssize_t bytesWritten = write(destFile, buffer + written, bytesRead - written);
            if (bytesWritten <= 0)
            {
                perror("write");
                return -1;
            }
            written += bytesWritten;
        }
        copied += bytesRead;
    }

    return copied;
}

int main(int argc, char *argv[])
{
    int firstFile = 1;
    int PFlag = 0;

    if (argc > 1 && strcmp(argv[1], "-p") == 0)
    {
        PFlag = 1;
        firstFile = 2;
    }

    if (argc != firstFile + 2)
    {
        fprintf(stderr, "Pouziti: %s [-p] SOURCE DEST\n", argv[0]);
        return 1;
    }

    const char *source = argv[firstFile];
    const char *dest = argv[firstFile + 1];
    struct stat info;

    if (stat(source, &info) == -1)
    {
        perror("stat");
        return 1;
    }
    if (!S_ISREG(info.st_mode))
    {
        fprintf(stderr, "Zdroj neni bezny soubor\n");
        return 1;
    }

    printf("Source: %s\n", source);
    printf("Size: %lld\n", (long long)info.st_size);
    printf("Inode: %llu\n", (unsigned long long)info.st_ino);
    char permissions[10];
    modeToString(info.st_mode, permissions);
    printf("Permissions: %s\n", permissions);

    int sourceFile = open(source, O_RDONLY);
    if (sourceFile == -1)
    {
        perror("open source");
        return 1;
    }
    int destFile = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (destFile == -1)
    {
        perror("open dest");
        close(sourceFile);
        return 1;
    }

    ino_t lastInode = info.st_ino;
    mode_t lastMode = info.st_mode & 0777;
    if (PFlag)
    {
        fchmod(destFile, lastMode);
    }

    off_t lastSize = copyData(sourceFile, destFile);
    if (lastSize == -1)
    {
        close(sourceFile);
        close(destFile);
        return 1;
    }
    printf("Initial copy: %lld bytes\n", (long long)lastSize);
    fflush(stdout);

    while (1)
    {
        
        if (stat(source, &info) == -1)
        {
            if (errno == ENOENT)
            {
                printf("Source file disappeared\n");
            }
            else
            {
                perror("stat");
            }
            break;
        }
        if (!S_ISREG(info.st_mode))
        {
            fprintf(stderr, "Zdroj neni bezny soubor\n");
            break;
        }

        int replaced = 0;
        if (info.st_ino != lastInode)
        {
            replaced = 1;
            printf("Source replaced: inode %llu -> %llu\n", (unsigned long long)lastInode, (unsigned long long)info.st_ino);
            close(sourceFile);
            sourceFile = open(source, O_RDONLY);
            if (sourceFile == -1)
            {
                perror("open source");
                break;
            }
            lastInode = info.st_ino;
        }

        mode_t currentMode = info.st_mode & 0777;
        if (PFlag && currentMode != lastMode)
        {
            char oldPermissions[10];
            char newPermissions[10];
            modeToString(lastMode, oldPermissions);
            modeToString(currentMode, newPermissions);
            fchmod(destFile, currentMode);
            printf("Permissions changed: %s -> %s\n", oldPermissions, newPermissions);
        }
        lastMode = currentMode;

        if (replaced || info.st_size < lastSize)
        {
            if (replaced == 0)
            {
                printf("Source truncated: %lld -> %lld bytes\n", (long long)lastSize, (long long)info.st_size);
            }
            ftruncate(destFile, 0);
            lseek(sourceFile, 0, SEEK_SET);
            lseek(destFile, 0, SEEK_SET);
            lastSize = copyData(sourceFile, destFile);
            if (lastSize == -1)
            {
                break;
            }
        }
        else if (info.st_size > lastSize)
        {
            off_t added = copyData(sourceFile, destFile);
            if (added == -1)
            {
                break;
            }
            lastSize += added;
            printf("+%lld bytes\n", (long long)added);
        }
        fflush(stdout);
        sleep(1);
    }

    close(sourceFile);
    close(destFile);
    return 0;
}
