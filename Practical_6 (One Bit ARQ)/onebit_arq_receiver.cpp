#include <winsock2.h>
#include <stdio.h>
#include <string.h>

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int dropFrame, dropAck;
    printf("Which frame number should be LOST once (0 for none): ");
    scanf("%d", &dropFrame);
    printf("Which frame's ACK should be LOST once (0 for none): ");
    scanf("%d", &dropAck);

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

    int expected = 0;
    int accepted = 0;
    int frameDropped = 0;
    int ackDropped = 0;
    char buf[100];
    char ack[10];

    while (1) {
        int r = recv(c, buf, 99, 0);
        if (r <= 0) {
            break;
        }
        buf[r] = '\0';

        int seq = buf[0] - '0';
        int current = accepted + 1;

        printf("Received frame: %s  (seq bit %d, expecting %d)\n", buf, seq, expected);

        if (seq == expected) {
            if (current == dropFrame && frameDropped == 0) {
                frameDropped = 1;
                printf("Frame %d LOST (simulated). No ACK sent.\n\n", current);
                continue;
            }

            printf("Frame accepted. Data = %s\n", buf + 2);
            accepted++;
            expected = 1 - expected;

            if (current == dropAck && ackDropped == 0) {
                ackDropped = 1;
                printf("ACK for frame %d LOST (simulated). ACK not sent.\n\n", current);
                continue;
            }
        } else {
            printf("Duplicate frame (already received). Discarded, ACK sent again.\n");
        }

        sprintf(ack, "ACK%d", seq);
        send(c, ack, strlen(ack), 0);
        printf("Sent %s\n\n", ack);
    }

    printf("Sender closed connection. Total frames accepted: %d\n", accepted);
    closesocket(c);
    closesocket(s);
    WSACleanup();
    return 0;
}
