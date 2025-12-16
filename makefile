build:
	rm -f ./a.out
	gcc -std=c11 -g -Wall -pedantic -Werror -o a.out main.c execute.c ram.c nupython.o -lm -Wno-psabi -Wno-unused-variable -Wno-unused-function 

build-debugger:
	rm -f ./debugger
	g++ -std=c++20 -g -Wall -pedantic -Werror -o debugger debugger_run.cpp debugger.cpp nupython_e.o -lm -Wno-unused-function

run:
	./a.out

run-debugger:
	./debugger

valgrind:
	rm -f ./a.out
	gcc -std=c11 -g -Wall -pedantic -Werror -o a.out main.c execute.c ram.c nupython.o -lm -Wno-psabi -Wno-unused-variable -Wno-unused-function
	valgrind --tool=memcheck --leak-check=no --track-origins=yes ./a.out "$(file)"

valgrind-debugger:
	rm -f ./debugger
	g++ -std=c++20 -g -Wall -pedantic -Werror -o debugger debugger_run.cpp debugger.cpp nupython_e.o -lm -Wno-unused-function
	valgrind --tool=memcheck --leak-check=no --track-origins=yes ./debugger "$(file)"

commit:
	git add .
	git commit -m "$(msg)"

push:
	git push origin main