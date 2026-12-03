
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

char decode(string s){
    int code[13]={0};
    int pos[8]={3,5,6,7,9,10,11,12};

    for(int i=1;i<=12;i++)
        code[i]=s[i-1]-'0';

    int p1=(code[1]+code[3]+code[5]+code[7]+code[9]+code[11])%2;
    int p2=(code[2]+code[3]+code[6]+code[7]+code[10]+code[11])%2;
    int p4=(code[4]+code[5]+code[6]+code[7]+code[12])%2;
    int p8=(code[8]+code[9]+code[10]+code[11]+code[12])%2;

    int error=p1+p2*2+p4*4+p8*8;

    cout<<"Received: "<<s;

    if(error>=1&&error<=12){
        cout<<" | Error at position: "<<error;
        code[error]=1-code[error];
    }
    else if(error==0){
        cout<<" | No error";
    }
    else{
        cout<<" | Invalid syndrome";
    }

    string fixed="";
    for(int i=1;i<=12;i++)
        fixed+=char('0'+code[i]);

    cout<<" | Corrected: "<<fixed;

    int value=0;
    for(int i=0;i<8;i++)
        value=value*2+code[pos[i]];

    cout<<" | Character: "<<char(value)<<endl;

    return char(value);
}

int main(){
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET server=socket(AF_INET,SOCK_STREAM,0);

    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(5000);
    addr.sin_addr.s_addr=INADDR_ANY;

    bind(server,(sockaddr*)&addr,sizeof(addr));
    listen(server,1);

    cout<<"Waiting for sender..."<<endl;

    SOCKET client=accept(server,NULL,NULL);

    string data="";
    char buffer[1024];
    int n;

    while((n=recv(client,buffer,sizeof(buffer),0))>0)
        data.append(buffer,n);

    cout<<"\nDecoding received data:\n";

    string message="";

    for(int i=0;i+12<=data.length();i+=12){
        string temp=data.substr(i,12);
        char ch=decode(temp);
        message+=ch;
    }

    cout<<"\nFinal Message: "<<message<<endl;

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
