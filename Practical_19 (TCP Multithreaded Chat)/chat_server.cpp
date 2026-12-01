#include <winsock2.h>
#include <stdio.h>
#include <string.h>

#define MAXC 10
#define LEN 100

SOCKET clients[MAXC];
int active[MAXC];
CRITICAL_SECTION lockObj;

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

void removeNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

void broadcast(char *msg, int skip) {
    EnterCriticalSection(&lockObj);
    for (int i = 0; i < MAXC; i++) {
        if (active[i] == 1 && i != skip) {
            send(clients[i], msg, LEN, 0);
        }
    }
    LeaveCriticalSection(&lockObj);
}

DWORD WINAPI clientThread(LPVOID param) {
    int idx = (int)(size_t)param;
    SOCKET c = clients[idx];
    char name[LEN];
    char msg[LEN];
    char out[LEN];

    if (readExact(c, name, LEN)) {
        name[LEN - 1] = '\0';
        name[20] = '\0';

        memset(out, 0, LEN);
        sprintf(out, "%s joined the chat", name);
        printf("%s\n", out);
        broadcast(out, idx);

        while (readExact(c, msg, LEN)) {
            msg[LEN - 1] = '\0';
            if (strcmp(msg, "bye") == 0) {
                break;
            }
            memset(out, 0, LEN);
            sprintf(out, "%s: %s", name, msg);
            printf("%s\n", out);
            broadcast(out, idx);
        }

        memset(out, 0, LEN);
        sprintf(out, "%s left the chat", name);
        printf("%s\n", out);
        broadcast(out, idx);
    }

    EnterCriticalSection(&lockObj);
    closesocket(c);
    active[idx] = 0;
    LeaveCriticalSection(&lockObj);
    return 0;
}

DWORD WINAPI serverTyping(LPVOID param) {
    char text[80];
    char out[LEN];
    while (fgets(text, 80, stdin) != NULL) {
        removeNewline(text);
        if (strlen(text) == 0) {
            continue;
        }
        memset(out, 0, LEN);
        sprintf(out, "Server: %s", text);
        broadcast(out, -1);
    }
    return 0;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    InitializeCriticalSection(&lockObj);

    for (int i = 0; i < MAXC; i++) {
        active[i] = 0;
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    listen(s, 5);
    printf("Chat server running on port 5000.\n");
    printf("Type a message and press Enter to send it to all clients. Press Ctrl+C to stop.\n\n");

    CloseHandle(CreateThread(NULL, 0, serverTyping, NULL, 0, NULL));

    while (1) {
        SOCKET c = accept(s, NULL, NULL);
        if (c == INVALID_SOCKET) {
            continue;
        }

        int slot = -1;
        EnterCriticalSection(&lockObj);
        for (int i = 0; i < MAXC; i++) {
            if (active[i] == 0) {
                slot = i;
                clients[i] = c;
                active[i] = 1;
                break;
            }
        }
        LeaveCriticalSection(&lockObj);

        if (slot == -1) {
            printf("Chat is full. A client was refused.\n");
            closesocket(c);
        } else {
            CloseHandle(CreateThread(NULL, 0, clientThread, (LPVOID)(size_t)slot, 0, NULL));
        }
    }

    WSACleanup();
    return 0;
}
