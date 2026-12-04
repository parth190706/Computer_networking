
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

    SOCKET sender=socket(AF_INET,SOCK_DGRAM,0);

    if(sender==INVALID_SOCKET)
    {
        cout<<"Socket creation failed!"<<endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    inet_pton(AF_INET,"127.0.0.1",&addr.sin_addr);

    DWORD timeout=1000;

    setsockopt(sender,SOL_SOCKET,SO_RCVTIMEO,
               (char*)&timeout,sizeof(timeout));

    int seq=0;
    string message;

    while(true)
    {
        cout<<"Enter message: ";
        getline(cin,message);

        if(message.size()>1022)
        {
            cout<<"Message is too long!"<<endl;
            continue;
        }

        string packet=to_string(seq)+"|"+message;
        bool received=false;

        for(int attempt=1;attempt<=5;attempt++)
        {
            cout<<"Sending Frame "<<seq
                <<" (Attempt "<<attempt<<")"<<endl;

            sendto(sender,packet.c_str(),packet.size(),0,
                   (sockaddr*)&addr,sizeof(addr));

            char ack[100];
            int addrSize=sizeof(addr);

            int n=recvfrom(sender,ack,sizeof(ack)-1,0,
                           (sockaddr*)&addr,&addrSize);

            if(n>0)
            {
                ack[n]='\0';

                string expectedAck="ACK|"+to_string(seq);

                if(string(ack)==expectedAck)
                {
                    cout<<"ACK "<<seq<<" received!"<<endl;
                    received=true;
                    break;
                }
            }

            cout<<"ACK not received. Retrying..."<<endl;
        }

        if(!received)
        {
            cout<<"Transmission failed after 5 attempts!"<<endl;
            break;
        }

        if(message=="exit")
        {
            cout<<"Session ended."<<endl;
            break;
        }

        seq=1-seq;
    }

    closesocket(sender);
    WSACleanup();

    return 0;
}
