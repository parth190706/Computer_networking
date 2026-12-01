#include <stdio.h>
#include <string.h>
#include <conio.h>
#include <graphics.h>

char bits[20];
int n;
int sig[40];
int total;

void unipolarNRZ() {
    int i;
    total = n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '1') sig[i] = 1;
        else sig[i] = 0;
    }
}

void polarNRZ() {
    int i;
    total = n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '1') sig[i] = 1;
        else sig[i] = -1;
    }
}

void nrzInverted() {
    int i, level = -1;
    total = n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '1') level = -level;
        sig[i] = level;
    }
}

void bipolarAMI() {
    int i, last = -1;
    total = n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '1') {
            last = -last;
            sig[i] = last;
        } else {
            sig[i] = 0;
        }
    }
}

void manchester() {
    int i;
    total = 2 * n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '1') {
            sig[2 * i] = -1;
            sig[2 * i + 1] = 1;
        } else {
            sig[2 * i] = 1;
            sig[2 * i + 1] = -1;
        }
    }
}

void diffManchester() {
    int i, first, prev = -1;
    total = 2 * n;
    for (i = 0; i < n; i++) {
        if (bits[i] == '0') first = -prev;
        else first = prev;
        sig[2 * i] = first;
        sig[2 * i + 1] = -first;
        prev = -first;
    }
}

int yOf(int level) {
    if (level == 1) return 150;
    if (level == 0) return 250;
    return 350;
}

void draw(char *title, int perBit) {
    int startX = 50, bitW = 70;
    int w = bitW / perBit;
    int i, k, x1, x2;
    char s[2];

    cleardevice();

    setcolor(WHITE);
    outtextxy(20, 20, title);
    outtextxy(10, 146, "+V");
    outtextxy(10, 246, "0");
    outtextxy(10, 346, "-V");

    for (i = 0; i <= n; i++) {
        line(startX + i * bitW, 100, startX + i * bitW, 400);
    }

    for (i = 0; i < n; i++) {
        s[0] = bits[i];
        s[1] = '\0';
        outtextxy(startX + i * bitW + 30, 110, s);
    }

    setcolor(GREEN);
    for (k = 0; k < total; k++) {
        x1 = startX + k * w;
        x2 = x1 + w;
        line(x1, yOf(sig[k]), x2, yOf(sig[k]));
        if (k > 0) {
            line(x1, yOf(sig[k - 1]), x1, yOf(sig[k]));
        }
    }

    setcolor(YELLOW);
    outtextxy(20, 440, "Press any key for next...");
    getch();
}

int main() {
    int gd = DETECT, gm;

    printf("Enter bits (max 8, example 10110): ");
    scanf("%s", bits);
    n = strlen(bits);

    initgraph(&gd, &gm, "C:\\TURBOC3\\BGI");

    unipolarNRZ();     draw("1) Unipolar NRZ", 1);
    polarNRZ();        draw("2) Polar NRZ", 1);
    nrzInverted();     draw("3) NRZ Inverted (NRZ-I)", 1);
    bipolarAMI();      draw("4) Bipolar AMI", 1);
    manchester();      draw("5) Manchester", 2);
    diffManchester();  draw("6) Differential Manchester", 2);

    closegraph();
    return 0;
}
