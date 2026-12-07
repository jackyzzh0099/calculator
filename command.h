#ifndef COMMAND_H
#define COMMAND_H

/* Command 模块的公开接口 */

/* 不透明类型：只能以指针形式使用 */
typedef struct Command Command;

/* command_read_line() 的返回值
 *   COMMAND_OK                 : 成功读取了一行（可能是空行），字符串已以 '\0' 结尾
 *   COMMAND_EOF                : 尚未读到任何字符就遇到了输入流结束（缓冲区此时为空字符串）
 *   COMMAND_ERR_NOMEM          : 内存分配/扩容失败（对象仍有效，仍可安全销毁）
 *   COMMAND_ERR_INVALID_ARG    : 传入的 Command 对象不可用（如 NULL 或未完成初始化）
 */
typedef enum{
    COMMAND_ERR_INVALID_ARG = -2,
    COMMAND_ERR_NOMEM       = -1,
    COMMAND_OK              =  0,
    COMMAND_EOF             =  1
} CommandStatus;

/* 构造函数
 *
 * 创建 Command 对象，初始化成员并分配初始字符串缓冲区。
 * 若任何内存申请失败，会先释放已经申请的资源，再返回 NULL。
 */
Command *command_create(void);

/* 从标准输入读取一行
 *
 * 根据输入长度动态扩容，维护 length 与 capacity，并保证 '\0' 结尾。
 * 返回值含义见上面 CommandStatus 的注释。
 * 读取失败时不会释放 cmd 内部已有的缓冲区，调用者仍可正常销毁对象。
 */
int command_read_line(Command *cmd);

/* 获取内部字符串的只读指针
 *
 * 返回的指针只允许读取；调用者不得写入、释放或保存超过 Command 生命周期。
 * 当 cmd 为 NULL 时返回 NULL。
 */
const char *command_get_data(const Command *cmd);

/* 析构函数：销毁 Command 对象
 *
 * 释放内部字符串与对象本身。接受 NULL 时安全返回，
 * 并能处理只完成部分初始化的对象（成员已置空的情况）。
 */
void command_destroy(Command *cmd);

#endif /* COMMAND_H */
