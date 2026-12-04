#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
using namespace std;

atomic<bool> running(true);
SOCKET clientSocket;
sockaddr_in server;

void receiveMessages() {
    char buffer[1024];

    while (running) {
        sockaddr_in from;
        int fromLength = sizeof(from);

        int bytes = recvfrom(clientSocket, buffer, sizeof(buffer), 0,
                             (sockaddr*)&from, &fromLength);

        if (bytes > 0) {
            cout << "\n" << string(buffer, bytes) << endl;
            cout << "Enter message: ";
        }
        else if (!running) {
            break;
        }
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    DWORD timeout = 500;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    string ip;
    string name;

    cout << "Enter server IP: ";
    cin >> ip;

    cout << "Enter your name: ";
    cin >> name;
    cin.ignore();

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    string joinMessage = "JOIN|" + name;

    sendto(clientSocket, joinMessage.c_str(), joinMessage.length(), 0,
           (sockaddr*)&server, sizeof(server));

    cout << "Connected to UDP chat server." << endl;
    cout << "Type /exit to leave the chat." << endl;

    thread receiver(receiveMessages);

    string message;

    while (running) {
        cout << "Enter message: ";
        getline(cin, message);

        if (message == "/exit") {
            string exitMessage = "EXIT|" + name;

            sendto(clientSocket, exitMessage.c_str(), exitMessage.length(), 0,
                   (sockaddr*)&server, sizeof(server));

            running = false;
            break;
        }

        if (!message.empty()) {
            string chatMessage = "MSG|" + name + ": " + message;

            sendto(clientSocket, chatMessage.c_str(), chatMessage.length(), 0,
                   (sockaddr*)&server, sizeof(server));
        }
    }

    receiver.join();
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}