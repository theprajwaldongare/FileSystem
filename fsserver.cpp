#include <iostream>
#include <string>
#include <cstring>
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
vector<FSNode**> activeClients;

// For ../ and nested path
FSNode* traversePath(FSNode* currentDir, string path, string& targetName, string& errorMsg, bool stopAtParent) {
    if (path.empty()) return currentDir;

    FSNode* traverseDir = (path[0] == '/') ? root : currentDir;
    
    stringstream ss(path);
    string part;
    vector<string> pathParts;
    while (getline(ss, part, '/')) {
        if (!part.empty()) pathParts.push_back(part);
    }

    if (pathParts.empty()) {
        targetName = "";
        return traverseDir;
    }

    size_t limit = stopAtParent ? pathParts.size() - 1 : pathParts.size();
    
    for (size_t i = 0; i < limit; i++) {
        string currentPart = pathParts[i];
        if (currentPart == ".") continue;
        if (currentPart == "..") {
            if (traverseDir->parent != nullptr) traverseDir = traverseDir->parent;
            continue;
        }
        
        auto it = traverseDir->children.find(currentPart);
        if (it != traverseDir->children.end()) {
            if (it->second->type == DIR_TYPE) {
                traverseDir = it->second;
            } else if (!stopAtParent && i == limit - 1) {
                traverseDir = it->second; 
            } else {
                errorMsg = "Not a directory";
                return nullptr;
            }
        } else {
            errorMsg = "No such file or directory";
            return nullptr;
        }
    }
    
    targetName = pathParts.back();
    return traverseDir;
}

string mkdir(FSNode* currentDir, string path) {
    string targetName, errorMsg;
    FSNode* parentDir = traversePath(currentDir, path, targetName, errorMsg, true);
    
    if (!parentDir) return "mkdir: cannot create directory '" + path + "': " + errorMsg + "\n";
    if (targetName.empty()) return ""; 
    
    if (parentDir->children.find(targetName) != parentDir->children.end()) {
        return "mkdir: cannot create directory '" + path + "': File exists\n";
    }
    
    parentDir->children[targetName] = new FSNode(targetName, DIR_TYPE, parentDir);
    return "";
}


string touch(FSNode* currentDir, string path) {
    string targetName, errorMsg;
    FSNode* parentDir = traversePath(currentDir, path, targetName, errorMsg, true);
    
    if (!parentDir) return "touch: cannot touch '" + path + "': " + errorMsg + "\n";
    if (targetName.empty() || parentDir->children.find(targetName) != parentDir->children.end()) return "";
    
    parentDir->children[targetName] = new FSNode(targetName, FILE_TYPE, parentDir);
    return "";
}


string ls(FSNode* currentDir, string path, bool showHeader) {
    string targetName, errorMsg;
    FSNode* targetDir = currentDir;
    
    if (!path.empty()) {
        targetDir = traversePath(currentDir, path, targetName, errorMsg, false);
        if (!targetDir) return "ls: cannot access '" + path + "': " + errorMsg + "\n";
        if (targetDir->type == FILE_TYPE) return path + "\n";
    }
    
    string output = (showHeader && !path.empty()) ? path + ":\n" : "";
    for (const auto& [key, value] : targetDir->children) output += key + "  ";
    
    if (output.empty() && !showHeader) return "";
    return output + (output.back() == '\n' ? "" : "\n");
}

string ls_l(FSNode* currentDir, string path, bool showHeader) {
    string targetName, errorMsg;
    FSNode* targetDir = currentDir;
    
    if (!path.empty()) {
        targetDir = traversePath(currentDir, path, targetName, errorMsg, false);
        if (!targetDir) return "ls: cannot access '" + path + "': " + errorMsg + "\n";
        if (targetDir->type == FILE_TYPE) {
            string sizeStr = to_string(targetDir->size);
            while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 
            return "-rw-r--r-- 1 user user " + sizeStr + " " + targetDir->creationTime + " " + path + "\n";
        }
    }

    string output = (showHeader && !path.empty()) ? path + ":\n" : "";
    int total_size = 0;
    for (const auto& [key, value] : targetDir->children) total_size += value->size;
    output += "total " + to_string(total_size / 1024) + "\n"; 

    for (const auto& [key, value] : targetDir->children) {
        string perms = (value->type == DIR_TYPE) ? "drwxr-xr-x" : "-rw-r--r--";
        string sizeStr = to_string(value->size);
        while (sizeStr.length() < 6) sizeStr = " " + sizeStr; 
        output += perms + " 1 user user " + sizeStr + " " + value->creationTime + " " + key + "\n";
    }
    return (output == "total 0\n" || output == path + ":\ntotal 0\n") ? (showHeader ? output + "\n" : "") : output;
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


string cd(FSNode*& currentDir, string path) {
    if (path == " " || path == "" || path == "/") {
        currentDir = root; 
        return "";
    }
    string targetName, errorMsg;
    FSNode* targetDir = traversePath(currentDir, path, targetName, errorMsg, false);
    
    if (!targetDir) return "cd: " + path + ": " + errorMsg + "\n";
    if (targetDir->type != DIR_TYPE) return "cd: " + path + ": Not a directory\n";
    
    currentDir = targetDir;
    return "";
}

string rm(FSNode* currentDir, string path, bool isRec) {
    if (path.empty() || path == "/") return "rm: cannot remove '" + path + "': Permission denied\n";
    
    string targetName, errorMsg;
    FSNode* parentDir = traversePath(currentDir, path, targetName, errorMsg, true);
    
    if (!parentDir) return "rm: cannot remove '" + path + "': " + errorMsg + "\n";
    if (targetName == "." || targetName == "..") return "rm: refusing to remove '.' or '..' directory\n";
    
    auto it = parentDir->children.find(targetName);
    if (it == parentDir->children.end()) return "rm: cannot remove '" + path + "': No such file or directory\n";
    
    FSNode* targetNode = it->second;
    if (targetNode->type == DIR_TYPE && !isRec) return "rm: cannot remove '" + path + "': Is a directory\n";
    
    
    for (FSNode** clientDirPtr : activeClients) {
        FSNode* temp = *clientDirPtr;
        while (temp != nullptr) {
            if (temp == targetNode) {
                *clientDirPtr = parentDir;
                break;
            }
            temp = temp->parent;
        }
    }
    
    delete targetNode; 
    parentDir->children.erase(it);
    return "";
}

void eachClient(int clientSocket) {
    
    FSNode* currentDir = root;

    fsLock.lock();
    activeClients.push_back(&currentDir);
    fsLock.unlock();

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

            bool isRec = false;
            vector<string> targets;
            
            if (arg == "-rf" || arg == "-r") {
                isRec = true;
            } else if (!arg.empty()) {
                targets.push_back(arg);
            }
            

            string extraToken;
            while (ss >> extraToken) {

                if (extraToken == "-rf" || extraToken == "-r") {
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

    fsLock.lock();
    auto it = find(activeClients.begin(), activeClients.end(), &currentDir);
    if (it != activeClients.end()) {
        activeClients.erase(it);
    }
    fsLock.unlock();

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
    signal(SIGTERM, closeServer);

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
