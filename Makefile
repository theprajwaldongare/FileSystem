all: server client

server: main.cpp
	g++ main.cpp -o fs
	./fs

client: fsclient.cpp
	g++ fsclient.cpp -o fc
	./fc

fsserver: fsserver.cpp
	g++ fsserver.cpp -o realfs
	./realfs