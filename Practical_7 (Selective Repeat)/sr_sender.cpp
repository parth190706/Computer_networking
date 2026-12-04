
#include <iostream>
#include <winsock2.h>
#include <string>
#include <vector>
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

    int totalFrames,lostFrame;
    int windowSize=4;

    cout<<"Enter total number of frames: ";
    cin>>totalFrames;

    cout<<"Enter frame number to simulate loss (0 for none): ";
    cin>>lostFrame;

    if(totalFrames<=0 || lostFrame<0 || lostFrame>totalFrames)
    {
        cout<<"Invalid input"<<endl;
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    DWORD timeout=2000;
    setsockopt(clientSocket,SOL_SOCKET,SO_RCVTIMEO,(char*)&timeout,sizeof(timeout));

    vector<bool> acknowledged(totalFrames,false);
    vector<bool> sentOnce(totalFrames,false);
    int base=0;
    char buffer[1024];

    cout<<"Selective Repeat Sender Started"<<endl;

    while(base<totalFrames)
    {
        int limit=base+windowSize;

        if(limit>totalFrames)
            limit=totalFrames;

        for(int i=base;i<limit;i++)
        {
            if(!acknowledged[i] && !(i+1==lostFrame && !sentOnce[i]))
            {
                string packet="D|"+to_string(i)+"|Frame-"+to_string(i+1);
                sendto(clientSocket,packet.c_str(),packet.size(),0,(sockaddr*)&server,sizeof(server));
                cout<<"Frame "<<i+1<<" sent"<<endl;
                sentOnce[i]=true;
            }
            else if(i+1==lostFrame && !sentOnce[i])
            {
                cout<<"Frame "<<i+1<<" intentionally lost"<<endl;
                sentOnce[i]=true;
            }
        }

        while(true)
        {
            int bytes=recvfrom(clientSocket,buffer,sizeof(buffer)-1,0,NULL,NULL);

            if(bytes==SOCKET_ERROR)
                break;

            buffer[bytes]='\0';
            string ack=buffer;

            if(ack.find("A|")==0)
            {
                int seq=stoi(ack.substr(2));

                if(seq>=0 && seq<totalFrames && !acknowledged[seq])
                {
                    acknowledged[seq]=true;
                    cout<<"ACK for frame "<<seq+1<<" received"<<endl;
                }
            }
        }

        while(base<totalFrames && acknowledged[base])
            base++;

        if(base<totalFrames)
        {
            bool missing=false;

            for(int i=base;i<limit;i++)
            {
                if(!acknowledged[i])
                    missing=true;
            }

            if(missing)
            {
                cout<<"Timeout: retransmitting unacknowledged frames"<<endl;

                for(int i=base;i<limit;i++)
                {
                    if(!acknowledged[i])
                    {
                        string packet="D|"+to_string(i)+"|Frame-"+to_string(i+1);
                        sendto(clientSocket,packet.c_str(),packet.size(),0,(sockaddr*)&server,sizeof(server));
                        cout<<"Frame "<<i+1<<" retransmitted"<<endl;
                    }
                }
            }
        }
    }

    cout<<"All frames acknowledged successfully"<<endl;

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}
