all: server client 
	
server: server.cpp check.o log.o backlog.o socks.o
	g++ $^ -pthread -o $@

client: client.cpp check.o log.o
	g++ $^ -o $@

log.o: log.h log.cpp
	g++ -c $^ 

check.o: check.h check.cpp
	g++ -c $^

backlog.o: backlog.h backlog.cpp
	g++ -c $^

socks.o: socks.h socks.cpp
	g++ -c $^

clean: 
	-rm *.o
	-rm *.gch
