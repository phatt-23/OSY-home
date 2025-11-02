# fish: set -lx LD_LIBRARY_PATH small_lib/

c: strcheck genstr
	./genstr 10 10
	./genstr 10 10 | ./strcheck

g: genstr
	./genstr 10 10

genstr: genstr.c libgenstr.a
	gcc -o $@ -L . -l genstr $^

libgenstr.a: libgenstr.o
	ar rcs $@ $^

libgenstr.o: libgenstr.c

strcheck: strcheck.c big_lib/libstrcheck.so small_lib/libstrcheck.so
	gcc -o $@ -L big_lib -L small_lib -l strcheck $<

big_lib/libstrcheck.so: big_lib/strcheck.o
	gcc -shared -o $@ $<

small_lib/libstrcheck.so: small_lib/strcheck.o
	gcc -shared -o $@ $<

big_lib/strcheck.o: big_lib/strcheck.c
	gcc -c -fPIC -o $@ $<

small_lib/strcheck.o: small_lib/strcheck.c
	gcc -c -fPIC -o $@ $<

clean:
	-rm *.o
	-rm small_lib/*.o
	-rm big_lib/*.o
	-rm *.a
	-rm *.so
	-rm strcheck
	-rm genstr


	
