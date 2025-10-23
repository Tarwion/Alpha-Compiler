compile: bison flex gcc
	rm -rf parser.c parser.h scanner.c scanner.h

debug: bisondebug flex gcc
	rm -rf parser.c parser.h scanner.c scanner.h


semi: bison flex

bison:
	bison --defines --output=parser.c parser.y


bisondebug:
	bison --defines -v --output=parser.c parser.y

flex:
	flex --outfile=scanner.c scanner.l

gcc:
	gcc scanner.c parser.c libraries/symtablehash.c libraries/quad.c libraries/scope.c libraries/targetcode.c 


clean:
	rm -rf a.out parser.c parser.h scanner.c scanner.h parser.output grammarTest.txt quads.txt target_code.txt binary_code.abc