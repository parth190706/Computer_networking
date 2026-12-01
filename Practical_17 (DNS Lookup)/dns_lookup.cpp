#include <winsock2.h>
#include <stdio.h>
#include <string.h>

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;

    do {
        printf("\n1. URL to IP address\n2. IP address to URL\n3. Exit\nEnter choice: ");
        scanf("%d", &choice);

        switch (choice) {
        case 1: {
            char url[200];
            printf("Enter URL (example www.google.com): ");
            scanf("%s", url);

            struct hostent *h = gethostbyname(url);
            if (h == NULL) {
                printf("Lookup failed. Check the URL and your internet connection.\n");
                break;
            }

            printf("Official name: %s\n", h->h_name);
            for (int i = 0; h->h_addr_list[i] != NULL; i++) {
                struct in_addr a;
                memcpy(&a, h->h_addr_list[i], h->h_length);
                printf("IP address %d: %s\n", i + 1, inet_ntoa(a));
            }
            break;
        }
        case 2: {
            char ipText[50];
            printf("Enter IP address (example 8.8.8.8): ");
            scanf("%s", ipText);

            unsigned long ip = inet_addr(ipText);
            if (ip == INADDR_NONE) {
                printf("Invalid IP address.\n");
                break;
            }

            struct hostent *h = gethostbyaddr((char *)&ip, 4, AF_INET);
            if (h == NULL) {
                printf("No URL found for this IP address.\n");
                break;
            }

            printf("URL for %s: %s\n", ipText, h->h_name);
            break;
        }
        case 3:
            printf("Exiting.\n");
            break;
        default:
            printf("Wrong choice. Enter 1, 2 or 3.\n");
            break;
        }
    } while (choice != 3);

    WSACleanup();
    return 0;
}
