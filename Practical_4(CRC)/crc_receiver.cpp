#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string checkCRC(string frame) {
    string divisor = "100000111";

    for (int i = 0; i < 8; i++) {
        if (frame[i] == '1') {
            for (int j = 0; j < 9; j++) {
                frame[i + j] = (frame[i + j] == divisor[j]) ? '0' : '1';
            }
        }
    }

    return frame.substr(8, 8);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server, client;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(s, (sockaddr*)&server, sizeof(server));

    cout << "CRC Receiver Started..." << endl;

    while (true) {
        char buffer[100];
        int clientSize = sizeof(client);

        int n = recvfrom(s, buffer, 100, 0,
                         (sockaddr*)&client, &clientSize);

        if (n == SOCKET_ERROR) {
            cout << "Receive error." << endl;
            break;
        }

        string frame(buffer, n);

        cout << "\nReceived frame: " << frame << endl;

        if (frame.length() != 16) {
            cout << "Invalid frame length." << endl;
            sendto(s, "NAK", 3, 0, (sockaddr*)&client, clientSize);
            continue;
        }

        string remainder = checkCRC(frame);

        cout << "CRC remainder: " << remainder << endl;

        if (remainder == "00000000") {
            string data = frame.substr(0, 8);
            int value = 0;

            for (int i = 0; i < 8; i++) {
                value = value * 2 + (data[i] - '0');
            }

            cout << "No error detected." << endl;
            cout << "Received character: " << char(value) << endl;

            sendto(s, "ACK", 3, 0, (sockaddr*)&client, clientSize);
            break;
        }
        else {
            cout << "Error detected!" << endl;
            cout << "Requesting retransmission..." << endl;

            sendto(s, "NAK", 3, 0, (sockaddr*)&client, clientSize);
        }
    }

    closesocket(s);
    WSACleanup();

    return 0;
}