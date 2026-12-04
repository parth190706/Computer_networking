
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

    string ip;
    cout<<"Enter receiver IP address (127.0.0.1 for same PC): ";
    cin>>ip;

    server.sin_addr.s_addr=inet_addr(ip.c_str());

    char ch;
    cout<<"Enter a 7-bit ASCII character: ";
    cin>>ch;

    if((unsigned char)ch>127)
    {
        cout<<"Enter a valid 7-bit ASCII character"<<endl;
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    int code[12]={0};
    int j=0;

    for(int i=1;i<=11;i++)
    {
        if(i==1 || i==2 || i==4 || i==8)
            continue;

        code[i]=(ch>>(6-j))&1;
        j++;
    }

    int parityPos[4]={1,2,4,8};

    for(int p=0;p<4;p++)
    {
        int count=0;

        for(int i=1;i<=11;i++)
        {
            if((i&parityPos[p])!=0 && i!=parityPos[p])
                count=count+code[i];
        }

        code[parityPos[p]]=count%2;
    }

    string message="";

    for(int i=1;i<=11;i++)
        message=message+to_string(code[i]);

    cout<<"Original ASCII character: "<<ch<<endl;
    cout<<"Generated Hamming Code: "<<message<<endl;

    int choice;
    cout<<"Do you want to introduce an error? (1=Yes, 0=No): ";
    cin>>choice;

    if(choice==1)
    {
        int position;
        cout<<"Enter bit position to corrupt (1-11): ";
        cin>>position;

        if(position<1 || position>11)
        {
            cout<<"Invalid bit position"<<endl;
            closesocket(clientSocket);
            WSACleanup();
            return 0;
        }

        code[position]=1-code[position];

        message="";

        for(int i=1;i<=11;i++)
            message=message+to_string(code[i]);

        cout<<"Corrupted Hamming Code: "<<message<<endl;
    }

    sendto(clientSocket,message.c_str(),message.size(),0,(sockaddr*)&server,sizeof(server));

    cout<<"Hamming code sent successfully"<<endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
