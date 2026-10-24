#include <iostream>
#include <string>
#include <unordered_map>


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
    
    FSNode(std::string nodeName, NodeType nodeType, FSNode* parentNode = nullptr) {
        name = nodeName;
        type = nodeType;
        parent = parentNode;
    }
};
