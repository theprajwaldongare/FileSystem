#include <iostream>
#include <string>
#include <cstring>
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
        cout << "Error: Server is not running, Start fsserver first.\n";
        return 1;
    }

    cout << "Connected to File System Server...\n";

    string input;
    char buffer[1024];

    while(true){

        // for showing ..changing address due to cd ... 
        write(clientSocket,"pwd",3);
        memset(buffer,0,sizeof(buffer));
        read(clientSocket,buffer,sizeof(buffer));

        string path(buffer);
        if(!path.empty() && path.back() == '\n'){
            path.pop_back();
        }

        // cout<<"fs: "<<path<<"$ ";
        
        // colorful 
        // cout << "\033[1;32m@fs:\033[0m\033[1;34m" << path << "\033[0m$ ";

        if(isatty(STDOUT_FILENO)){
            cout << "\033[1;32muser@fs:\033[0m\033[1;34m" << path << "\033[0m$ ";
        } else {
            // for auto output to some txt file... nothing so that it doesn't look like a prompt in the file
            cout << "";
            // cout << "@fs:" << path << "$ ";
        }

        // cout<< "fs> ";
        // getline(cin,input);
        if (!getline(cin, input)) break; // for handling EOF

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