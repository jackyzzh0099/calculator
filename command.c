#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "command.h"

// 初始缓冲区容量
#define COMMAND_INITIAL_CAPACITY 16

// Command 对象的完整定义：只在本文件可见（不透明结构体的实现端）
struct Command{
    char *data;         // 指向存储输入字符串的动态内存
    size_t length;      // 当前字符串长度（不含结尾的 '\0'）
    size_t capacity;    // 当前缓冲区容量（至少能放 length 个字符 + 1 个 '\0'）
};

// 构造函数：创建对象、初始化成员、分配初始缓冲区
Command *command_create(void){
    Command *cmd = malloc(sizeof(*cmd));
    if(cmd == NULL){
        perror("malloc");
        return NULL;
    }

    // 先置为“安全值”，即使后续申请失败，command_destroy() 也能正确处理
    cmd->data = NULL;
    cmd->length = 0;
    cmd->capacity = 0;

    cmd->data = malloc(COMMAND_INITIAL_CAPACITY);
    if(cmd->data == NULL){
        perror("malloc");
        free(cmd);              // 自行清理已申请的资源
        return NULL;
    }
    cmd->data[0] = '\0';
    cmd->capacity = COMMAND_INITIAL_CAPACITY;

    return cmd;
}

// 从标准输入读取一行，并根据输入长度动态扩容
int command_read_line(Command *cmd){
    int ch;
    size_t new_capacity;

    if(cmd == NULL || cmd->data == NULL || cmd->capacity == 0){
        return COMMAND_ERR_INVALID_ARG;
    }

    // 每次读取都从头开始写，覆盖上一次的内容
    cmd->length = 0;

    while((ch = getchar()) != '\n' && ch != EOF){

        // 实现扩容：保证写入当前字符后仍有位置放 '\0'
        if(cmd->length + 1 == cmd->capacity){
            if(cmd->capacity > SIZE_MAX / 2){
                // 无法再扩容，但保留已有缓冲区，对象仍可安全销毁
                return COMMAND_ERR_NOMEM;
            }
            else{
                new_capacity = 2 * cmd->capacity;
            }
            char *tem = realloc(cmd->data, new_capacity);
            if(tem == NULL){
                perror("realloc");
                return COMMAND_ERR_NOMEM;
            }
            else{
                cmd->data = tem;
                cmd->capacity = new_capacity;
            }
        }
        // 逐个写入 data 数组
        cmd->data[cmd->length++] = (char)ch;
    }
    // 在最后添加 '\0'
    cmd->data[cmd->length] = '\0';

    // 一个字符都没读到就遇到了 EOF
    if(ch == EOF && cmd->length == 0){
        return COMMAND_EOF;
    }

    return COMMAND_OK;
}

// 获取内部字符串的只读指针
const char *command_get_data(const Command *cmd){
    if(cmd == NULL){
        return NULL;
    }
    return cmd->data;
}

// 析构函数：释放内部字符串与对象本身
void command_destroy(Command *cmd){
    if(cmd == NULL){
        return;
    }
    free(cmd->data);    // free(NULL) 是安全的，可容忍部分初始化
    cmd->data = NULL;
    cmd->length = 0;
    cmd->capacity = 0;
    free(cmd);
}
