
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

    cout<<"Waiting for the client to connect..."<<endl;

    client=accept(server,NULL,NULL);

    if(client==INVALID_SOCKET)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char msg[14]={0};

    if(!recvAll(client,msg,14))
    {
        cout<<"Message reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Client says: "<<msg<<endl;

    string reply="Hello Client!";

    if(!sendAll(client,reply.c_str(),reply.length()+1))
    {
        cout<<"Reply sending failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout<<"Hello message exchanged!"<<endl;

    char fileStatus=0;

    if(!recvAll(client,&fileStatus,1))
    {
        cout<<"File status reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if(fileStatus!=1)
    {
        cout<<"Client could not open the file!"<<endl;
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

    cout<<"Receiving file of "<<fileSize<<" bytes..."<<endl;

    ofstream file("received.txt",ios::binary);

    if(!file)
    {
        cout<<"File creation failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    char buffer[1024];

    while(fileSize>0)
    {
        int amount=fileSize>1024?1024:(int)fileSize;

        if(!recvAll(client,buffer,amount))
        {
            cout<<"File reception failed!"<<endl;
            file.close();
            closesocket(client);
            closesocket(server);
            WSACleanup();
            return 1;
        }

        file.write(buffer,amount);

        if(!file)
        {
            cout<<"File writing failed!"<<endl;
            file.close();
            closesocket(client);
            closesocket(server);
            WSACleanup();
            return 1;
        }

        fileSize-=amount;
    }

    cout<<"File received successfully!"<<endl;

    file.close();
    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
