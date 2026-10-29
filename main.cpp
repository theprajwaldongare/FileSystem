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
    if (output.empty()) {
        return "";
    }

    return output + "\n";
}

string ls_l(FSNode* currentDir) {
    string output = "";

    int total_size = 0;
    for (const auto& [key, value] : currentDir->children) {
        total_size += value->size;
    }
    output += "total " + to_string(total_size / 1024) + "\n"; 

    for (const auto& [key, value] : currentDir->children) {

        string permissions = (value->type == DIR_TYPE) ? "drwxr-xr-x" : "-rw-r--r--";
        
        string linksOwnerGroup = " 1 user user "; // 1 as its in RAM only 
        
        string sizeStr = to_string(value->size);
        while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 

        output += permissions + linksOwnerGroup + sizeStr + " " + value->creationTime + " " + key + "\n";
    }

    if (output == "total 0\n") return ""; 

    return output;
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

string cd(FSNode*& currentDir,string folderName){
    // either in root or child
    if(folderName=="../" || folderName==".."){
        if(currentDir->parent!=nullptr){
            currentDir=currentDir->parent;
        }
    } else if (folderName==" " || folderName==""){
        while(currentDir->name!="/"){
            currentDir=currentDir->parent;
        }
    } else{
        auto it = currentDir->children.find(folderName);

        if(it != currentDir->children.end()){
            if(it->second->type==DIR_TYPE){
                currentDir=it->second;
            }else{
                return "cd: not a directory\n";
            }
        } else{
            return "cd: No such directory\n";
        }
    }

    
    return "";
}

string rm(FSNode* currentDir, string targetName, bool isRec){
    auto it = currentDir->children.find(targetName);

    if(it==currentDir->children.end()){
        return "rm: cannot remove '" + targetName + "': No such file\n";
    }

    FSNode* targetNode = it->second;

    if(targetNode->type == DIR_TYPE && !isRec){
        // rm only remove files
        return "rm: cannot remove '" + targetName + "': Is a directory\n";
    }

    delete targetNode;

    currentDir->children.erase(it);

    return "";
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

            if(arg=="-l"){
                response=ls_l(currentDir);
            } else{
                response=ls(currentDir);
            }

        } else if(command=="pwd"){
            response=pwd(currentDir);

        } else if(command=="touch"){

            if(arg.empty()){
                response="touch: missing file name\n";
            }else{
                response=touch(currentDir,arg);
            }

        } else if(command=="cd"){
            response=cd(currentDir,arg);

        } else if (command == "rm") {
            if (arg == "-rf") {
                string targetFolder;
                ss >> targetFolder; 
                
                if (targetFolder.empty()) {
                    response = "rm: missing operand\n";
                } else {
                    response = rm(currentDir, targetFolder, true);
                }
            } else {
                if (arg.empty()) {
                    response = "rm: missing operand\n";
                } else {
                    response = rm(currentDir, arg, false);
                }
            }
        }

         else{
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