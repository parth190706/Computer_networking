#include <winsock2.h>
#include <stdio.h>
#include <string.h>

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    char ip[50];
    int n;
    printf("Enter receiver IP (127.0.0.1 for same PC): ");
    scanf("%s", ip);
    printf("How many frames to send: ");
    scanf("%d", &n);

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

    int seq = 0;
    char frame[100];
    char buf[100];

    for (int i = 1; i <= n; i++) {
        sprintf(frame, "%d:DATA%d", seq, i);

        while (1) {
            send(s, frame, strlen(frame), 0);
            printf("Sent frame %d with seq bit %d  -> %s\n", i, seq, frame);
            printf("Waiting for ACK%d (timer 3 sec)...\n", seq);

            int r = recv(s, buf, 99, 0);

            if (r <= 0) {
                printf("TIMEOUT! No ACK received. Retransmitting frame %d\n\n", i);
                continue;
            }

            buf[r] = '\0';
            int ackSeq = buf[3] - '0';

            if (ackSeq == seq) {
                printf("Received %s -> correct ACK. Frame %d delivered.\n\n", buf, i);
                break;
            } else {
                printf("Received %s -> wrong ACK, ignored. Retransmitting frame %d\n\n", buf, i);
            }
        }

        seq = 1 - seq;
    }

    printf("All %d frames sent successfully.\n", n);
    closesocket(s);
    WSACleanup();
    return 0;
}
