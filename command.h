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
 *   COMMAND_MALLOC_FAIL        : Malloc 失败
 *   COMMAND_REALLOC_FAIL       : Realloc 失败
 *   FILE_IS_TOO_LARGE          : 文件过大
 */
typedef enum{
    FILE_IS_TOO_LARGE       = 10,
    COMMAND_REALLOC_FAIL    = -4,
    COMMAND_MALLOC_FAIL     = -3,
    COMMAND_ERR_INVALID_ARG = -2,
    COMMAND_ERR_NOMEM       = -1,
    COMMAND_OK              =  0,
    COMMAND_EOF             =  1
} CommandStatus;

/* 创建 Command 对象，初始化成员并分配初始字符串缓冲区
 *
 * 参数：无
 * 返回值：成功时返回新建的 Command 对象指针；内存分配失败时，先释放已申请的资源，再返回 NULL */
Command *command_create(void);

/* 从标准输入读取一行，按需扩容，更新长度与容量，并保证字符串以 '\0' 结尾
 *
 * 参数：Command *cmd：用于存放输入的 Command 对象
 * 返回值：一个 int，表示状态。
 *         返回 COMMAND_OK 表示成功读取一行（包括空行），
 *         返回 COMMAND_EOF 表示未读到任何字符就遇到输入结束，
 *         返回 COMMAND_ERR_NOMEM 表示扩容失败，原缓冲区保留，对象仍可销毁，
 *         返回 COMMAND_ERR_INVALID_ARG 表示传入的对象不可用 */
int command_read_line(Command *cmd);

/* 获取内部字符串的只读指针
 *
 * 参数：const Command *cmd：要读取内部字符串的 Command 对象
 * 返回值：内部字符串的只读指针；cmd 为 NULL 时返回 NULL。
 *         调用者不得写入或释放该指针指向的字符串，也不得在对象销毁后使用该指针 */
const char *command_get_data(const Command *cmd);

/* 销毁 Command 对象，释放内部字符串和对象本身
 *
 * 参数：Command *cmd：要销毁的对象；可以传入 NULL，
 *       也可以传入仅部分初始化且内部字符串指针已置为 NULL 的对象
 * 返回值：无 */
void command_destroy(Command *cmd);

/* 打开文件并求行数
 * 
 * 参数：一个字符串，表示文件名
 * 返回值：一个 int，表示文件行数。返回 -1 表示文件打开或读取失败 */
int file_lines(char *file_name);

/* 关闭打开的文件
 *
 * 参数：文件描述符
 * 返回值：无 */
void close_file(int fd);

/* 按行复制文件内容，存入调用方准备的指针数组
 *
 * 参数：char *file_name：要拆解的文件名，
 *       int lines：文件行数，也是指针数组的长度，
 *       char *(*cmd)[lines]：指向整个指针数组，通过 (*cmd)[i] 访问第 i 个元素
 * 返回值：一个 int ，表示状态。
 *       返回 COMMAND_MALLOC_FAIL 表示 Malloc 失败，
 *       返回 COMMAND_REALLOC_FAIL 表示 Realloc 失败，
 *       返回 FILE_IS_TOO_LARGE 表示文件过大，
 *       返回 COMMAND_ERR_INVALID_ARG 表示实际行数与 lines 不符，
 *       返回 -1 表示文件打开或读取失败，
 *       返回 0 表示正常结束，每行独立分配内存，调用方用完后逐行 free((*cmd)[i])。
 *       失败时函数会释放已经复制的行。 */
int parse_file(char *file_name, int lines, char *(*cmd)[lines]);

#endif /* COMMAND_H */
