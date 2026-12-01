#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string hammingEncode(char ch) {
    int code[13] = {0};
    int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
    int parityPos[4] = {1, 2, 4, 8};

    for (int i = 0; i < 8; i++) {
        code[dataPos[i]] = ((unsigned char)ch >> (7 - i)) & 1;
    }

    for (int p = 0; p < 4; p++) {
        int pos = parityPos[p];
        int count = 0;
        for (int i = 1; i <= 12; i++) {
            if ((i & pos) != 0 && i != pos) count = count + code[i];
        }
        code[pos] = count % 2;
    }

    string s = "";
    for (int i = 1; i <= 12; i++) s = s + (char)('0' + code[i]);
    return s;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip, message;
    int errPos;

    cout << "Receiver IP (127.0.0.1 for same PC): ";
    cin >> ip;
    cin.ignore();
    cout << "Enter message: ";
    getline(cin, message);

    string all = "";
    for (int i = 0; i < message.length(); i++) {
        string cw = hammingEncode(message[i]);
        cout << message[i] << " -> " << cw << endl;
        all = all + cw;
    }

    cout << "Bit position (1-12) to corrupt in first character, 0 for no error: ";
    cin >> errPos;
    if (errPos >= 1 && errPos <= 12 && all.length() > 0) {
        if (all[errPos - 1] == '0') all[errPos - 1] = '1';
        else all[errPos - 1] = '0';
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Could not connect to receiver." << endl;
        return 0;
    }

    send(s, all.c_str(), all.length(), 0);
    cout << "Sent: " << all << endl;

    closesocket(s);
    WSACleanup();
    return 0;
}
