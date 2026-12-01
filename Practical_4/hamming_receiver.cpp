#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

char hammingDecode(string s, int &errorPos, string &fixed) {
    int code[13];
    int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
    int parityPos[4] = {1, 2, 4, 8};

    for (int i = 1; i <= 12; i++) code[i] = s[i - 1] - '0';

    errorPos = 0;
    for (int p = 0; p < 4; p++) {
        int pos = parityPos[p];
        int count = 0;
        for (int i = 1; i <= 12; i++) {
            if ((i & pos) != 0) count = count + code[i];
        }
        if (count % 2 != 0) errorPos = errorPos + pos;
    }

    if (errorPos >= 1 && errorPos <= 12) code[errorPos] = 1 - code[errorPos];

    fixed = "";
    for (int i = 1; i <= 12; i++) fixed = fixed + (char)('0' + code[i]);

    int value = 0;
    for (int i = 0; i < 8; i++) value = value * 2 + code[dataPos[i]];
    return (char)value;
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

    string data = "";
    char buf[1024];
    int n;
    while ((n = recv(client, buf, sizeof(buf), 0)) > 0) {
        data.append(buf, n);
    }

    string finalMessage = "";
    for (int i = 0; i + 12 <= data.length(); i = i + 12) {
        string cw = data.substr(i, 12);
        int errorPos;
        string fixed;
        char ch = hammingDecode(cw, errorPos, fixed);

        cout << "Received: " << cw;
        if (errorPos == 0) cout << " | No error";
        else cout << " | Error at position " << errorPos << " | Corrected: " << fixed;
        cout << " | Character: " << ch << endl;

        finalMessage = finalMessage + ch;
    }

    cout << "Final message: " << finalMessage << endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();
    return 0;
}
