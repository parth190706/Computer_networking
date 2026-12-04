
#include <iostream>
#include <winsock2.h>
#include <string>
#include <set>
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
    int windowSize=4;
    set<int> received;
    char buffer[1024];

    cout<<"Selective Repeat Receiver Started"<<endl;

    while(true)
    {
        int bytes=recvfrom(serverSocket,buffer,sizeof(buffer)-1,0,(sockaddr*)&client,&clientSize);

        if(bytes==SOCKET_ERROR)
            continue;

        buffer[bytes]='\0';
        string packet=buffer;

        size_t first=packet.find('|');
        size_t second=packet.find('|',first+1);

        if(first==string::npos || second==string::npos)
            continue;

        string type=packet.substr(0,first);
        int seq=stoi(packet.substr(first+1,second-first-1));

        if(type=="D")
        {
            if(seq>=expected && seq<expected+windowSize)
            {
                if(received.find(seq)==received.end())
                {
                    received.insert(seq);
                    cout<<"Frame "<<seq+1<<" received and buffered"<<endl;
                }
                else
                {
                    cout<<"Duplicate frame "<<seq+1<<" received"<<endl;
                }

                while(received.find(expected)!=received.end())
                {
                    cout<<"Frame "<<expected+1<<" delivered"<<endl;
                    expected++;
                }
            }
            else if(seq<expected)
            {
                cout<<"Duplicate frame "<<seq+1<<" received"<<endl;
            }

            string ack="A|"+to_string(seq);
            sendto(serverSocket,ack.c_str(),ack.size(),0,(sockaddr*)&client,clientSize);

            cout<<"ACK for frame "<<seq+1<<" sent"<<endl;
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
