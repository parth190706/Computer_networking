#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LEN 100

SOCKET s;
int quitting = 0;

int readExact(SOCKET sock, char *buf, int len) {
    int got = 0;
    while (got < len) {
        int r = recv(sock, buf + got, len - got, 0);
        if (r <= 0) {
            return 0;
        }
        got = got + r;
    }
    return 1;
}

void removeNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

DWORD WINAPI receiver(LPVOID param) {
    char msg[LEN];
    while (readExact(s, msg, LEN)) {
        msg[LEN - 1] = '\0';
        printf("\n%s\n", msg);
    }
    if (quitting == 0) {
        printf("\nDisconnected from server.\n");
        exit(0);
    }
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    char ip[50];
    char name[21];
    printf("Enter server IP (127.0.0.1 for same PC): ");
    fgets(ip, 50, stdin);
    removeNewline(ip);
    printf("Enter your name: ");
    fgets(name, 21, stdin);
    removeNewline(name);

    s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("Connect failed. Start the server first.\n");
        return 1;
    }
    printf("Connected. Type your messages and press Enter. Type bye to leave.\n\n");

    char msg[LEN];
    memset(msg, 0, LEN);
    strcpy(msg, name);
    send(s, msg, LEN, 0);

    CloseHandle(CreateThread(NULL, 0, receiver, NULL, 0, NULL));

    char text[70];
    while (1) {
        printf("You: ");
        if (fgets(text, 70, stdin) == NULL) {
            break;
        }
        removeNewline(text);
        if (strlen(text) == 0) {
            continue;
        }

        memset(msg, 0, LEN);
        strcpy(msg, text);
        send(s, msg, LEN, 0);

        if (strcmp(text, "bye") == 0) {
            break;
        }
    }

    quitting = 1;
    closesocket(s);
    WSACleanup();
    printf("You left the chat.\n");
    return 0;
}
