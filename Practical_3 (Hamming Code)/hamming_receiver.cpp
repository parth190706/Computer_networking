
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

    char buffer[100];
    int clientSize=sizeof(client);

    cout<<"Hamming Code Receiver Started"<<endl;
    cout<<"Waiting for data..."<<endl;

    int bytes=recvfrom(serverSocket,buffer,sizeof(buffer)-1,0,(sockaddr*)&client,&clientSize);

    if(bytes==11)
    {
        buffer[bytes]='\0';
        string message=buffer;
        int code[12]={0};

        bool valid=true;

        for(int i=1;i<=11;i++)
        {
            if(message[i-1]!='0'&&message[i-1]!='1')
                valid=false;

            code[i]=message[i-1]-'0';
        }

        if(!valid)
        {
            cout<<"Invalid data received"<<endl;
        }
        else
        {
            cout<<"Received Hamming Code: "<<message<<endl;

            int parityPos[4]={1,2,4,8};
            int errorPos=0;

            for(int p=0;p<4;p++)
            {
                int count=0;

                for(int i=1;i<=11;i++)
                {
                    if((i&parityPos[p])!=0)
                        count=count+code[i];
                }

                if(count%2!=0)
                    errorPos=errorPos+parityPos[p];
            }

            if(errorPos==0)
            {
                cout<<"No error detected"<<endl;
            }
            else if(errorPos<=11)
            {
                cout<<"Error detected at bit position: "<<errorPos<<endl;

                code[errorPos]=1-code[errorPos];

                cout<<"Error corrected successfully"<<endl;
            }
            else
            {
                cout<<"Error position is outside the code length"<<endl;
            }

            string corrected="";

            for(int i=1;i<=11;i++)
                corrected=corrected+to_string(code[i]);

            cout<<"Corrected Hamming Code: "<<corrected<<endl;

            int value=0;

            for(int i=1;i<=11;i++)
            {
                if(i==1 || i==2 || i==4 || i==8)
                    continue;

                value=value*2+code[i];
            }

            cout<<"Recovered ASCII Character: "<<char(value)<<endl;
        }
    }
    else
    {
        cout<<"Invalid Hamming code received"<<endl;
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
