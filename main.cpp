#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "fs_node.h"

using namespace std;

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

    FSNode* currentDirectory = root;

    string output = mkdir(currentDirectory,"documents");
    string outputnext = mkdir(currentDirectory,"images");
    
    if (output != "") {
        cout << output;
    }else {
        cout << "Folder created \n";
    }
    cout << ls(currentDirectory);
    cout << pwd(currentDirectory);

    return 0;
}