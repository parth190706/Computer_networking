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
    printf("How many frames to send: ");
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

    DWORD timeout = 3000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));

    int base = 1;
    int next = 1;
    char frame[20];
    char ack[20];

    while (base <= n) {
        while (next < base + win && next <= n) {
            sprintf(frame, "FRAME%03d", next);
            send(s, frame, 8, 0);
            printf("Sent frame %d   [window: %d to %d]\n", next, base, base + win - 1);
            next++;
        }

        if (readExact(s, ack, 6)) {
            ack[6] = '\0';
            int ackNo = atoi(ack + 3);
            if (ackNo >= base) {
                printf("Received %s -> frames up to %d are acknowledged. Window slides.\n", ack, ackNo);
                base = ackNo + 1;
            } else {
                printf("Received %s -> old ACK, ignored.\n", ack);
            }
        } else {
            printf("\nTIMEOUT! Go back to frame %d and resend all frames from %d to %d\n\n", base, base, next - 1);
            next = base;
        }
    }

    printf("\nAll %d frames sent and acknowledged.\n", n);
    closesocket(s);
    WSACleanup();
    return 0;
}
