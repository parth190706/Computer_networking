#include <winsock2.h>
#include <stdio.h>
#include <string.h>

#define MSG 30

int readExact(SOCKET s, char *buf, int len) {
    int got = 0;
    while (got < len) {
        int r = recv(s, buf + got, len - got, 0);
        if (r <= 0) {
            return 0;
        }
        got = got + r;
    }
    return 1;
}

void sendFile(SOCKET s, char code, const char *type) {
    char path[200];
    printf("Enter %s file name (example song.mp3): ", type);
    scanf("%s", path);

    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        printf("File not found.\n");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *name = strrchr(path, '\\');
    if (name == NULL) {
        name = path;
    } else {
        name = name + 1;
    }

    char header[100];
    char sizeStr[20];
    memset(header, 0, 100);
    memset(sizeStr, 0, 20);
    strcpy(header, name);
    sprintf(sizeStr, "%ld", size);

    send(s, &code, 1, 0);
    send(s, header, 100, 0);
    send(s, sizeStr, 20, 0);

    char buf[4096];
    long sent = 0;
    int r;
    while ((r = fread(buf, 1, 4096, fp)) > 0) {
        send(s, buf, r, 0);
        sent = sent + r;
    }
    fclose(fp);
    printf("[%s] Sent %s (%ld bytes)\n", type, name, sent);

    char reply[MSG + 1];
    readExact(s, reply, MSG);
    reply[MSG] = '\0';
    printf("[%s] Server says: %s\n", type, reply);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    char ip[50];
    printf("Enter server IP (127.0.0.1 for same PC): ");
    scanf("%s", ip);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("Connect failed. Start the server first.\n");
        return 1;
    }
    printf("Connected to server.\n");

    int choice;
    char ch;

    do {
        printf("\n1. Send Audio File\n2. Send Video File\n3. Exit\nEnter choice: ");
        scanf("%d", &choice);

        switch (choice) {
        case 1:
            sendFile(s, '1', "audio");
            break;
        case 2:
            sendFile(s, '2', "video");
            break;
        case 3:
            ch = '3';
            send(s, &ch, 1, 0);
            printf("Exiting.\n");
            break;
        default:
            printf("Wrong choice. Enter 1, 2 or 3.\n");
            break;
        }
    } while (choice != 3);

    closesocket(s);
    WSACleanup();
    return 0;
}
