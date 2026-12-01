#include <winsock2.h>
#include <stdio.h>
#include <string.h>

#define MAXC 10
#define LEN 100

SOCKET s;
struct sockaddr_in clientAddr[MAXC];
char clientName[MAXC][21];
int active[MAXC];
CRITICAL_SECTION lockObj;

void removeNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

void broadcast(char *msg, int skip) {
    EnterCriticalSection(&lockObj);
    for (int i = 0; i < MAXC; i++) {
        if (active[i] == 1 && i != skip) {
            sendto(s, msg, LEN, 0, (struct sockaddr *)&clientAddr[i], sizeof(clientAddr[i]));
        }
    }
    LeaveCriticalSection(&lockObj);
}

int findClient(struct sockaddr_in *a) {
    for (int i = 0; i < MAXC; i++) {
        if (active[i] == 1 && clientAddr[i].sin_addr.s_addr == a->sin_addr.s_addr && clientAddr[i].sin_port == a->sin_port) {
            return i;
        }
    }
    return -1;
}

DWORD WINAPI receiveLoop(LPVOID param) {
    char pkt[LEN];
    char out[LEN];
    struct sockaddr_in from;
    int fromLen;

    while (1) {
        memset(pkt, 0, LEN);
        fromLen = sizeof(from);
        int r = recvfrom(s, pkt, LEN, 0, (struct sockaddr *)&from, &fromLen);
        if (r <= 0) {
            continue;
        }
        pkt[LEN - 1] = '\0';

        if (pkt[0] == 'J') {
            if (findClient(&from) != -1) {
                continue;
            }

            int slot = -1;
            EnterCriticalSection(&lockObj);
            for (int i = 0; i < MAXC; i++) {
                if (active[i] == 0) {
                    slot = i;
                    clientAddr[i] = from;
                    strncpy(clientName[i], pkt + 1, 20);
                    clientName[i][20] = '\0';
                    active[i] = 1;
                    break;
                }
            }
            LeaveCriticalSection(&lockObj);

            if (slot == -1) {
                memset(out, 0, LEN);
                strcpy(out, "Chat is full. Try later.");
                sendto(s, out, LEN, 0, (struct sockaddr *)&from, fromLen);
            } else {
                memset(out, 0, LEN);
                sprintf(out, "%s joined the chat", clientName[slot]);
                printf("%s\n", out);
                broadcast(out, slot);
            }
        } else if (pkt[0] == 'M') {
            int idx = findClient(&from);
            if (idx == -1) {
                memset(out, 0, LEN);
                strcpy(out, "You are not in the chat. Restart the client.");
                sendto(s, out, LEN, 0, (struct sockaddr *)&from, fromLen);
            } else {
                memset(out, 0, LEN);
                sprintf(out, "%s: %s", clientName[idx], pkt + 1);
                printf("%s\n", out);
                broadcast(out, idx);
            }
        } else if (pkt[0] == 'L') {
            int idx = findClient(&from);
            if (idx != -1) {
                memset(out, 0, LEN);
                sprintf(out, "%s left the chat", clientName[idx]);
                printf("%s\n", out);

                EnterCriticalSection(&lockObj);
                active[idx] = 0;
                LeaveCriticalSection(&lockObj);

                broadcast(out, -1);
            }
        }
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

    s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    printf("UDP chat server running on port 5000.\n");
    printf("Type a message and press Enter to send it to all clients. Press Ctrl+C to stop.\n\n");

    CloseHandle(CreateThread(NULL, 0, receiveLoop, NULL, 0, NULL));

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

    closesocket(s);
    WSACleanup();
    return 0;
}
