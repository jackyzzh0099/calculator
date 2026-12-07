# calculator —— 多文件构建
#
#   make        构建 main（编译 main.c + command.c 并链接）
#   make run    构建并运行
#   make clean  清理中间文件
#
# 注意：本目录下的 calculator.c 是早期单文件版本，自带 main()，
#       不能与 main.c 一起编译，否则会报 "multiple definition of `main'"。

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -g
LDLIBS  = -lm
TARGET  = main
OBJS    = main.o command.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDLIBS)

main.o: main.c command.h
	$(CC) $(CFLAGS) -c main.c -o $@

command.o: command.c command.h
	$(CC) $(CFLAGS) -c command.c -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all run clean
