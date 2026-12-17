CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -g
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)
HEADERS = operations.h

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

test: all
# s: группы цифр (пример из задания)
	printf 'id=12 x=3\n' > test.in
	printf 'id=N x=N\n' > test.exp
	./$(TARGET) test.in 's/[0-9]+/N/'
	diff test.exp test.in
# d: удаление строк, начинающихся с DEBUG
	printf 'a\nDEBUG x\nb\n' > test.in
	printf 'a\nb\n' > test.exp
	./$(TARGET) test.in '/^DEBUG/d'
	diff test.exp test.in
# s/^/> /: начало строки, в том числе пустой
	printf 'a\n\nb\n' > test.in
	printf '> a\n> \n> b\n' > test.exp
	./$(TARGET) test.in 's/^/> /'
	diff test.exp test.in
# s/$/!/: конец строки, последняя строка без \n остаётся без \n
	printf 'a\nb' > test.in
	printf 'a!\nb!' > test.exp
	./$(TARGET) test.in 's/$$/!/'
	diff test.exp test.in
# ^ на пустой строке: s/^/>/ даёт ">"
	printf '\n' > test.in
	printf '>\n' > test.exp
	./$(TARGET) test.in 's/^/>/'
	diff test.exp test.in
# ^ срабатывает только в начале строки, а не в начале найденного суффикса
	printf 'aaa\n' > test.in
	printf 'Xaa\n' > test.exp
	./$(TARGET) test.in 's/^a/X/'
	diff test.exp test.in
# пустая замена: s/old// удаляет только найденный фрагмент
	printf 'foo old bar\n' > test.in
	printf 'foo  bar\n' > test.exp
	./$(TARGET) test.in 's/old//'
	diff test.exp test.in
# нет совпадений: файл не меняется
	printf 'abc\n' > test.in
	printf 'abc\n' > test.exp
	./$(TARGET) test.in 's/zzz/y/'
	diff test.exp test.in
# замена вставляется буквально: & и \1 - обычные символы
	printf 'a\n' > test.in
	printf '[&\\1]\n' > test.exp
	./$(TARGET) test.in 's/a/[&\1]/'
	diff test.exp test.in
# замена без повторного поиска: "aba" -> "aabaa"
	printf 'aba\n' > test.in
	printf 'aabaa\n' > test.exp
	./$(TARGET) test.in 's/a/aa/'
	diff test.exp test.in
# пустой файл остаётся пустым
	: > test.in
	: > test.exp
	./$(TARGET) test.in 's/^/>/'
	diff test.exp test.in
	test ! -e test.in.tmp
	rm -f test.in test.exp
	@echo "Все тесты пройдены"

clean:
	rm -f $(OBJECTS) $(TARGET) test.in test.exp
