
#include<iostream>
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
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET client;
    client=socket(AF_INET,SOCK_STREAM,0);

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    inet_pton(AF_INET,"127.0.0.1",&addr.sin_addr);

    if(connect(client,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR)
    {
        cout<<"Connection failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    int mode,operation,status;
    double a,b=0,result;

    cout<<"1. Arithmetic Calculator"<<endl;
    cout<<"2. Trigonometric Calculator"<<endl;
    cout<<"Enter choice: ";
    cin>>mode;

    if(mode==1)
    {
        cout<<"1. Addition"<<endl;
        cout<<"2. Subtraction"<<endl;
        cout<<"3. Multiplication"<<endl;
        cout<<"4. Division"<<endl;
        cout<<"Enter operation: ";
        cin>>operation;

        cout<<"Enter two numbers: ";
        cin>>a>>b;
    }
    else if(mode==2)
    {
        cout<<"1. Sine"<<endl;
        cout<<"2. Cosine"<<endl;
        cout<<"3. Tangent"<<endl;
        cout<<"Enter operation: ";
        cin>>operation;

        cout<<"Enter angle in degrees: ";
        cin>>a;
    }
    else
    {
        cout<<"Invalid choice!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    if(!sendAll(client,(char*)&mode,sizeof(mode)) ||
       !sendAll(client,(char*)&operation,sizeof(operation)) ||
       !sendAll(client,(char*)&a,sizeof(a)) ||
       !sendAll(client,(char*)&b,sizeof(b)))
    {
        cout<<"Data sending failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    if(!recvAll(client,(char*)&status,sizeof(status)) ||
       !recvAll(client,(char*)&result,sizeof(result)))
    {
        cout<<"Result reception failed!"<<endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    if(status==0)
        cout<<"Result: "<<result<<endl;
    else if(status==1)
        cout<<"Error: Division by zero!"<<endl;
    else if(status==2)
        cout<<"Error: Invalid operation!"<<endl;
    else if(status==3)
        cout<<"Error: Tangent is undefined for this angle!"<<endl;

    closesocket(client);
    WSACleanup();

    return 0;
}
