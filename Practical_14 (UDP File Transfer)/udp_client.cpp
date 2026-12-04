
#include<iostream>
#include<string>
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

void put16(char* data,uint16_t value)
{
    data[0]=(value>>8)&255;
    data[1]=value&255;
}

uint32_t get32(char* data)
{
    return ((uint32_t)(unsigned char)data[0]<<24) |
           ((uint32_t)(unsigned char)data[1]<<16) |
           ((uint32_t)(unsigned char)data[2]<<8) |
           (unsigned char)data[3];
}

int main()
{
    WSADATA wsa;

    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)
        return 1;

    SOCKET client;
    client=socket(AF_INET,SOCK_DGRAM,0);

    if(client==INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    inet_pton(AF_INET,"127.0.0.1",&addr.sin_addr);

    DWORD timeout=1000;

    setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,
               (char*)&timeout,sizeof(timeout));

    int choice;
    char type;
    string fileName;

    cout<<"1. Script File"<<endl;
    cout<<"2. Text File"<<endl;
    cout<<"3. Audio File"<<endl;
    cout<<"4. Video File"<<endl;
    cout<<"Enter choice: ";
    cin>>choice;

    if(choice==1)
    {
        type=1;
        fileName="sample_script.py";
    }
    else if(choice==2)
    {
        type=2;
        fileName="sample.txt";
    }
    else if(choice==3)
    {
        type=3;
        fileName="sample.mp3";
    }
    else if(choice==4)
    {
        type=4;
        fileName="sample.mp4";
    }
    else
    {
        cout<<"Invalid choice!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    ifstream file(fileName,ios::binary);

    if(!file)
    {
        cout<<"File not found!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    file.seekg(0,ios::end);
    streamoff length=file.tellg();

    if(length<0)
    {
        cout<<"Unable to calculate file size!"<<endl;
        file.close();
        closesocket(client);
        WSACleanup();
        return 1;
    }

    uint64_t fileSize=static_cast<uint64_t>(length);
    file.seekg(0,ios::beg);

    char info[10];
    info[0]=1;
    info[1]=type;

    for(int i=0;i<8;i++)
        info[i+2]=(fileSize>>(56-i*8))&255;

    char ack[6];
    int addrSize=sizeof(addr);
    bool ready=false;

    for(int attempt=0;attempt<5;attempt++)
    {
        sendto(client,info,10,0,(sockaddr*)&addr,sizeof(addr));

        int n=recvfrom(client,ack,6,0,
                       (sockaddr*)&addr,&addrSize);

        if(n==6 && ack[0]==3 && get32(ack+1)==0)
        {
            if(ack[5]==1)
                ready=true;
            break;
        }

        cout<<"Retrying file information..."<<endl;
    }

    if(!ready)
    {
        cout<<"Server did not accept the file!"<<endl;
        file.close();
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout<<"Sending "<<fileName<<endl;
    cout<<"File size: "<<fileSize<<" bytes"<<endl;

    char buffer[1024];
    char packet[1031];
    uint32_t seq=1;
    uint64_t remaining=fileSize;
    bool success=true;

    while(remaining>0)
    {
        int amount=remaining>1024?1024:(int)remaining;

        file.read(buffer,amount);

        if(file.gcount()!=amount)
        {
            success=false;
            break;
        }

        packet[0]=2;
        put32(packet+1,seq);
        put16(packet+5,amount);
        memcpy(packet+7,buffer,amount);

        bool received=false;

        for(int attempt=0;attempt<5;attempt++)
        {
            sendto(client,packet,7+amount,0,
                   (sockaddr*)&addr,sizeof(addr));

            int n=recvfrom(client,ack,6,0,
                           (sockaddr*)&addr,&addrSize);

            if(n==6 && ack[0]==3 &&
               get32(ack+1)==seq && ack[5]==1)
            {
                received=true;
                break;
            }

            cout<<"Retrying packet "<<seq<<endl;
        }

        if(!received)
        {
            success=false;
            break;
        }

        remaining-=amount;
        seq++;
    }

    file.close();

    if(success)
        cout<<"File sent successfully!"<<endl;
    else
        cout<<"File transfer failed!"<<endl;

    closesocket(client);
    WSACleanup();

    return 0;
}
