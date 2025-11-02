all: server client 
	
server: server.cpp check.o log.o backlog.o socks.o producer_consumer.o common.h
	g++ $^ -pthread -o $@

client: client.cpp check.o log.o common.h
	g++ $^ -o $@

log.o: log.h log.cpp
	g++ -c $^ 

check.o: check.h check.cpp
	g++ -c $^

backlog.o: backlog.h backlog.cpp
	g++ -c $^

socks.o: socks.h socks.cpp
	g++ -c $^

producer_consumer.o: producer_consumer.h producer_consumer.cpp
	g++ -c $^

clean: 
	-rm *.o
	-rm *.gch
