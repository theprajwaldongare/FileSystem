#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "fs_node.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <sstream>

using namespace std;

const char* SocketPath = "/tmp/fs_socket";

string mkdir(FSNode* currentDir,string dirName){
    
    // location or maybe name ..but where the slash? like /home?? or only home entered by user?

    if(currentDir->children.find(dirName) != currentDir->children.end()){
        return "mkdir: cannot create directory '" + dirName + "': already exists\n";
    }

    FSNode* newFolder = new FSNode(dirName,DIR_TYPE,currentDir);

    // add new folder to parent 
    currentDir->children[dirName] = newFolder;

    return "";
}

string touch(FSNode* currentDir, string fileName){
    if(currentDir->children.find(fileName) != currentDir->children.end()){
        return "touch: cannot create file '" + fileName + "': already exists\n";
    }

    FSNode* newFile = new FSNode(fileName,FILE_TYPE,currentDir);

    currentDir->children[fileName] = newFile;

    return "";
}

string ls(FSNode* currentDir){
    string output = "";

    for (const auto& [key, value] : currentDir->children) {
        output += key + "  ";
    }

    return output + "\n";
}

string pwd(FSNode* currentDir){

    if (currentDir->name == "/") {
        return "/\n";
    }

    vector<string> result;
    FSNode* temp = currentDir;

    while(temp!=nullptr && temp->name != "/"){
        result.push_back(temp->name);
        temp = temp->parent;
    }
    reverse(result.begin(), result.end());

    string output = "";

    for(int i=0;i<result.size();i++){
        output += "/" + result[i];
    }

    return output + "\n";

}

int main() {
    
    FSNode* root = new FSNode("/", DIR_TYPE);
    FSNode* currentDir = root;

    int serverFd = socket(AF_UNIX,SOCK_STREAM,0);

    unlink(SocketPath);

    struct sockaddr_un server_addr;
    server_addr.sun_family = AF_UNIX;
    strcpy(server_addr.sun_path,SocketPath);

    bind(serverFd,(struct sockaddr*)&server_addr, sizeof(server_addr));

    listen(serverFd,5);

    cout << "[Server] Listening on " << SocketPath << "...\n";

    int clientSocket = accept(serverFd,NULL,NULL);
    cout << "[Server] A client shell connected\n";

    char buffer[1024];
    while(true){
        memset(buffer,0,sizeof(buffer));

        int bytesRead = read(clientSocket,buffer,sizeof(buffer));
        // if(bytesRead<=0) break;
        if (bytesRead <= 0) {
            cout << "[Server] Client disconnected.\n";
            break; 
        }

        string raw_input(buffer);

        stringstream ss(raw_input);
        string command;
        string arg;

        ss >> command;
        ss >> arg;

        string response = "";

        if(command=="mkdir"){
            if(arg.empty()){
                response="mkdir: missing operand\n";
            }else{
                response=mkdir(currentDir,arg);
            }
        } else if(command=="ls"){
            response=ls(currentDir);
        } else if(command=="pwd"){
            response=pwd(currentDir);
        } else if(command=="touch"){
            if(arg.empty()){
                response="touch: missing file name\n";
            }else{
                response=touch(currentDir,arg);
            }
        } else{
            response="Command not found: " + command + "\n";
        }

        if (response == "") {
        response = "SILENT"; 
        }

        write(clientSocket, response.c_str(), response.length());

        // string command(buffer);
        // cout << "[Server] Received command: " << command << "\n";

        // // TODO:

        // string response = "Server executed: " + command;
        // write(clientSocket,response.c_str(),response.length());
    }

    

    // string output = mkdir(currentDirectory,"documents");
    // string outputnext = mkdir(currentDirectory,"images");
    
    // if (output != "") {
    //     cout << output;
    // }else {
    //     cout << "Folder created \n";
    // }
    // cout << ls(currentDirectory);
    // cout << pwd(currentDirectory);

    close(clientSocket);
    close(serverFd);
    unlink(SocketPath);
    return 0;
}