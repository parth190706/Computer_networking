
#include<iostream>
#include<string>
#include<fstream>
#include<cstdint>
#include<winsock2.h>
#include<ws2tcpip.h>
using namespace std;

bool sendAll(SOCKET s,const char* data,int size)
{
    int total=0;
    while(total<size)
    {
        int n=send(s,data+total,size-total,0);
        if(n<=0)
            return false;
        total+=n;
    }
    return true;
}

bool recvAll(SOCKET s,char* data,int size)
{
    int total=0;
    while(total<size)
    {
        int n=recv(s,data+total,size-total,0);
        if(n<=0)
            return false;
        total+=n;
    }
    return true;
}

int main()
{
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)
        return 1;

    SOCKET client;
    client=socket(AF_INET,SOCK_STREAM,0);

    if(client==INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    inet_pton(AF_INET,"127.0.0.1",&addr.sin_addr);

    if(connect(client,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)
    {
        cout<<"Connection failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    string msg="Hello Server!";

    if(!sendAll(client,msg.c_str(),msg.length()+1))
    {
        cout<<"Hello message sending failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout<<"Hello message sent!"<<endl;

    char reply[14]={0};

    if(!recvAll(client,reply,14))
    {
        cout<<"Reply reception failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout<<"Server says: "<<reply<<endl;

    ifstream file("sample.txt",ios::binary);

    if(!file)
    {
        char fileStatus=0;
        sendAll(client,&fileStatus,1);
        cout<<"File not found!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    file.seekg(0,ios::end);
    streamoff length=file.tellg();

    if(length<0)
    {
        char fileStatus=0;
        sendAll(client,&fileStatus,1);
        cout<<"Unable to calculate file size!"<<endl;
        file.close();
        closesocket(client);
        WSACleanup();
        return 1;
    }

    uint64_t fileSize=static_cast<uint64_t>(length);
    file.seekg(0,ios::beg);

    cout<<"File size: "<<fileSize<<" bytes"<<endl;

    char fileStatus=1;

    if(!sendAll(client,&fileStatus,1))
    {
        cout<<"File status sending failed!"<<endl;
        file.close();
        closesocket(client);
        WSACleanup();
        return 1;
    }

    unsigned char sizeData[8];

    for(int i=0;i<8;i++)
        sizeData[i]=(fileSize>>(56-i*8))&255;

    if(!sendAll(client,(char*)sizeData,8))
    {
        cout<<"File size sending failed!"<<endl;
        file.close();
        closesocket(client);
        WSACleanup();
        return 1;
    }

    char buffer[1024];

    while(file.read(buffer,sizeof(buffer)) || file.gcount()>0)
    {
        int amount=file.gcount();

        if(!sendAll(client,buffer,amount))
        {
            cout<<"File sending failed!"<<endl;
            file.close();
            closesocket(client);
            WSACleanup();
            return 1;
        }
    }

    cout<<"File sent successfully!"<<endl;

    file.close();
    closesocket(client);
    WSACleanup();

    return 0;
}
