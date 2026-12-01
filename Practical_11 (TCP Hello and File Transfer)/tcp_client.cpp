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
        printf("\n1. Say Hello\n2. File Transfer\n3. Exit\nEnter choice: ");
        scanf("%d", &choice);

        switch (choice) {
        case 1: {
            ch = '1';
            send(s, &ch, 1, 0);

            char msg[MSG];
            memset(msg, 0, MSG);
            strcpy(msg, "Hello from client");
            send(s, msg, MSG, 0);
            printf("[Hello] Message sent to server: %s\n", msg);

            char reply[MSG + 1];
            readExact(s, reply, MSG);
            reply[MSG] = '\0';
            printf("[Hello] Message from server: %s\n", reply);
            break;
        }
        case 2: {
            char path[200];
            printf("Enter file name to send (example test.txt): ");
            scanf("%s", path);

            FILE *fp = fopen(path, "rb");
            if (fp == NULL) {
                printf("File not found.\n");
                break;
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

            ch = '2';
            send(s, &ch, 1, 0);
            send(s, header, 100, 0);
            send(s, sizeStr, 20, 0);

            char buf[1024];
            int r;
            while ((r = fread(buf, 1, 1024, fp)) > 0) {
                send(s, buf, r, 0);
            }
            fclose(fp);
            printf("[File] Sent %s (%ld bytes)\n", name, size);

            char reply[MSG + 1];
            readExact(s, reply, MSG);
            reply[MSG] = '\0';
            printf("[File] Server says: %s\n", reply);
            break;
        }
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
