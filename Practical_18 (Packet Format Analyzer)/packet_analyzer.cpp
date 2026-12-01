#include <stdio.h>
#include <string.h>

unsigned int be16(unsigned char *p) {
    return (p[0] << 8) | p[1];
}

unsigned long be32(unsigned char *p) {
    return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

unsigned long le32(unsigned char *p) {
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

void showTCP(unsigned char *t, int l4Len) {
    int hdrLen = (t[12] >> 4) * 4;
    char flags[60];
    strcpy(flags, "");
    if (t[13] & 0x20) strcat(flags, "URG ");
    if (t[13] & 0x10) strcat(flags, "ACK ");
    if (t[13] & 0x08) strcat(flags, "PSH ");
    if (t[13] & 0x04) strcat(flags, "RST ");
    if (t[13] & 0x02) strcat(flags, "SYN ");
    if (t[13] & 0x01) strcat(flags, "FIN ");
    if (strlen(flags) == 0) strcpy(flags, "none");

    printf("TCP HEADER\n");
    printf("  Source Port          : %u\n", be16(t));
    printf("  Destination Port     : %u\n", be16(t + 2));
    printf("  Sequence Number      : %lu\n", be32(t + 4));
    printf("  Acknowledgement No.  : %lu\n", be32(t + 8));
    printf("  Header Length        : %d bytes\n", hdrLen);
    printf("  Flags                : %s\n", flags);
    printf("  Window Size          : %u\n", be16(t + 14));
    printf("  Checksum             : 0x%04X\n", be16(t + 16));
    printf("  Urgent Pointer       : %u\n", be16(t + 18));
    printf("  Data (payload) Length: %d bytes\n", l4Len - hdrLen);
}

void showUDP(unsigned char *u) {
    printf("UDP HEADER\n");
    printf("  Source Port          : %u\n", be16(u));
    printf("  Destination Port     : %u\n", be16(u + 2));
    printf("  Length               : %u bytes (header 8 + data %u)\n", be16(u + 4), be16(u + 4) - 8);
    printf("  Checksum             : 0x%04X\n", be16(u + 6));
}

int main() {
    char fname[200];
    int limit;
    printf("Enter capture file name (example capture.pcap): ");
    scanf("%s", fname);
    printf("How many packets to analyze (0 for all): ");
    scanf("%d", &limit);

    FILE *fp = fopen(fname, "rb");
    if (fp == NULL) {
        printf("File not found.\n");
        return 1;
    }

    unsigned char gh[24];
    if (fread(gh, 1, 24, fp) != 24) {
        printf("File is too small to be a capture file.\n");
        return 1;
    }

    unsigned long magic = le32(gh);
    if (magic == 0x0A0D0D0A) {
        printf("This is a pcapng file. In Wireshark use File > Save As and choose type pcap.\n");
        return 1;
    }
    if (magic != 0xA1B2C3D4 && magic != 0xA1B23C4D) {
        printf("This is not a pcap file.\n");
        return 1;
    }

    unsigned long link = le32(gh + 20);
    if (link != 1) {
        printf("This capture is not Ethernet (link type %lu). Capture on the Ethernet or Wi-Fi adapter, not loopback.\n", link);
        return 1;
    }

    unsigned char ph[16];
    static unsigned char pkt[70000];
    int total = 0, ipv4 = 0, arp = 0, ipv6 = 0, otherEth = 0;
    int tcp = 0, udp = 0, icmp = 0, otherIp = 0;

    while ((limit == 0 || total < limit) && fread(ph, 1, 16, fp) == 16) {
        unsigned long caplen = le32(ph + 8);
        total++;

        if (caplen > 70000) {
            printf("\nPacket %d is too big, skipped.\n", total);
            fseek(fp, caplen, SEEK_CUR);
            continue;
        }
        if (fread(pkt, 1, caplen, fp) != caplen) {
            break;
        }

        printf("\n==================== Packet %d (%lu bytes captured) ====================\n", total, caplen);

        if (caplen < 14) {
            printf("Packet too short for an Ethernet header.\n");
            continue;
        }

        unsigned int type = be16(pkt + 12);
        printf("ETHERNET HEADER\n");
        printf("  Destination MAC      : %02X:%02X:%02X:%02X:%02X:%02X\n", pkt[0], pkt[1], pkt[2], pkt[3], pkt[4], pkt[5]);
        printf("  Source MAC           : %02X:%02X:%02X:%02X:%02X:%02X\n", pkt[6], pkt[7], pkt[8], pkt[9], pkt[10], pkt[11]);
        printf("  Type                 : 0x%04X ", type);

        if (type == 0x0800) {
            printf("(IPv4)\n");
            ipv4++;
        } else if (type == 0x0806) {
            printf("(ARP)\n");
            arp++;
            printf("ARP packet. Not analysed further.\n");
            continue;
        } else if (type == 0x86DD) {
            printf("(IPv6)\n");
            ipv6++;
            printf("IPv6 packet. Not analysed further.\n");
            continue;
        } else {
            printf("(Other)\n");
            otherEth++;
            continue;
        }

        if (caplen < 34) {
            printf("Packet too short for an IP header.\n");
            continue;
        }

        unsigned char *ip = pkt + 14;
        int ihl = (ip[0] & 0x0F) * 4;
        int totalLen = be16(ip + 2);
        int proto = ip[9];
        int flagBits = ip[6] >> 5;

        if (ihl < 20) {
            printf("Bad IP header length.\n");
            continue;
        }

        printf("IP HEADER\n");
        printf("  Version              : %d\n", ip[0] >> 4);
        printf("  Header Length        : %d bytes\n", ihl);
        printf("  Type of Service      : 0x%02X\n", ip[1]);
        printf("  Total Length         : %d bytes\n", totalLen);
        printf("  Identification       : %u\n", be16(ip + 4));
        printf("  Flags                : %s%s\n", (flagBits & 0x2) ? "Dont Fragment " : "", (flagBits & 0x1) ? "More Fragments" : "");
        printf("  Fragment Offset      : %u\n", be16(ip + 6) & 0x1FFF);
        printf("  Time To Live         : %d\n", ip[8]);
        printf("  Protocol             : %d ", proto);
        if (proto == 6) printf("(TCP)\n");
        else if (proto == 17) printf("(UDP)\n");
        else if (proto == 1) printf("(ICMP)\n");
        else printf("(Other)\n");
        printf("  Header Checksum      : 0x%04X\n", be16(ip + 10));
        printf("  Source IP            : %d.%d.%d.%d\n", ip[12], ip[13], ip[14], ip[15]);
        printf("  Destination IP       : %d.%d.%d.%d\n", ip[16], ip[17], ip[18], ip[19]);

        unsigned char *l4 = ip + ihl;
        int l4Len = totalLen - ihl;
        int avail = (int)caplen - 14 - ihl;

        if (proto == 6) {
            tcp++;
            if (avail < 20) {
                printf("Packet too short for a TCP header.\n");
            } else {
                showTCP(l4, l4Len);
            }
        } else if (proto == 17) {
            udp++;
            if (avail < 8) {
                printf("Packet too short for a UDP header.\n");
            } else {
                showUDP(l4);
            }
        } else if (proto == 1) {
            icmp++;
            if (avail >= 2) {
                printf("ICMP HEADER\n");
                printf("  Type                 : %d\n", l4[0]);
                printf("  Code                 : %d\n", l4[1]);
            }
        } else {
            otherIp++;
        }
    }

    printf("\n==================== SUMMARY ====================\n");
    printf("Total packets analyzed : %d\n", total);
    printf("IPv4 packets           : %d\n", ipv4);
    printf("  TCP                  : %d\n", tcp);
    printf("  UDP                  : %d\n", udp);
    printf("  ICMP                 : %d\n", icmp);
    printf("  Other IP protocols   : %d\n", otherIp);
    printf("ARP packets            : %d\n", arp);
    printf("IPv6 packets           : %d\n", ipv6);
    printf("Other Ethernet types   : %d\n", otherEth);

    fclose(fp);
    return 0;
}
