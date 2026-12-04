#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string getCRC(string data) {
    string temp = data + "00000000";
    string divisor = "100000111";

    for (int i = 0; i < 8; i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < 9; j++) {
                temp[i + j] = (temp[i + j] == divisor[j]) ? '0' : '1';
            }
        }
    }

    return temp.substr(8, 8);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    string ip;
    cout << "Enter receiver IP: ";
    cin >> ip;

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    char ch;
    cout << "Enter a character: ";
    cin >> ch;

    string data = "";

    for (int i = 7; i >= 0; i--) {
        data += ((ch >> i) & 1) ? '1' : '0';
    }

    string crc = getCRC(data);
    string frame = data + crc;

    int choice;
    cout << "Introduce an error? (1-Yes, 0-No): ";
    cin >> choice;

    string transmittedFrame = frame;

    if (choice == 1) {
        int position;
        cout << "Enter bit position to flip (1-16): ";
        cin >> position;

        if (position >= 1 && position <= 16) {
            transmittedFrame[position - 1] =
                (transmittedFrame[position - 1] == '0') ? '1' : '0';
        }
        else {
            cout << "Invalid position." << endl;
            closesocket(s);
            WSACleanup();
            return 0;
        }
    }

    cout << "\nOriginal data: " << data << endl;
    cout << "CRC bits: " << crc << endl;
    cout << "Original frame: " << frame << endl;

    char response[100];

    for (int attempt = 1; attempt <= 3; attempt++) {
        string currentFrame = (attempt == 1) ? transmittedFrame : frame;

        sendto(s, currentFrame.c_str(), currentFrame.length(), 0,
               (sockaddr*)&server, sizeof(server));

        cout << "\nTransmission attempt: " << attempt << endl;
        cout << "Sent frame: " << currentFrame << endl;

        int clientSize = sizeof(server);

        int n = recvfrom(s, response, 100, 0,
                         (sockaddr*)&server, &clientSize);

        if (n == SOCKET_ERROR) {
            cout << "No response received." << endl;
            break;
        }

        response[n] = '\0';

        cout << "Receiver response: " << response << endl;

        if (string(response) == "ACK") {
            cout << "Frame transmitted successfully." << endl;
            break;
        }

        cout << "Error detected. Retransmitting..." << endl;
    }

    closesocket(s);
    WSACleanup();

    return 0;
}