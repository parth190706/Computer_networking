
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string encode(char ch){
    int code[13]={0};
    int pos[8]={3,5,6,7,9,10,11,12};
    int value=(unsigned char)ch;
    int divisor=128;

    for(int i=0;i<8;i++){
        code[pos[i]]=(value/divisor)%2;
        divisor=divisor/2;
    }

    code[1]=(code[3]+code[5]+code[7]+code[9]+code[11])%2;
    code[2]=(code[3]+code[6]+code[7]+code[10]+code[11])%2;
    code[4]=(code[5]+code[6]+code[7]+code[12])%2;
    code[8]=(code[9]+code[10]+code[11]+code[12])%2;

    string result="";
    for(int i=1;i<=12;i++)
        result+=char('0'+code[i]);

    return result;
}

int main(){
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    string ip,message;
    int error;

    cout<<"Enter Receiver IP: ";
    cin>>ip;
    cin.ignore();

    cout<<"Enter message: ";
    getline(cin,message);

    string data="";

    for(int i=0;i<message.length();i++){
        string temp=encode(message[i]);
        cout<<message[i]<<" -> "<<temp<<endl;
        data+=temp;
    }

    cout<<"Enter error position (1-12), 0 for no error: ";
    cin>>error;

    if(error>=1&&error<=12&&data.length()>=12){
        int index=error-1;
        if(data[index]=='0')
            data[index]='1';
        else
            data[index]='0';
    }

    SOCKET s=socket(AF_INET,SOCK_STREAM,0);

    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(5000);
    addr.sin_addr.s_addr=inet_addr(ip.c_str());

    if(connect(s,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR){
        cout<<"Connection failed!"<<endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    send(s,data.c_str(),(int)data.length(),0);
    cout<<"Sent data: "<<data<<endl;

    closesocket(s);
    WSACleanup();

    return 0;
}
