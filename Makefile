CC = gcc
LEX = flex
YACC = bison
CFLAGS = -Wall -g

TARGET = toypl
OBJS = lex.yy.o toypl.tab.o ast.o codegen.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) -lfl

ast.o: ast.c ast.h
	$(CC) $(CFLAGS) -c ast.c

codegen.o: codegen.c codegen.h ast.h
	$(CC) $(CFLAGS) -c codegen.c

toypl.tab.c toypl.tab.h: toypl.y
	$(YACC) -d toypl.y

lex.yy.c: toypl.l toypl.tab.h
	$(LEX) toypl.l

toypl.tab.o: toypl.tab.c ast.h codegen.h
	$(CC) $(CFLAGS) -c toypl.tab.c

lex.yy.o: lex.yy.c toypl.tab.h
	$(CC) $(CFLAGS) -c lex.yy.c

clean:
	rm -f $(TARGET) $(OBJS) lex.yy.c toypl.tab.c toypl.tab.h *.code

test: $(TARGET)
	./$(TARGET) test.toypl

.PHONY: all clean test
