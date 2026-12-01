#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string generator = "10001000000100001";

string divide(string bits) {
    int g = generator.length();
    int len = bits.length();
    for (int i = 0; i <= len - g; i++) {
        if (bits[i] == '1') {
            for (int j = 0; j < g; j++) {
                if (bits[i + j] == generator[j]) bits[i + j] = '0';
                else bits[i + j] = '1';
            }
        }
    }
    return bits.substr(len - (g - 1));
}

string toBits(string text) {
    string bits = "";
    for (int i = 0; i < text.length(); i++) {
        for (int k = 7; k >= 0; k--) {
            if (((unsigned char)text[i] >> k) & 1) bits = bits + "1";
            else bits = bits + "0";
        }
    }
    return bits;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip, message;
    int errPos;
    char reply[10];

    cout << "Receiver IP (127.0.0.1 for same PC): ";
    cin >> ip;
    cin.ignore();
    cout << "Enter message (max 40 characters): ";
    getline(cin, message);

    string dataBits = toBits(message);
    string crc = divide(dataBits + string(16, '0'));
    string frame = dataBits + crc;

    cout << "Data bits : " << dataBits << endl;
    cout << "CRC bits  : " << crc << endl;
    cout << "Frame     : " << frame << endl;

    cout << "Bit position (1-" << frame.length() << ") to corrupt, 0 for no error: ";
    cin >> errPos;

    string badFrame = frame;
    if (errPos >= 1 && errPos <= frame.length()) {
        if (badFrame[errPos - 1] == '0') badFrame[errPos - 1] = '1';
        else badFrame[errPos - 1] = '0';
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

    send(s, badFrame.c_str(), badFrame.length(), 0);
    cout << "Sent frame: " << badFrame << endl;

    int n = recv(s, reply, 3, 0);
    reply[n] = '\0';
    cout << "Receiver replied: " << reply << endl;

    if (string(reply) == "NAK") {
        cout << "Receiver found an error. Sending the correct frame again." << endl;
        send(s, frame.c_str(), frame.length(), 0);
        n = recv(s, reply, 3, 0);
        reply[n] = '\0';
        cout << "Receiver replied: " << reply << endl;
    }

    closesocket(s);
    WSACleanup();
    return 0;
}
