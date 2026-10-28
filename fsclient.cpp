#include <iostream>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

using namespace std;

const char* SOCKET_PATH = "/tmp/fs_socket";

int main(){

    int clientSocket = socket(AF_UNIX,SOCK_STREAM,0);

    struct sockaddr_un server_addr;
    server_addr.sun_family=AF_UNIX;
    strcpy(server_addr.sun_path,SOCKET_PATH);

    if(connect(clientSocket,(struct sockaddr*)&server_addr,sizeof(server_addr))==-1){
        cout << "Error: Server is not running! Start fsserver first.\n";
        return 1;
    }

    cout << "Connected to File System Server...\n";

    string input;
    char buffer[1024];

    while(true){
        cout<< "fs> ";
        getline(cin,input);

        if(input=="exit") break;
        if(input.empty()) continue;

        write(clientSocket,input.c_str(),input.length());

        memset(buffer,0,sizeof(buffer));
        read(clientSocket,buffer,sizeof(buffer));

        string serverReply(buffer);

        if(serverReply != "SILENT"){
            cout<<serverReply;
        }

        // cout << buffer << "\n";
    }






    close(clientSocket);
    return 0;
}