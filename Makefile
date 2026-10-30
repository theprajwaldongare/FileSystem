CXX = g++
CXXFLAGS = -std=c++17 -pthread

SERVER = server
CLIENT = client

all: $(SERVER) $(CLIENT)

$(SERVER): fsserver.cpp
	$(CXX) $(CXXFLAGS) fsserver.cpp -o $(SERVER)

$(CLIENT): fsclient.cpp
	$(CXX) $(CXXFLAGS) fsclient.cpp -o $(CLIENT)

clean:
	rm -f $(SERVER) $(CLIENT) fsData.bin