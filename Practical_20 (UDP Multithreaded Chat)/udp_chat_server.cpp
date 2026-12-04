#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <winsock2.h>
using namespace std;

struct Client {
    sockaddr_in address;
    string name;
};

vector<Client> clients;
mutex m;
atomic<bool> running(true);
SOCKET serverSocket;

bool sameClient(sockaddr_in a, sockaddr_in b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port;
}

void broadcast(string message) {
    lock_guard<mutex> lock(m);

    for (int i = 0; i < clients.size(); i++) {
        sendto(serverSocket, message.c_str(), message.length(), 0,
               (sockaddr*)&clients[i].address, sizeof(clients[i].address));
    }
}

void receiveMessages() {
    char buffer[1024];

    while (running) {
        sockaddr_in clientAddress;
        int addressLength = sizeof(clientAddress);

        int bytes = recvfrom(serverSocket, buffer, sizeof(buffer), 0,
                             (sockaddr*)&clientAddress, &addressLength);

        if (bytes <= 0) {
            if (!running) {
                break;
            }
            continue;
        }

        string message(buffer, bytes);

        if (message.substr(0, 5) == "JOIN|") {
            string name = message.substr(5);

            {
                lock_guard<mutex> lock(m);
                bool found = false;

                for (int i = 0; i < clients.size(); i++) {
                    if (sameClient(clients[i].address, clientAddress)) {
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    clients.push_back({clientAddress, name});
                }
            }

            cout << name << " joined the chat." << endl;
            broadcast(name + " joined the chat.");
        }
        else if (message.substr(0, 4) == "MSG|") {
            string chatMessage = message.substr(4);
            cout << chatMessage << endl;
            broadcast(chatMessage);
        }
        else if (message.substr(0, 5) == "EXIT|") {
            string name = message.substr(5);

            {
                lock_guard<mutex> lock(m);

                for (int i = 0; i < clients.size(); i++) {
                    if (sameClient(clients[i].address, clientAddress)) {
                        clients.erase(clients.begin() + i);
                        break;
                    }
                }
            }

            cout << name << " left the chat." << endl;
            broadcast(name + " left the chat.");
        }
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 0;
    }

    DWORD timeout = 500;
    setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    cout << "UDP Chat Server Started..." << endl;
    cout << "Waiting for clients..." << endl;
    cout << "Type /quit to stop the server." << endl;

    thread receiver(receiveMessages);

    string message;

    while (running) {
        getline(cin, message);

        if (message == "/quit") {
            running = false;
            break;
        }

        if (!message.empty()) {
            broadcast("SERVER: " + message);
        }
    }

    running = false;
    closesocket(serverSocket);
    receiver.join();
    WSACleanup();

    return 0;
}