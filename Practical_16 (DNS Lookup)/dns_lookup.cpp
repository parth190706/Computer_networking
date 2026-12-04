
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    int choice;
    string address;

    while(true)
    {
        cout<<"\n=== DNS LOOKUP ==="<<endl;
        cout<<"1.Domain Name to IP Address"<<endl;
        cout<<"2 IP Address to Hostname"<<endl;
        cout<<"3 Exit"<<endl;
        cout<<"Enter your choice: ";
        cin>>choice;

        if(choice==1)
        {
            cout<<"Enter domain name: ";
            cin>>address;

            addrinfo hints={0};
            addrinfo *result=NULL;

            hints.ai_family=AF_INET;
            hints.ai_socktype=SOCK_STREAM;

            int status=getaddrinfo(address.c_str(),NULL,&hints,&result);

            if(status==0)
            {
                cout<<"IP Addresses:"<<endl;

                for(addrinfo *p=result;p!=NULL;p=p->ai_next)
                {
                    sockaddr_in *ip=(sockaddr_in*)p->ai_addr;
                    char ipAddress[INET_ADDRSTRLEN];

                    inet_ntop(AF_INET,&ip->sin_addr,ipAddress,sizeof(ipAddress));

                    cout<<ipAddress<<endl;
                }

                freeaddrinfo(result);
            }
            else
            {
                cout<<"Domain lookup failed"<<endl;
            }
        }
        else if(choice==2)
        {
            cout<<"Enter IP address: ";
            cin>>address;

            sockaddr_in server;
            server.sin_family=AF_INET;
            server.sin_port=0;

            int status=InetPtonA(AF_INET,address.c_str(),&server.sin_addr);

            if(status==1)
            {
                char hostname[NI_MAXHOST];

                status=getnameinfo((sockaddr*)&server,sizeof(server),hostname,sizeof(hostname),NULL,0,NI_NAMEREQD);

                if(status==0)
                {
                    cout<<"Hostname: "<<hostname<<endl;
                }
                else
                {
                    cout<<"Reverse DNS lookup failed"<<endl;
                }
            }
            else
            {
                cout<<"Invalid IP address"<<endl;
            }
        }
        else if(choice==3)
        {
            cout<<"Exiting DNS Lookup"<<endl;
            break;
        }
        else
        {
            cout<<"Invalid choice"<<endl;
        }
    }

    WSACleanup();
    return 0;
}
