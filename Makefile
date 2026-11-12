CXX = g++
CXXFLAGS = -std=c++17 -pthread 

SERVER = fsserver
CLIENT = fsclient

all: $(SERVER) $(CLIENT)

$(SERVER): fsserver.cpp fs_node.h
	$(CXX) $(CXXFLAGS) fsserver.cpp -o $(SERVER)

$(CLIENT): fsclient.cpp
	$(CXX) $(CXXFLAGS) fsclient.cpp -o $(CLIENT)

clean:
	rm -f $(SERVER) $(CLIENT) fsData.bin