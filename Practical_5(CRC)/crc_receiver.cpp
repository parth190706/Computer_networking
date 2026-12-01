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

bool allZero(string s) {
    for (int i = 0; i < s.length(); i++) {
        if (s[i] != '0') return false;
    }
    return true;
}

string toText(string bits) {
    string text = "";
    for (int i = 0; i + 8 <= bits.length(); i = i + 8) {
        int value = 0;
        for (int k = 0; k < 8; k++) value = value * 2 + (bits[i + k] - '0');
        text = text + (char)value;
    }
    return text;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5000);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, 1);
    cout << "Waiting for sender on port 5000..." << endl;

    SOCKET client = accept(server, NULL, NULL);

    for (int attempt = 1; attempt <= 2; attempt++) {
        char buf[1024];
        int n = recv(client, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = '\0';
        string frame = string(buf);

        string remainder = divide(frame);
        cout << "Received frame: " << frame << endl;
        cout << "Remainder     : " << remainder << endl;

        if (allZero(remainder)) {
            string dataBits = frame.substr(0, frame.length() - 16);
            cout << "No error. Message: " << toText(dataBits) << endl;
            send(client, "ACK", 3, 0);
            break;
        } else {
            cout << "Error detected (remainder is not zero). Asking sender to resend." << endl;
            send(client, "NAK", 3, 0);
        }
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return 0;
}
