
#include<iostream>
#include<fstream>
#include<cstdint>
#include<cstring>
#include<winsock2.h>
#include<ws2tcpip.h>
using namespace std;

void put32(char* data,uint32_t value)
{
    data[0]=(value>>24)&255;
    data[1]=(value>>16)&255;
    data[2]=(value>>8)&255;
    data[3]=value&255;
}

uint32_t get32(char* data)
{
    return ((uint32_t)(unsigned char)data[0]<<24) |
           ((uint32_t)(unsigned char)data[1]<<16) |
           ((uint32_t)(unsigned char)data[2]<<8) |
           (unsigned char)data[3];
}

uint16_t get16(char* data)
{
    return ((uint16_t)(unsigned char)data[0]<<8) |
           (unsigned char)data[1];
}

int main()
{
    WSADATA wsa;

    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)
        return 1;

    SOCKET server;
    server=socket(AF_INET,SOCK_DGRAM,0);

    if(server==INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{},client{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    addr.sin_addr.s_addr=INADDR_ANY;

    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Waiting for client..."<<endl;

    int clientSize=sizeof(client);
    char info[10];

    int n=recvfrom(server,info,sizeof(info),0,
                   (sockaddr*)&client,&clientSize);

    if(n!=10 || info[0]!=1)
    {
        cout<<"File information reception failed!"<<endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char type=info[1];
    uint64_t fileSize=0;

    for(int i=0;i<8;i++)
        fileSize=(fileSize<<8)|(unsigned char)info[i+2];

    string fileName;

    if(type==1)
        fileName="received_script.py";
    else if(type==2)
        fileName="received_text.txt";
    else if(type==3)
        fileName="received_audio.mp3";
    else if(type==4)
        fileName="received_video.mp4";
    else
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    ofstream file(fileName,ios::binary);

    char ack[6];
    ack[0]=3;
    put32(ack+1,0);
    ack[5]=file?1:0;

    sendto(server,ack,6,0,(sockaddr*)&client,clientSize);

    if(!file)
    {
        cout<<"File creation failed!"<<endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Receiving "<<fileName<<endl;
    cout<<"File size: "<<fileSize<<" bytes"<<endl;

    char packet[1031];
    uint32_t expected=1;
    uint64_t remaining=fileSize;
    bool success=true;

    while(remaining>0)
    {
        n=recvfrom(server,packet,sizeof(packet),0,
                   (sockaddr*)&client,&clientSize);

        if(n==10 && packet[0]==1)
        {
            sendto(server,ack,6,0,(sockaddr*)&client,clientSize);
            continue;
        }

        if(n<7 || packet[0]!=2)
            continue;

        uint32_t seq=get32(packet+1);
        uint16_t amount=get16(packet+5);

        if(amount==0 || amount>1024 ||
           n!=7+amount || amount>remaining)
            continue;

        if(seq==expected)
        {
            file.write(packet+7,amount);

            if(!file)
            {
                success=false;
                break;
            }

            remaining-=amount;
            expected++;
        }
        else if(seq>expected)
        {
            continue;
        }

        ack[0]=3;
        put32(ack+1,seq);
        ack[5]=1;

        sendto(server,ack,6,0,(sockaddr*)&client,clientSize);
    }

    file.close();

    if(remaining==0 && success)
        cout<<"File received successfully!"<<endl;
    else
        cout<<"File reception failed!"<<endl;

    closesocket(server);
    WSACleanup();

    return 0;
}
