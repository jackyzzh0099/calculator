#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>      // 使用 open()、O_RDONLY
#include <unistd.h>     // 使用 read()、write()、close() 和 STDOUT_FILENO ……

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


// 打开文件，并求文件行数
int file_lines(char *file_name){
    int fd = open(file_name, O_RDONLY);
    if(fd == -1){
        return fd;
    }
    char buffer[1];
    int counter = 0;
    int is_n = 1;  // 空文件没有未以换行符结尾的行
    ssize_t n;
    while((n = read(fd, buffer, 1)) > 0){
        if(buffer[0] == '\n'){
            counter ++ ;
            is_n = 1;
        }
        else{
            is_n = 0;
        }
    }
    close_file(fd);
    if(n < 0){
        return -1;
    }
    return counter + !(is_n);
}

// 关闭打开的文件
void close_file(int fd){
    close(fd);
    return;
}

// 按行复制文件内容，每行单独分配内存
int parse_file(char *file_name, int lines, char *(*cmd)[lines]){
    ssize_t n;
    size_t tmp_length = 0;
    size_t tmp_cap = COMMAND_INITIAL_CAPACITY * 2;
    char buffer[COMMAND_INITIAL_CAPACITY];
    char *tmp;

    int fd = open(file_name, O_RDONLY);
    if(fd == -1){
        return fd;
    }

    // 先将文件逐字节写入一个字符串 tmp
    tmp = malloc(tmp_cap);
    if(tmp==NULL){
        close_file(fd);
        return COMMAND_MALLOC_FAIL;
    }
    while((n = read(fd, buffer, sizeof(buffer))) > 0){
        // tmp 扩容
        if((size_t)n >= tmp_cap - tmp_length){
            if(tmp_cap > SIZE_MAX / 2){
                free(tmp);
                close_file(fd);
                return FILE_IS_TOO_LARGE;
            }
            char *tmpptr = realloc(tmp, tmp_cap * 2);
            if(tmpptr == NULL){
                free(tmp);
                close_file(fd);
                return COMMAND_REALLOC_FAIL;
            }
            tmp = tmpptr;
            tmp_cap *= 2;
        }
        for(ssize_t j = 0; j < n; j++){
            tmp[tmp_length++] = buffer[j];
        }
    }
    close_file(fd);
    if(n < 0){
        free(tmp);
        return -1;
    }

    // 从 tmp 写入对应的 cmd[]
    int i = 0;
    int status = COMMAND_OK;
    char *p = tmp;
    const char *end = tmp + tmp_length;
    while(p < end && i < lines){
        size_t cmd_len = 0;
        size_t cmd_cap = COMMAND_INITIAL_CAPACITY;
        
        (*cmd)[i] = malloc(cmd_cap);
        if((*cmd)[i] == NULL){
            status = COMMAND_MALLOC_FAIL;
            break;
        }

        while(p < end && *p != '\n'){
            // 扩容
            if(cmd_len == cmd_cap - 1){
                if(cmd_cap > SIZE_MAX / 2){
                    status = COMMAND_REALLOC_FAIL;
                    break;
                }
                char *temptr = realloc((*cmd)[i], cmd_cap * 2);
                if(temptr == NULL){
                    status = COMMAND_REALLOC_FAIL;
                    break;
                }
                (*cmd)[i] = temptr;
                cmd_cap *= 2;
            }
            (*cmd)[i][cmd_len++] = *p++;
        }
        if(status != COMMAND_OK){
            free((*cmd)[i]);
            (*cmd)[i] = NULL;
            break;
        }
        (*cmd)[i][cmd_len] = '\0';
        i++;
        if(p < end){
            p++;
        }
    }

    if(status == COMMAND_OK && (i != lines || p != end)){
        status = COMMAND_ERR_INVALID_ARG;
    }
    free(tmp);
    if(status != COMMAND_OK){
        for(int k = 0; k < i; k++){
            free((*cmd)[k]);
            (*cmd)[k] = NULL;
        }
    }
    return status;
}
