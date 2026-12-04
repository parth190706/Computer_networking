
#include<iostream>
#include<string>
#include<winsock2.h>
#include<ws2tcpip.h>
using namespace std;

int main()
{
    WSADATA wsa;

    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)
    {
        cout<<"Winsock initialization failed!"<<endl;
        return 1;
    }

    SOCKET receiver=socket(AF_INET,SOCK_DGRAM,0);

    if(receiver==INVALID_SOCKET)
    {
        cout<<"Socket creation failed!"<<endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{},client{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    addr.sin_addr.s_addr=INADDR_ANY;

    if(bind(receiver,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)
    {
        cout<<"Bind failed!"<<endl;
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    cout<<"Receiver is waiting for frames..."<<endl;

    int expected=0;
    char buffer[1025];

    while(true)
    {
        int clientSize=sizeof(client);

        int n=recvfrom(receiver,buffer,1024,0,
                       (sockaddr*)&client,&clientSize);

        if(n<3)
            continue;

        buffer[n]='\0';

        if(buffer[0]<'0'||buffer[0]>'1'||buffer[1]!='|')
            continue;

        int seq=buffer[0]-'0';
        string message=buffer+2;

        if(seq==expected)
        {
            cout<<"Received Frame "<<seq<<": "<<message<<endl;
            expected=1-expected;
        }
        else
        {
            cout<<"Duplicate Frame "<<seq<<" received"<<endl;
        }

        string ack="ACK|"+to_string(seq);

        sendto(receiver,ack.c_str(),ack.size(),0,
               (sockaddr*)&client,clientSize);

        cout<<"Sent ACK "<<seq<<endl;
    }

    closesocket(receiver);
    WSACleanup();

    return 0;
}
