#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
using namespace std;

bool sendAll(SOCKET s, string message) {
    int total = 0;
    int length = message.length();

    while (total < length) {
        int bytes = send(s, message.c_str() + total, length - total, 0);

        if (bytes <= 0) {
            return false;
        }

        total += bytes;
    }

    return true;
}

void receiveMessages(SOCKET s) {
    char buffer[1024];
    string pending;

    while (true) {
        int bytes = recv(s, buffer, sizeof(buffer), 0);

        if (bytes <= 0) {
            cout << "\nDisconnected from server." << endl;
            break;
        }

        pending.append(buffer, bytes);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos) {
            cout << "\n" << pending.substr(0, pos) << endl;
            pending.erase(0, pos + 1);
            cout << "Enter message: ";
        }
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    string ip;

    cout << "Enter server IP: ";
    cin >> ip;
    cin.ignore();

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed." << endl;
        closesocket(s);
        WSACleanup();
        return 0;
    }

    cout << "Connected to chat server." << endl;

    thread t(receiveMessages, s);

    string message;

    while (true) {
        cout << "Enter message: ";
        getline(cin, message);

        if (!sendAll(s, message + "\n")) {
            cout << "Message could not be sent." << endl;
            break;
        }

        if (message == "exit") {
            break;
        }
    }

    shutdown(s, SD_BOTH);
    t.join();

    closesocket(s);
    WSACleanup();

    return 0;
}