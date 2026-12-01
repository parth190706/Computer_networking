#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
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

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    listen(s, 1);
    printf("Server waiting on port 5000...\n");

    SOCKET c = accept(s, NULL, NULL);
    printf("Client connected.\n\n");

    char choice;
    int running = 1;

    while (running && readExact(c, &choice, 1)) {
        switch (choice) {
        case '1': {
            char msg[MSG + 1];
            readExact(c, msg, MSG);
            msg[MSG] = '\0';
            printf("[Hello] Message from client: %s\n", msg);

            char reply[MSG];
            memset(reply, 0, MSG);
            strcpy(reply, "Hello from server");
            send(c, reply, MSG, 0);
            printf("[Hello] Message sent to client: %s\n\n", reply);
            break;
        }
        case '2': {
            char name[100];
            char sizeStr[20];
            readExact(c, name, 100);
            readExact(c, sizeStr, 20);
            name[99] = '\0';
            sizeStr[19] = '\0';
            long size = atol(sizeStr);
            printf("[File] Receiving %s (%ld bytes)\n", name, size);

            char saveName[200];
            sprintf(saveName, "received_%s", name);
            FILE *fp = fopen(saveName, "wb");
            if (fp == NULL) {
                printf("[File] Could not create file.\n");
                running = 0;
                break;
            }

            char buf[1024];
            long remaining = size;
            while (remaining > 0) {
                int want = 1024;
                if (remaining < 1024) {
                    want = (int)remaining;
                }
                int r = recv(c, buf, want, 0);
                if (r <= 0) {
                    break;
                }
                fwrite(buf, 1, r, fp);
                remaining = remaining - r;
            }
            fclose(fp);
            printf("[File] Saved as %s (%ld bytes received)\n\n", saveName, size - remaining);

            char reply[MSG];
            memset(reply, 0, MSG);
            strcpy(reply, "File received successfully");
            send(c, reply, MSG, 0);
            break;
        }
        case '3':
            printf("Client chose Exit. Closing server.\n");
            running = 0;
            break;
        default:
            printf("Unknown choice received.\n");
            break;
        }
    }

    closesocket(c);
    closesocket(s);
    WSACleanup();
    return 0;
}
