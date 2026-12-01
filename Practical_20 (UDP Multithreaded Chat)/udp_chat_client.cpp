#include <winsock2.h>
#include <stdio.h>
#include <string.h>

#define LEN 100

SOCKET s;
int quitting = 0;

void removeNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

DWORD WINAPI receiver(LPVOID param) {
    char msg[LEN];
    while (quitting == 0) {
        memset(msg, 0, LEN);
        int r = recvfrom(s, msg, LEN, 0, NULL, NULL);
        if (r <= 0) {
            Sleep(100);
            continue;
        }
        msg[LEN - 1] = '\0';
        printf("\n%s\n", msg);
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

    s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    char msg[LEN];
    memset(msg, 0, LEN);
    msg[0] = 'J';
    strcpy(msg + 1, name);
    sendto(s, msg, LEN, 0, (struct sockaddr *)&addr, sizeof(addr));

    CloseHandle(CreateThread(NULL, 0, receiver, NULL, 0, NULL));
    printf("Joined. Type your messages and press Enter. Type bye to leave.\n\n");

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
        if (strcmp(text, "bye") == 0) {
            msg[0] = 'L';
            sendto(s, msg, LEN, 0, (struct sockaddr *)&addr, sizeof(addr));
            break;
        }
        msg[0] = 'M';
        strcpy(msg + 1, text);
        sendto(s, msg, LEN, 0, (struct sockaddr *)&addr, sizeof(addr));
    }

    quitting = 1;
    closesocket(s);
    WSACleanup();
    printf("You left the chat.\n");
    return 0;
}
