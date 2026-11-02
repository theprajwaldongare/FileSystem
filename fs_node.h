#pragma once
#include <iostream>
#include <string>
#include <unordered_map>
#include <ctime>


using namespace std;

enum NodeType {
    FILE_TYPE,
    DIR_TYPE
};

struct FSNode {
    string name;
    NodeType type;
    
    std::unordered_map<std::string, FSNode*> children;
    
    FSNode* parent;

    string creationTime;
    int size;
    
    FSNode(std::string nodeName, NodeType nodeType, FSNode* parentNode = nullptr) {
        name = nodeName;
        type = nodeType;
        parent = parentNode;
        size = (nodeType == DIR_TYPE) ? 4096 : 0;

        time_t now = time(0);
        string fullTime = ctime(&now);
        if(fullTime.length() >=16){
            creationTime = fullTime.substr(4,12);
        } else {
            creationTime = fullTime;
        }
        // string dt = ctime(&now);
        // dt.pop_back();
        // creationTime = dt;
    }

    ~FSNode(){
        for (auto& [key, childNode] : children) {
            delete childNode;
        }
    }
};
