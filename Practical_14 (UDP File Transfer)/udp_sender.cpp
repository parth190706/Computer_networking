#include <winsock2.h>
#include <stdio.h>
#include <string.h>

int sendReliable(SOCKET s, struct sockaddr_in *addr, char *pkt, int len, int seq, int *resent) {
    char ack[20];
    char want[20];
    sprintf(want, "ACK%08d", seq);

    for (int tries = 0; tries < 10; tries++) {
        sendto(s, pkt, len, 0, (struct sockaddr *)addr, sizeof(*addr));

        while (1) {
            int r = recvfrom(s, ack, 19, 0, NULL, NULL);
            if (r <= 0) {
                break;
            }
            if (r >= 11) {
                ack[11] = '\0';
                if (strcmp(ack, want) == 0) {
                    return 1;
                }
            }
        }

        printf("TIMEOUT waiting for %s. Sending the packet again.\n", want);
        (*resent)++;
    }
    return 0;
}

void sendFile(SOCKET s, struct sockaddr_in *addr, char code, const char *label) {
    char path[200];
    printf("Enter %s file name (example notes.txt): ", label);
    scanf("%s", path);

    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        printf("File not found.\n");
        return;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *name = strrchr(path, '\\');
    if (name == NULL) {
        name = path;
    } else {
        name = name + 1;
    }

    char pkt[2000];
    char sizeStr[20];
    int resent = 0;

    memset(pkt, 0, 2000);
    memset(sizeStr, 0, 20);
    sprintf(sizeStr, "%ld", size);
    pkt[0] = 'H';
    pkt[1] = code;
    strcpy(pkt + 2, name);
    memcpy(pkt + 102, sizeStr, 20);

    printf("[%s] Sending %s (%ld bytes)\n", label, name, size);
    if (sendReliable(s, addr, pkt, 122, 0, &resent) == 0) {
        printf("Receiver not responding. Is the receiver running?\n");
        fclose(fp);
        return;
    }

    int seq = 1;
    int r;
    char num[20];
    while ((r = fread(pkt + 9, 1, 1024, fp)) > 0) {
        pkt[0] = 'D';
        sprintf(num, "%08d", seq);
        memcpy(pkt + 1, num, 8);

        if (sendReliable(s, addr, pkt, 9 + r, seq, &resent) == 0) {
            printf("Receiver stopped responding. Transfer failed.\n");
            fclose(fp);
            return;
        }
        if (seq % 100 == 0) {
            printf("[%s] Sent packet %d\n", label, seq);
        }
        seq++;
    }
    fclose(fp);
    printf("[%s] Done. %d packets sent, %d retransmissions.\n", label, seq - 1, resent);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    char ip[50];
    printf("Enter receiver IP (127.0.0.1 for same PC): ");
    scanf("%s", ip);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    DWORD timeout = 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));

    int choice;
    char pkt[20];
    int resent = 0;

    do {
        printf("\n1. Send Script File\n2. Send Text File\n3. Send Audio File\n4. Send Video File\n5. Exit\nEnter choice: ");
        scanf("%d", &choice);

        switch (choice) {
        case 1:
            sendFile(s, &addr, '1', "script");
            break;
        case 2:
            sendFile(s, &addr, '2', "text");
            break;
        case 3:
            sendFile(s, &addr, '3', "audio");
            break;
        case 4:
            sendFile(s, &addr, '4', "video");
            break;
        case 5:
            memset(pkt, 0, 20);
            pkt[0] = 'X';
            sendReliable(s, &addr, pkt, 1, 0, &resent);
            printf("Exiting.\n");
            break;
        default:
            printf("Wrong choice. Enter 1 to 5.\n");
            break;
        }
    } while (choice != 5);

    closesocket(s);
    WSACleanup();
    return 0;
}
