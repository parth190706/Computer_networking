
#include<iostream>
#include<cmath>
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

    SOCKET server,client;
    server=socket(AF_INET,SOCK_STREAM,0);

    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8080);
    addr.sin_addr.s_addr=INADDR_ANY;

    bind(server,(sockaddr*)&addr,sizeof(addr));
    listen(server,1);

    cout<<"Waiting for client..."<<endl;

    client=accept(server,NULL,NULL);

    if(client==INVALID_SOCKET)
    {
        closesocket(server);
        WSACleanup();
        return 1;
    }

    int mode,operation,status=0;
    double a,b,result=0;

    if(!recvAll(client,(char*)&mode,sizeof(mode)) ||
       !recvAll(client,(char*)&operation,sizeof(operation)) ||
       !recvAll(client,(char*)&a,sizeof(a)) ||
       !recvAll(client,(char*)&b,sizeof(b)))
    {
        cout<<"Data reception failed!"<<endl;
        closesocket(client);
        closesocket(server);
        WSACleanup();
        return 1;
    }

    if(mode==1)
    {
        if(operation==1)
            result=a+b;
        else if(operation==2)
            result=a-b;
        else if(operation==3)
            result=a*b;
        else if(operation==4)
        {
            if(b==0)
                status=1;
            else
                result=a/b;
        }
        else
            status=2;
    }
    else if(mode==2)
    {
        double angle=a*3.141592653589793/180.0;

        if(operation==1)
            result=sin(angle);
        else if(operation==2)
            result=cos(angle);
        else if(operation==3)
        {
            if(fabs(cos(angle))<1e-10)
                status=3;
            else
                result=tan(angle);
        }
        else
            status=2;
    }
    else
        status=2;

    if(!sendAll(client,(char*)&status,sizeof(status)) ||
       !sendAll(client,(char*)&result,sizeof(result)))
    {
        cout<<"Result sending failed!"<<endl;
    }
    else if(status==0)
    {
        cout<<"Result sent: "<<result<<endl;
    }
    else
    {
        cout<<"Invalid operation or calculation error!"<<endl;
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
