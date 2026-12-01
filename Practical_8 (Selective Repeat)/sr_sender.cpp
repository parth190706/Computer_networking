#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    int n, win;
    printf("Enter receiver IP (127.0.0.1 for same PC): ");
    scanf("%s", ip);
    printf("How many frames to send (max 999): ");
    scanf("%d", &n);
    printf("Window size: ");
    scanf("%d", &win);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("Connect failed. Start the receiver first.\n");
        return 1;
    }
    printf("Connected to receiver.\n\n");

    DWORD wait = 500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&wait, sizeof(wait));

    int acked[1005] = {0};
    DWORD sentTime[1005] = {0};
    int base = 1;
    int next = 1;
    char frame[20];
    char ack[20];

    while (base <= n) {
        while (next < base + win && next <= n) {
            sprintf(frame, "FRAME%03d", next);
            send(s, frame, 8, 0);
            sentTime[next] = GetTickCount();
            printf("Sent frame %d   [window: %d to %d]\n", next, base, base + win - 1);
            next++;
        }

        if (readExact(s, ack, 6)) {
            ack[6] = '\0';
            int no = atoi(ack + 3);
            if (no >= 1 && no <= n) {
                if (acked[no] == 0) {
                    acked[no] = 1;
                    printf("Received %s -> frame %d acknowledged.\n", ack, no);
                } else {
                    printf("Received %s -> already acknowledged, ignored.\n", ack);
                }
            }
            while (base <= n && acked[base] == 1) {
                base++;
                printf("Window slides. New base = %d\n", base);
            }
        }

        DWORD now = GetTickCount();
        for (int i = base; i < next; i++) {
            if (acked[i] == 0 && now - sentTime[i] >= 3000) {
                printf("\nTIMEOUT for frame %d! Resending ONLY frame %d\n\n", i, i);
                sprintf(frame, "FRAME%03d", i);
                send(s, frame, 8, 0);
                sentTime[i] = GetTickCount();
            }
        }
    }

    printf("\nAll %d frames sent and acknowledged.\n", n);
    closesocket(s);
    WSACleanup();
    return 0;
}
