#include <winsock2.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#define LEN 50
#define PI 3.14159265358979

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

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    listen(s, 1);
    printf("Calculator server waiting on port 5000...\n");

    SOCKET c = accept(s, NULL, NULL);
    printf("Client connected.\n\n");

    char req[LEN + 1];
    char reply[LEN];
    int running = 1;

    while (running && readExact(c, req, LEN)) {
        req[LEN] = '\0';
        int choice = 0;
        sscanf(req, "%d", &choice);
        memset(reply, 0, LEN);

        switch (choice) {
        case 1: {
            int dummy;
            char op;
            double a, b, result;
            sscanf(req, "%d %c %lf %lf", &dummy, &op, &a, &b);
            printf("[Arithmetic] Request: %lf %c %lf\n", a, op, b);

            if (op == '+') {
                result = a + b;
                sprintf(reply, "Result = %.4f", result);
            } else if (op == '-') {
                result = a - b;
                sprintf(reply, "Result = %.4f", result);
            } else if (op == '*') {
                result = a * b;
                sprintf(reply, "Result = %.4f", result);
            } else if (op == '/') {
                if (b == 0) {
                    sprintf(reply, "Error: division by zero");
                } else {
                    result = a / b;
                    sprintf(reply, "Result = %.4f", result);
                }
            } else {
                sprintf(reply, "Error: invalid operator");
            }
            printf("[Arithmetic] Reply: %s\n\n", reply);
            send(c, reply, LEN, 0);
            break;
        }
        case 2: {
            int dummy, fn;
            double angle, rad, result;
            sscanf(req, "%d %d %lf", &dummy, &fn, &angle);
            rad = angle * PI / 180.0;
            printf("[Trigonometry] Request: function %d of %lf degrees\n", fn, angle);

            if (fn == 1) {
                result = sin(rad);
                sprintf(reply, "sin(%.2f) = %.4f", angle, result);
            } else if (fn == 2) {
                result = cos(rad);
                sprintf(reply, "cos(%.2f) = %.4f", angle, result);
            } else if (fn == 3) {
                if (fabs(cos(rad)) < 0.000000001) {
                    sprintf(reply, "Error: tan is undefined");
                } else {
                    result = tan(rad);
                    sprintf(reply, "tan(%.2f) = %.4f", angle, result);
                }
            } else if (fn == 4) {
                if (fabs(sin(rad)) < 0.000000001) {
                    sprintf(reply, "Error: cot is undefined");
                } else {
                    result = cos(rad) / sin(rad);
                    sprintf(reply, "cot(%.2f) = %.4f", angle, result);
                }
            } else if (fn == 5) {
                if (fabs(cos(rad)) < 0.000000001) {
                    sprintf(reply, "Error: sec is undefined");
                } else {
                    result = 1 / cos(rad);
                    sprintf(reply, "sec(%.2f) = %.4f", angle, result);
                }
            } else if (fn == 6) {
                if (fabs(sin(rad)) < 0.000000001) {
                    sprintf(reply, "Error: cosec is undefined");
                } else {
                    result = 1 / sin(rad);
                    sprintf(reply, "cosec(%.2f) = %.4f", angle, result);
                }
            } else {
                sprintf(reply, "Error: invalid function");
            }
            printf("[Trigonometry] Reply: %s\n\n", reply);
            send(c, reply, LEN, 0);
            break;
        }
        case 3:
            printf("Client chose Exit. Closing server.\n");
            running = 0;
            break;
        default:
            printf("Unknown choice received.\n");
            break;
        }
    }

    closesocket(c);
    closesocket(s);
    WSACleanup();
    return 0;
}
