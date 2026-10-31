#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "fs_node.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <sstream>
#include <thread>
#include <mutex>
#include <csignal>
#include <cstdlib> 
#include <fcntl.h> 

using namespace std;

const char* SocketPath = "/tmp/fs_socket";

mutex fsLock; 
FSNode* root = nullptr;

// string mkdir(FSNode* currentDir,string dirName){
    
//     // location or maybe name ..but where the slash? like /home?? or only home entered by user?

//     if(currentDir->children.find(dirName) != currentDir->children.end()){
//         return "mkdir: cannot create directory '" + dirName + "': already exists\n";
//     }

//     FSNode* newFolder = new FSNode(dirName,DIR_TYPE,currentDir);

//     // add new folder to parent 
//     currentDir->children[dirName] = newFolder;

//     return "";
// }

string mkdir(FSNode* currentDir, string path) {
    if (path.empty()) return "mkdir: missing operand\n";

    FSNode* traverseDir = currentDir;

    if (path[0] == '/') {
        traverseDir = root; 
    }

    stringstream ss(path);
    string part;
    vector<string> pathParts;

    while (getline(ss, part, '/')) {
        if (!part.empty()) {
            pathParts.push_back(part);
        }
    }

    if (pathParts.empty()) return "";

    for (size_t i = 0; i < pathParts.size() - 1; i++) {
        string currentPart = pathParts[i];
        
        if (traverseDir->children.find(currentPart) != traverseDir->children.end()) {
            if (traverseDir->children[currentPart]->type == DIR_TYPE) {
                traverseDir = traverseDir->children[currentPart];
            } else {
                return "mkdir: cannot create directory '" + path + "': Not a directory\n";
            }
        } else {
            return "mkdir: cannot create directory '" + path + "': No such file or directory\n";
        }
    }

    string targetName = pathParts.back();
    
    if (traverseDir->children.find(targetName) != traverseDir->children.end()) {
        return "mkdir: cannot create directory '" + path + "': File exists\n";
    }

    FSNode* newFolder = new FSNode(targetName, DIR_TYPE, traverseDir);
    traverseDir->children[targetName] = newFolder;

    return "";
}

// string touch(FSNode* currentDir, string fileName){
//     if(currentDir->children.find(fileName) != currentDir->children.end()){
//         return "touch: cannot create file '" + fileName + "': already exists\n";
//     }

//     FSNode* newFile = new FSNode(fileName,FILE_TYPE,currentDir);

//     currentDir->children[fileName] = newFile;

//     return "";
// }

string touch(FSNode* currentDir, string path) {
    if (path.empty()) return "touch: missing file name\n";

    FSNode* traverseDir = currentDir;

    if (path[0] == '/') {
        traverseDir = root; 
    }

    stringstream ss(path);
    string part;
    vector<string> pathParts;

    while (getline(ss, part, '/')) {
        if (!part.empty()) {
            pathParts.push_back(part);
        }
    }

    if (pathParts.empty()) return "";

    // traverse for every folder except last
    for (size_t i = 0; i < pathParts.size() - 1; i++) {
        string currentPart = pathParts[i];
        
        if (traverseDir->children.find(currentPart) != traverseDir->children.end()) {
            if (traverseDir->children[currentPart]->type == DIR_TYPE) {
                traverseDir = traverseDir->children[currentPart];
            } else {
                return "touch: cannot touch '" + path + "': Not a directory\n";
            }
        } else {
            return "touch: cannot touch '" + path + "': No such file or directory\n";
        }
    }


    string targetName = pathParts.back();
    
    if (traverseDir->children.find(targetName) != traverseDir->children.end()) {
        return "touch: cannot create file '" + targetName + "': already exists\n";
    }

    FSNode* newFile = new FSNode(targetName, FILE_TYPE, traverseDir);
    traverseDir->children[targetName] = newFile;

    return "";
}

// string ls(FSNode* currentDir){
//     string output = "";

//     for (const auto& [key, value] : currentDir->children) {
//         output += key + "  ";
//     }
//     if (output.empty()) {
//         return "";
//     }

//     return output + "\n";
// }

// string ls_l(FSNode* currentDir) {
//     string output = "";

//     int total_size = 0;
//     for (const auto& [key, value] : currentDir->children) {
//         total_size += value->size;
//     }
//     output += "total " + to_string(total_size / 1024) + "\n"; 

//     for (const auto& [key, value] : currentDir->children) {

//         string permissions = (value->type == DIR_TYPE) ? "drwxr-xr-x" : "-rw-r--r--";
        
//         string linksOwnerGroup = " 1 user user "; // 1 as its in RAM only 
        
//         string sizeStr = to_string(value->size);
//         while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 

//         output += permissions + linksOwnerGroup + sizeStr + " " + value->creationTime + " " + key + "\n";
//     }

//     if (output == "total 0\n") return ""; 

//     return output;
// }

string ls(FSNode* currentDir, string path, bool showHeader) {
    FSNode* targetDir = currentDir;
    

    if (!path.empty()) {
        if (path[0] == '/') targetDir = root;
        stringstream ss(path);
        string part;
        while (getline(ss, part, '/')) {
            if (part.empty() || part == ".") continue;
            if (part == "..") {
                if (targetDir->parent != nullptr) targetDir = targetDir->parent;
                continue;
            }
            if (targetDir->children.find(part) != targetDir->children.end()) {
                if (targetDir->children[part]->type == FILE_TYPE) {
                    return path + "\n";
                }
                targetDir = targetDir->children[part];
            } else {
                return "ls: cannot access '" + path + "': No such file or directory\n";
            }
        }
    }


    string output = "";
    if (showHeader && !path.empty()) {
        output += path + ":\n";
    }

    for (const auto& [key, value] : targetDir->children) {
        output += key + "  ";
    }
    
    if (output.empty() && !showHeader) return "";
    if (output == path + ":\n") return output + "\n";

    return output + "\n";
}

string ls_l(FSNode* currentDir, string path, bool showHeader) {
    FSNode* targetDir = currentDir;
    
    if (!path.empty()) {
        if (path[0] == '/') targetDir = root;
        stringstream ss(path);
        string part;
        while (getline(ss, part, '/')) {
            if (part.empty() || part == ".") continue;
            if (part == "..") {
                if (targetDir->parent != nullptr) targetDir = targetDir->parent;
                continue;
            }
            if (targetDir->children.find(part) != targetDir->children.end()) {
                if (targetDir->children[part]->type == FILE_TYPE) {
                    
                    FSNode* f = targetDir->children[part];
                    string sizeStr = to_string(f->size);
                    while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 
                    return "-rw-r--r-- 1 user user " + sizeStr + " " + f->creationTime + " " + path + "\n";
                }
                targetDir = targetDir->children[part];
            } else {
                return "ls: cannot access '" + path + "': No such file or directory\n";
            }
        }
    }

    string output = "";
    if (showHeader && !path.empty()) {
        output += path + ":\n";
    }

    int total_size = 0;
    for (const auto& [key, value] : targetDir->children) {
        total_size += value->size;
    }
    output += "total " + to_string(total_size / 1024) + "\n"; 

    for (const auto& [key, value] : targetDir->children) {
        string permissions = (value->type == DIR_TYPE) ? "drwxr-xr-x" : "-rw-r--r--";
        string linksOwnerGroup = " 1 user user "; 
        string sizeStr = to_string(value->size);
        while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 
        output += permissions + linksOwnerGroup + sizeStr + " " + value->creationTime + " " + key + "\n";
    }

    if (output == "total 0\n" || output == path + ":\ntotal 0\n") return showHeader ? output + "\n" : ""; 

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

    for(size_t i=0;i<result.size();i++){
        output += "/" + result[i];
    }

    return output + "\n";

}

// string cd(FSNode*& currentDir,string folderName){
//     // either in parent root or child
//     if(folderName=="../" || folderName==".."){
//         if(currentDir->parent!=nullptr){
//             currentDir=currentDir->parent;
//         }
//     } else if (folderName==" " || folderName==""){
//         while(currentDir->name!="/"){
//             currentDir=currentDir->parent;
//         }
//     } else{
//         auto it = currentDir->children.find(folderName);

//         if(it != currentDir->children.end()){
//             if(it->second->type==DIR_TYPE){
//                 currentDir=it->second;
//             }else{
//                 return "cd: not a directory\n";
//             }
//         } else{
//             return "cd: No such directory\n";
//         }
//     }

    
//     return "";
// }

string cd(FSNode*& currentDir, string path) {

    if (path == " " || path == "" || path == "/") {
        currentDir = root; 
        return "";
    }

    FSNode* traverseDir = currentDir;
    
    if (path[0] == '/') {
        traverseDir = root;
    }

    stringstream ss(path);
    string part;
    vector<string> pathParts;

    while (getline(ss, part, '/')) {
        if (!part.empty()) {
            pathParts.push_back(part);
        }
    }


    for (size_t i = 0; i < pathParts.size(); i++) {
        string currentPart = pathParts[i];
        

        if (currentPart == ".") {
            continue; 
        } 

        else if (currentPart == "..") {
            if (traverseDir->parent != nullptr) {
                traverseDir = traverseDir->parent;
            }
        } 

        else {
            if (traverseDir->children.find(currentPart) != traverseDir->children.end()) {
                if (traverseDir->children[currentPart]->type == DIR_TYPE) {
                    traverseDir = traverseDir->children[currentPart];
                } else {
                    return "cd: " + path + ": Not a directory\n";
                }
            } else {
                return "cd: " + path + ": No such file or directory\n";
            }
        }
    }


    currentDir = traverseDir;
    
    return "";
}

// string rm(FSNode* currentDir, string targetName, bool isRec){
//     auto it = currentDir->children.find(targetName);

//     if(it==currentDir->children.end()){
//         return "rm: cannot remove '" + targetName + "': No such file\n";
//     }

//     FSNode* targetNode = it->second;

//     if(targetNode->type == DIR_TYPE && !isRec){
//         // rm only remove files
//         return "rm: cannot remove '" + targetName + "': Is a directory\n";
//     }

//     delete targetNode;

//     currentDir->children.erase(it);

//     return "";
// }

string rm(FSNode* currentDir, string path, bool isRec) {
    if (path.empty() || path == "/") {
        return "rm: cannot remove '" + path + "': Permission denied\n";
    }

    FSNode* traverseDir = currentDir;
    if (path[0] == '/') {
        traverseDir = root;
    }

    stringstream ss(path);
    string part;
    vector<string> pathParts;

    while (getline(ss, part, '/')) {
        if (!part.empty()) {
            pathParts.push_back(part);
        }
    }

    if (pathParts.empty()) return "";


    for (size_t i = 0; i < pathParts.size() - 1; i++) {
        string currentPart = pathParts[i];
        
        if (currentPart == ".") continue;
        if (currentPart == "..") {
            if (traverseDir->parent != nullptr) traverseDir = traverseDir->parent;
            continue;
        }

        if (traverseDir->children.find(currentPart) != traverseDir->children.end()) {
            if (traverseDir->children[currentPart]->type == DIR_TYPE) {
                traverseDir = traverseDir->children[currentPart];
            } else {
                return "rm: cannot remove '" + path + "': Not a directory\n";
            }
        } else {
            return "rm: cannot remove '" + path + "': No such file or directory\n";
        }
    }


    string targetName = pathParts.back();
    

    if (targetName == "." || targetName == "..") {
        return "rm: refusing to remove '.' or '..' directory\n";
    }

    auto it = traverseDir->children.find(targetName);
    if (it == traverseDir->children.end()) {
        return "rm: cannot remove '" + path + "': No such file or directory\n";
    }

    FSNode* targetNode = it->second;


    if (targetNode->type == DIR_TYPE && !isRec) {
        return "rm: cannot remove '" + path + "': Is a directory\n";
    }


    delete targetNode; 
    traverseDir->children.erase(it);

    return "";
}

void eachClient(int clientSocket) {
    
    FSNode* currentDir = root; 

    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));

        int bytesRead = read(clientSocket, buffer, sizeof(buffer));
        if (bytesRead <= 0) {
            cout << "[Server] A client disconnected.\n";
            break; 
        }

        string raw_input(buffer);
        stringstream ss(raw_input);
        string command, arg;
        ss >> command >> arg;

        string response = "";

        fsLock.lock(); 

        if (command == "mkdir") {

            if(arg.empty()){
                response="mkdir: missing operand\n";
            }else{
                // response=mkdir(currentDir,arg);
                response = "";
                
                string res = mkdir(currentDir, arg);
                if (!res.empty()) {
                    response += res;
                }

                string extraDir;
                while (ss >> extraDir) {
                    res = mkdir(currentDir, extraDir);
                    if (!res.empty()) {
                        response += res;
                    }
                }
            }

        } else if (command == "ls") {

            // if(arg=="-l"){
            //     response=ls_l(currentDir);
            // } else{
            //     response=ls(currentDir);
            // }

            bool is_l = false;
            vector<string> ls_args;
            

            if (arg == "-l") {
                is_l = true;
            } else if (!arg.empty()) {
                ls_args.push_back(arg);
            }
            

            string extraToken;
            while (ss >> extraToken) {
                if (extraToken == "-l") is_l = true;
                else ls_args.push_back(extraToken);
            }
            
            response = "";
            
            if (ls_args.empty()) {
                response = is_l ? ls_l(currentDir, "", false) : ls(currentDir, "", false);

            } else {

                bool multi = ls_args.size() > 1;
                for (size_t i = 0; i < ls_args.size(); i++) {
                    string res = is_l ? ls_l(currentDir, ls_args[i], multi) : ls(currentDir, ls_args[i], multi);
                    response += res;

                    if (i < ls_args.size() - 1 && !res.empty()) {
                        response += "\n"; 
                    }
                }
            }

        } else if (command == "pwd") {
            response = pwd(currentDir);

        } else if (command == "touch") {

            if(arg.empty()){
                response="touch: missing file name\n";
            }else{
                // response=touch(currentDir,arg);
                response = "";
                
                string res = touch(currentDir, arg);
                if (!res.empty()) {
                    response += res;
                }

                string extraFile;
                while (ss >> extraFile) {
                    res = touch(currentDir, extraFile);
                    if (!res.empty()) {
                        response += res;
                    }
                }
            }
            

        } else if (command == "cd") {
            response = cd(currentDir, arg);

        } else if (command == "rm") {
            // if (arg == "-rf") {
            //     string targetFolder;
            //     ss >> targetFolder; 
                
            //     if (targetFolder.empty()) {
            //         response = "rm: missing operand\n";
            //     } else {
            //         response = rm(currentDir, targetFolder, true);
            //     }
            // } else {
            //     if (arg.empty()) {
            //         response = "rm: missing operand\n";
            //     } else {
            //         response = rm(currentDir, arg, false);
            //     }
            // }

            bool isRec = false;
            vector<string> targets;
            
            if (arg == "-rf" || arg == "-r") {
                isRec = true;
            } else if (!arg.empty()) {
                targets.push_back(arg);
            }
            

            string extraToken;
            while (ss >> extraToken) {

                if (extraToken == "-rf") {
                    isRec = true;
                } else {
                    targets.push_back(extraToken);
                }
            }
            
            response = "";
            if (targets.empty()) {
                response = "rm: missing operand\n";
            } else {

                for (size_t i = 0; i < targets.size(); i++) {
                    string res = rm(currentDir, targets[i], isRec);
                    if (!res.empty()) {
                        response += res;
                    }
                }
            }
        } else {
            response = "Command not found: " + command + "\n";
        }

        fsLock.unlock();

        if (response == "") {
            response = "SILENT"; 
        }
        write(clientSocket, response.c_str(), response.length());
    }

    close(clientSocket);
}

void writeString(int fd, const string& str) {
    int len = str.length();
    write(fd, &len, sizeof(int));
    write(fd, str.c_str(), len);
}

string readString(int fd) {
    int len;
    if (read(fd, &len, sizeof(int)) <= 0) return "";
    
    char* buf = new char[len + 1];
    read(fd, buf, len);
    buf[len] = '\0';
    
    string result(buf);
    delete[] buf;
    return result;
}

void saveData(FSNode* node, int fd) {

    write(fd, &node->type, sizeof(NodeType));
    write(fd, &node->size, sizeof(int));
    

    writeString(fd, node->name);
    writeString(fd, node->creationTime);


    int numChildren = node->children.size();
    write(fd, &numChildren, sizeof(int));

    for (auto& [key, child] : node->children) {
        saveData(child, fd);
    }
}

FSNode* loadData(int fd, FSNode* parent) {
    NodeType type;
    if (read(fd, &type, sizeof(NodeType)) <= 0) return nullptr; 

    int size;
    read(fd, &size, sizeof(int));
    
    string name = readString(fd);
    string ctime = readString(fd);
    
    FSNode* node = new FSNode(name, type, parent);
    
    node->size = size;
    node->creationTime = ctime;


    int numChildren;
    read(fd, &numChildren, sizeof(int));

    for (int i = 0; i < numChildren; i++) {
        FSNode* child = loadData(fd, node);
        if (child != nullptr) {
            node->children[child->name] = child;
        }
    }
    
    return node;
}

void closeServer(int sig){
    
    fsLock.lock();

    int fd=open("fsData.bin",O_WRONLY | O_CREAT | O_TRUNC,0644);

    if(fd!=-1){
        saveData(root,fd);
        cout << "[Server] Data saved\n";
        close(fd);

    } else{
        cout << "cant save file";
    }

    fsLock.unlock();

    unlink(SocketPath);

    cout << "Server closed\n";

    exit(0);


}



int main() {

    signal(SIGINT, closeServer);

    int fd=open("fsData.bin",O_RDONLY);

    if (fd != -1) {
        cout << "[Server] Restoring file system...\n";
        root = loadData(fd, nullptr);
        close(fd);
    } else {
        root = new FSNode("/", DIR_TYPE);
    }


    int serverFd = socket(AF_UNIX, SOCK_STREAM, 0);
    unlink(SocketPath);

    struct sockaddr_un server_addr;
    server_addr.sun_family = AF_UNIX;
    strcpy(server_addr.sun_path, SocketPath);

    bind(serverFd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(serverFd, 5); 

    cout << "[Server] Listening on " << SocketPath << "...\n";


    while (true) {
        int clientSocket = accept(serverFd, NULL, NULL);
        if (clientSocket < 0) continue; 
        
        cout << "[Server] A new client shell connected!\n";

        thread(eachClient, clientSocket).detach();
    }

    close(serverFd);
    unlink(SocketPath);
    return 0;
}
