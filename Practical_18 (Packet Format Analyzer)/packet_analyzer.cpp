
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <cctype>
using namespace std;

int read16(vector<unsigned char>& data, int pos) {
    return (data[pos] << 8) | data[pos + 1];
}

unsigned int read32(vector<unsigned char>& data, int pos) {
    return ((unsigned int)data[pos] << 24) |
           ((unsigned int)data[pos + 1] << 16) |
           ((unsigned int)data[pos + 2] << 8) |
           data[pos + 3];
}

string getIP(vector<unsigned char>& data, int pos) {
    return to_string(data[pos]) + "." +
           to_string(data[pos + 1]) + "." +
           to_string(data[pos + 2]) + "." +
           to_string(data[pos + 3]);
}

void printMAC(vector<unsigned char>& data, int pos) {
    for (int i = 0; i < 6; i++) {
        if (i > 0) cout << ":";
        cout << uppercase << hex << setw(2) << setfill('0')
             << (int)data[pos + i];
    }
    cout << dec << nouppercase;
}

int main() {
    string input;
    string hexData;

    cout << "Enter Wireshark Hex Stream:" << endl;
    getline(cin, input);

    for (int i = 0; i < input.length(); i++) {
        if (isxdigit((unsigned char)input[i])) {
            hexData += input[i];
        }
    }

    if (hexData.empty() || hexData.length() % 2 != 0) {
        cout << "Invalid hexadecimal data." << endl;
        return 0;
    }

    vector<unsigned char> data;

    for (int i = 0; i < hexData.length(); i += 2) {
        unsigned int value = stoi(hexData.substr(i, 2), nullptr, 16);
        data.push_back(value);
    }

    if (data.size() < 14) {
        cout << "Incomplete Ethernet header." << endl;
        return 0;
    }

    cout << "\n===== ETHERNET HEADER =====" << endl;

    cout << "Destination MAC: ";
    printMAC(data, 0);

    cout << "\nSource MAC: ";
    printMAC(data, 6);

    int etherType = read16(data, 12);
    int ipStart = 14;

    while (etherType == 0x8100 || etherType == 0x88A8 ||
           etherType == 0x9100) {

        if (data.size() < ipStart + 4) {
            cout << "\nIncomplete VLAN header." << endl;
            return 0;
        }

        cout << "\nVLAN Tag Found";
        etherType = read16(data, ipStart + 2);
        ipStart += 4;
    }

    cout << "\nEtherType: 0x" << uppercase << hex
         << etherType << dec << nouppercase << endl;

    if (etherType == 0x0806) {
        cout << "Protocol: ARP" << endl;
        return 0;
    }

    if (etherType == 0x86DD) {
        cout << "Protocol: IPv6 (not supported)." << endl;
        return 0;
    }

    if (etherType != 0x0800) {
        cout << "Unsupported Ethernet protocol." << endl;
        return 0;
    }

    if (data.size() < ipStart + 20) {
        cout << "Incomplete IPv4 header." << endl;
        return 0;
    }

    cout << "\n===== IP HEADER =====" << endl;

    int version = data[ipStart] >> 4;
    int ipHeaderLength = (data[ipStart] & 15) * 4;

    if (version != 4 || ipHeaderLength < 20) {
        cout << "Invalid IPv4 header." << endl;
        return 0;
    }

    if (data.size() < ipStart + ipHeaderLength) {
        cout << "Incomplete IPv4 options/header." << endl;
        return 0;
    }

    int totalLength = read16(data, ipStart + 2);

    if (totalLength < ipHeaderLength) {
        cout << "Invalid IP total length." << endl;
        return 0;
    }

    cout << "IP Version: " << version << endl;
    cout << "IP Header Length: " << ipHeaderLength << " bytes" << endl;
    cout << "Total Length: " << totalLength << " bytes" << endl;
    cout << "Identification: " << read16(data, ipStart + 4) << endl;
    cout << "TTL: " << (int)data[ipStart + 8] << endl;
    cout << "Header Checksum: 0x" << uppercase << hex
         << read16(data, ipStart + 10) << dec << nouppercase << endl;
    cout << "Source IP: " << getIP(data, ipStart + 12) << endl;
    cout << "Destination IP: " << getIP(data, ipStart + 16) << endl;

    int protocol = data[ipStart + 9];

    if (protocol == 6) {
        cout << "Protocol: TCP" << endl;
    }
    else if (protocol == 17) {
        cout << "Protocol: UDP" << endl;
    }
    else {
        cout << "Protocol Number: " << protocol << endl;
        cout << "TCP/UDP analysis not supported." << endl;
        return 0;
    }

    int fragmentInfo = read16(data, ipStart + 6);
    int fragmentOffset = fragmentInfo & 0x1FFF;
    bool moreFragments = (fragmentInfo & 0x2000) != 0;

    if (fragmentOffset != 0 || moreFragments) {
        cout << "Fragmented IPv4 packet. Transport analysis skipped." << endl;
        return 0;
    }

    int transportStart = ipStart + ipHeaderLength;
    int ipEnd = ipStart + totalLength;

    if (ipEnd > data.size()) {
        cout << "Warning: Captured packet is shorter than IP total length." << endl;
        ipEnd = data.size();
    }

    if (protocol == 6) {
        cout << "\n===== TCP HEADER =====" << endl;

        if (ipEnd < transportStart + 20) {
            cout << "Incomplete TCP header." << endl;
            return 0;
        }

        int tcpHeaderLength = (data[transportStart + 12] >> 4) * 4;

        if (tcpHeaderLength < 20 ||
            ipStart + totalLength < transportStart + tcpHeaderLength) {
            cout << "Invalid TCP header length." << endl;
            return 0;
        }

        if (ipEnd < transportStart + tcpHeaderLength) {
            cout << "Incomplete TCP header in captured data." << endl;
            return 0;
        }

        cout << "Source Port: " << read16(data, transportStart) << endl;
        cout << "Destination Port: " << read16(data, transportStart + 2) << endl;
        cout << "Sequence Number: " << read32(data, transportStart + 4) << endl;
        cout << "Acknowledgment Number: " << read32(data, transportStart + 8) << endl;
        cout << "TCP Header Length: " << tcpHeaderLength << " bytes" << endl;
        cout << "Window Size: " << read16(data, transportStart + 14) << endl;
        cout << "Checksum: 0x" << uppercase << hex
             << read16(data, transportStart + 16) << dec << nouppercase << endl;

        int flags = data[transportStart + 13];

        cout << "Flags: ";
        if (flags & 0x02) cout << "SYN ";
        if (flags & 0x10) cout << "ACK ";
        if (flags & 0x01) cout << "FIN ";
        if (flags & 0x08) cout << "PSH ";
        if (flags & 0x04) cout << "RST ";
        if (flags & 0x20) cout << "URG ";
        cout << endl;
    }

    else if (protocol == 17) {
        cout << "\n===== UDP HEADER =====" << endl;

        if (ipEnd < transportStart + 8) {
            cout << "Incomplete UDP header." << endl;
            return 0;
        }

        int udpLength = read16(data, transportStart + 4);

        if (udpLength < 8 ||
            udpLength > totalLength - ipHeaderLength) {
            cout << "Invalid UDP length." << endl;
            return 0;
        }

        cout << "Source Port: " << read16(data, transportStart) << endl;
        cout << "Destination Port: " << read16(data, transportStart + 2) << endl;
        cout << "UDP Length: " << udpLength << " bytes" << endl;
        cout << "Checksum: 0x" << uppercase << hex
             << read16(data, transportStart + 6) << dec << nouppercase << endl;
    }

    return 0;
}
