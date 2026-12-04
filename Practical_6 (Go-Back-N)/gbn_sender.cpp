
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET clientSocket=socket(AF_INET,SOCK_DGRAM,0);

    sockaddr_in server;
    server.sin_family=AF_INET;
    server.sin_port=htons(8080);
    server.sin_addr.s_addr=inet_addr("127.0.0.1");

    int totalFrames,windowSize,lostFrame;

    cout<<"Enter total number of frames: ";
    cin>>totalFrames;

    cout<<"Enter window size: ";
    cin>>windowSize;

    cout<<"Enter frame number to simulate loss (0 for none): ";
    cin>>lostFrame;

    if(totalFrames<=0 || windowSize<=0 || lostFrame<0 || lostFrame>totalFrames)
    {
        cout<<"Invalid input"<<endl;
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    DWORD timeout=2000;
    setsockopt(clientSocket,SOL_SOCKET,SO_RCVTIMEO,(char*)&timeout,sizeof(timeout));

    int base=0;
    int nextSeq=0;
    bool dropped=false;
    char buffer[1024];

    cout<<"Go-Back-N Sender Started"<<endl;

    while(base<totalFrames)
    {
        while(nextSeq<base+windowSize && nextSeq<totalFrames)
        {
            if(nextSeq+1==lostFrame && !dropped)
            {
                cout<<"Frame "<<nextSeq+1<<" intentionally lost"<<endl;
                dropped=true;
            }
            else
            {
                string packet=to_string(nextSeq)+"|Frame-"+to_string(nextSeq+1);
                sendto(clientSocket,packet.c_str(),packet.size(),0,(sockaddr*)&server,sizeof(server));
                cout<<"Frame "<<nextSeq+1<<" sent"<<endl;
            }

            nextSeq++;
        }

        int bytes=recvfrom(clientSocket,buffer,sizeof(buffer)-1,0,NULL,NULL);

        if(bytes==SOCKET_ERROR)
        {
            cout<<"Timeout! Retransmitting frames from "<<base+1<<endl;
            nextSeq=base;
        }
        else
        {
            buffer[bytes]='\0';
            string ack=buffer;

            size_t pos=ack.find('|');

            if(pos!=string::npos)
            {
                int ackNo=stoi(ack.substr(pos+1));

                if(ackNo>=base && ackNo<nextSeq)
                {
                    cout<<"ACK "<<ackNo+1<<" received"<<endl;
                    base=ackNo+1;
                }
            }
        }
    }

    cout<<"All frames transmitted successfully"<<endl;

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}
