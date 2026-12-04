
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET serverSocket=socket(AF_INET,SOCK_DGRAM,0);

    sockaddr_in server,client;
    server.sin_family=AF_INET;
    server.sin_port=htons(8080);
    server.sin_addr.s_addr=INADDR_ANY;

    bind(serverSocket,(sockaddr*)&server,sizeof(server));

    int clientSize=sizeof(client);
    int expected=0;
    char buffer[1024];

    cout<<"Go-Back-N Receiver Started"<<endl;

    while(true)
    {
        int bytes=recvfrom(serverSocket,buffer,sizeof(buffer)-1,0,(sockaddr*)&client,&clientSize);

        if(bytes==SOCKET_ERROR)
            continue;

        buffer[bytes]='\0';
        string packet=buffer;

        size_t pos=packet.find('|');

        if(pos==string::npos)
            continue;

        int seq=stoi(packet.substr(0,pos));

        if(seq==expected)
        {
            cout<<"Frame "<<seq<<" received successfully"<<endl;
            expected++;
        }
        else
        {
            cout<<"Frame "<<seq<<" discarded"<<endl;
        }

        string ack="A|"+to_string(expected-1);

        sendto(serverSocket,ack.c_str(),ack.size(),0,(sockaddr*)&client,clientSize);

        cout<<"ACK "<<expected-1<<" sent"<<endl;
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
