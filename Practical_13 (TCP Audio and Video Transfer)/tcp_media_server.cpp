
#include<iostream>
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

    SOCKET server,client;
    server=socket(AF_INET,SOCK_STREAM,0);

    if(server==INVALID_SOCKET)
    {
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    addr.sin_addr.s_addr=INADDR_ANY;

    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if(listen(server,1)==SOCKET_ERROR)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Waiting for client..."<<endl;

    client=accept(server,NULL,NULL);

    if(client==INVALID_SOCKET)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char status,type;

    if(!recvAll(client,&status,1))
    {
        cout<<"Status reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if(status!=1)
    {
        cout<<"Client could not open the file!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if(!recvAll(client,&type,1))
    {
        cout<<"File type reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    unsigned char sizeData[8];

    if(!recvAll(client,(char*)sizeData,8))
    {
        cout<<"File size reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    uint64_t fileSize=0;

    for(int i=0;i<8;i++)
        fileSize=(fileSize<<8)|sizeData[i];

    string fileName;

    if(type==1)
        fileName="received_audio.mp3";
    else if(type==2)
        fileName="received_video.mp4";
    else
    {
        cout<<"Invalid file type!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Receiving "<<fileName<<"..."<<endl;
    cout<<"File size: "<<fileSize<<" bytes"<<endl;

    ofstream file(fileName,ios::binary);

    if(!file)
    {
        char result=0;
        sendAll(client,&result,1);
        cout<<"File creation failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char buffer[1024];
    bool success=true;

    while(fileSize>0)
    {
        int amount=fileSize>1024?1024:(int)fileSize;

        if(!recvAll(client,buffer,amount))
        {
            success=false;
            break;
        }

        file.write(buffer,amount);

        if(!file)
        {
            success=false;
            break;
        }

        fileSize-=amount;
    }

    file.close();

    char result=success?1:0;
    sendAll(client,&result,1);

    if(success)
        cout<<"File received successfully!"<<endl;
    else
        cout<<"File reception failed!"<<endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
