#include <winsock2.h>
#include <stdio.h>
#include <string.h>

#define LEN 50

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
    printf("Enter server IP (127.0.0.1 for same PC): ");
    scanf("%s", ip);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip);

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        printf("Connect failed. Start the server first.\n");
        return 1;
    }
    printf("Connected to server.\n");

    int choice;
    char req[LEN];
    char reply[LEN + 1];

    do {
        printf("\n1. Arithmetic Calculator\n2. Trigonometry Calculator\n3. Exit\nEnter choice: ");
        scanf("%d", &choice);
        memset(req, 0, LEN);

        switch (choice) {
        case 1: {
            double a, b;
            char op;
            printf("Enter first number: ");
            scanf("%lf", &a);
            printf("Enter operator (+ - * /): ");
            scanf(" %c", &op);
            printf("Enter second number: ");
            scanf("%lf", &b);

            sprintf(req, "1 %c %lf %lf", op, a, b);
            send(s, req, LEN, 0);

            readExact(s, reply, LEN);
            reply[LEN] = '\0';
            printf("Server says: %s\n", reply);
            break;
        }
        case 2: {
            int fn;
            double angle;
            printf("1. sin  2. cos  3. tan  4. cot  5. sec  6. cosec\n");
            printf("Enter function number: ");
            scanf("%d", &fn);
            printf("Enter angle in degrees: ");
            scanf("%lf", &angle);

            sprintf(req, "2 %d %lf", fn, angle);
            send(s, req, LEN, 0);

            readExact(s, reply, LEN);
            reply[LEN] = '\0';
            printf("Server says: %s\n", reply);
            break;
        }
        case 3:
            sprintf(req, "3");
            send(s, req, LEN, 0);
            printf("Exiting.\n");
            break;
        default:
            printf("Wrong choice. Enter 1, 2 or 3.\n");
            break;
        }
    } while (choice != 3);

    closesocket(s);
    WSACleanup();
    return 0;
}
