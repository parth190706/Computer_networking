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

    int dropFrame, win;
    printf("Window size (same as sender): ");
    scanf("%d", &win);
    printf("Which frame number should be LOST once (0 for none): ");
    scanf("%d", &dropFrame);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    listen(s, 1);
    printf("\nReceiver waiting on port 5000...\n");

    SOCKET c = accept(s, NULL, NULL);
    printf("Sender connected.\n\n");

    int got[1005] = {0};
    int rbase = 1;
    int dropped = 0;
    char buf[20];
    char ack[20];

    while (readExact(c, buf, 8)) {
        buf[8] = '\0';
        int no = atoi(buf + 5);

        printf("Received %s (receiver window: %d to %d)\n", buf, rbase, rbase + win - 1);

        if (no == dropFrame && dropped == 0) {
            dropped = 1;
            printf("Frame %d LOST (simulated). Nothing sent back.\n\n", no);
            continue;
        }

        if (no >= rbase && no < rbase + win) {
            if (got[no] == 0) {
                got[no] = 1;
                if (no == rbase) {
                    printf("Frame %d is the expected one. Accepted.\n", no);
                } else {
                    printf("Frame %d is out of order. Stored in buffer.\n", no);
                }
            } else {
                printf("Frame %d is a duplicate. Ignored.\n", no);
            }

            sprintf(ack, "ACK%03d", no);
            send(c, ack, 6, 0);
            printf("Sent %s\n", ack);

            while (got[rbase] == 1) {
                printf("Delivered frame %d to upper layer in order.\n", rbase);
                rbase++;
            }
            printf("\n");
        } else if (no < rbase) {
            printf("Frame %d was already delivered. ACK sent again.\n", no);
            sprintf(ack, "ACK%03d", no);
            send(c, ack, 6, 0);
            printf("Sent %s\n\n", ack);
        } else {
            printf("Frame %d is outside the receiver window. Discarded.\n\n", no);
        }
    }

    printf("Sender closed connection. Frames delivered in order: %d\n", rbase - 1);
    closesocket(c);
    closesocket(s);
    WSACleanup();
    return 0;
}
