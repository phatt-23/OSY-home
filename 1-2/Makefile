.PHONY: all clean i f

# all: gennum
# 	./gennum 5 3
# 	./gennum 5 3 -f
# 	./gennum -f 5 3

# set -gx LD_LIBRARY_PATH dir1
# set -gx LD_LIBRARY_PATH dir2/

i: vernum gennum
	./gennum 5 3
	./gennum 5 3 | ./vernum

f: vernum gennum
	./gennum -f 5 3
	./gennum -f 5 3 | ./vernum

vernum: vernum.c dir1/libvernum.so dir2/libvernum.so
	gcc $< -o $@ -L dir1 -L dir2 -l vernum


# What is position independent code? PIC is code that works no matter where in
# memory it is placed. Because several different programs can all use one
# instance of your shared library, the library cannot store things at fixed
# addresses, since the location of that library in memory will vary from
# program to program.

dir1/libvernum.so: dir1/vernum_int.o
	gcc $< -shared -o $@

dir2/libvernum.so: dir2/vernum_float.o 
	gcc $< -shared -o $@

dir1/vernum_int.o: dir1/vernum_int.c
	gcc -c -fpic $< -o $@

dir2/vernum_float.o: dir2/vernum_float.c
	gcc -c -fpic $< -o $@

gennum: gennum.c libgennum.a
	gcc $< -L . -l gennum -o $@

libgennum.a: gennum_int.o gennum_float.o 
	ar rcs libgennum.a $^

gennum_int.o: gennum_int.c gennum_int.h 
gennum_float.o: gennum_float.c gennum_float.h

clean:
	-rm *.o
	-rm *.a
	-rm *.gch
	-rm ./dir1/*.o
	-rm ./dir2/*.o
	-rm ./dir1/*.so
	-rm ./dir2/*.so
	-rm ./vernum
	-rm ./gennum

