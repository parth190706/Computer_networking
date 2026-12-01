#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    printf("UDP receiver waiting on port 5000...\n\n");

    struct sockaddr_in from;
    int fromLen;
    char pkt[2000];
    char ack[20];
    char type[20];
    char saveName[200];
    FILE *fp = NULL;
    long size = 0;
    long written = 0;
    int expected = 1;
    int running = 1;

    while (running) {
        fromLen = sizeof(from);
        int r = recvfrom(s, pkt, 2000, 0, (struct sockaddr *)&from, &fromLen);
        if (r <= 0) {
            continue;
        }

        if (pkt[0] == 'H') {
            char name[100];
            char sizeStr[20];
            memcpy(name, pkt + 2, 100);
            memcpy(sizeStr, pkt + 102, 20);
            name[99] = '\0';
            sizeStr[19] = '\0';
            size = atol(sizeStr);

            switch (pkt[1]) {
            case '1':
                strcpy(type, "script");
                break;
            case '2':
                strcpy(type, "text");
                break;
            case '3':
                strcpy(type, "audio");
                break;
            case '4':
                strcpy(type, "video");
                break;
            default:
                strcpy(type, "file");
                break;
            }

            if (fp != NULL) {
                fclose(fp);
            }
            sprintf(saveName, "received_%s_%s", type, name);
            fp = fopen(saveName, "wb");
            written = 0;
            expected = 1;
            printf("[%s] Receiving %s (%ld bytes)\n", type, name, size);

            if (size == 0) {
                fclose(fp);
                fp = NULL;
                printf("[%s] Saved as %s (0 bytes)\n\n", type, saveName);
            }

            sprintf(ack, "ACK%08d", 0);
            sendto(s, ack, 11, 0, (struct sockaddr *)&from, fromLen);
        } else if (pkt[0] == 'D') {
            char numStr[9];
            memcpy(numStr, pkt + 1, 8);
            numStr[8] = '\0';
            int seq = atoi(numStr);

            if (seq < expected || (seq == expected && fp != NULL)) {
                if (seq == expected) {
                    int len = r - 9;
                    fwrite(pkt + 9, 1, len, fp);
                    written = written + len;
                    expected++;
                    if (seq % 100 == 0) {
                        printf("[%s] Received packet %d (%ld bytes so far)\n", type, seq, written);
                    }
                    if (written >= size) {
                        fclose(fp);
                        fp = NULL;
                        printf("[%s] Saved as %s (%ld bytes, %d packets)\n\n", type, saveName, written, seq);
                    }
                } else {
                    printf("[%s] Duplicate packet %d ignored, ACK sent again\n", type, seq);
                }
                sprintf(ack, "ACK%08d", seq);
                sendto(s, ack, 11, 0, (struct sockaddr *)&from, fromLen);
            }
        } else if (pkt[0] == 'X') {
            sprintf(ack, "ACK%08d", 0);
            sendto(s, ack, 11, 0, (struct sockaddr *)&from, fromLen);
            printf("Sender chose Exit. Closing receiver.\n");
            running = 0;
        }
    }

    if (fp != NULL) {
        fclose(fp);
    }
    closesocket(s);
    WSACleanup();
    return 0;
}
