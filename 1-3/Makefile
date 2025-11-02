all: gennum monitor myls

r: gennum
	truncate -s 0 out.txt
	./gennum 5 2 > out.txt

m: monitor
	./monitor out.txt

monitor: monitor.c
	gcc $< -o $@

g1: gennum
	./gennum 5 2
g2:gennum
	./gennum 2 2
g3:gennum
	./gennum 2
g4:gennum
	./gennum

1: myls
	./myls myls.cpp 
	./myls *.cpp /etc/*.conf
	./myls *
2: myls
	./myls -t -r -s myls.cpp 
	./myls -t -s -r *.cpp /etc/*.conf
	./myls *
3: myls
	./myls -t *.cpp -s /etc/*.conf -r
	./myls -s /etc/*.conf -r -t
4: myls
	./myls -t ahoj.txt -r svete.txt -s /etc/*.conf

myls: myls.c
	gcc $^ -o $@

gennum: gennum.c
	gcc $< -o $@

clean:
	-rm gennum
	-rm monitor
	-rm myls
	-rm out.txt

