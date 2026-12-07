#include <stdio.h>
#include <stdlib.h>     // 仅用于 strtod()，main 不直接管理任何动态内存
#include <ctype.h>
#include <errno.h>
#include <math.h>

#include "command.h"

// 定义全局结构体
typedef struct{
    const char *p;
    int error;
} Parser;

// 定义错误代码宏
#define ERR_INVALID_NUMBER           1   // 数字解析失败（无法解析或超出 double 范围）
#define ERR_INVALID_FACTOR           2   // 计算单元解析失败（存在无法识别的内容）
#define ERR_UNMATCHED_PARENTHESIS    3   // 括号不匹配
#define ERR_DIVISION_BY_ZERO         4   // 除数为 0
#define ERR_OVERFLOW                 5   // 计算结果溢出（非有限值）
#define EXIT_TRAILING_CHARACTERS     6   // 表达式末尾存在无法解析的字符
#define EXIT_COMMAND_READ_FAILED     7   // 创建命令对象或读取输入失败

/* 错误码 → 提示信息 → 进程返回码 的映射表
 * 把“错误码代表什么”这一知识集中在一处，调用方只需按错误码查询，
 */
typedef struct{
    int code;
    const char *message;
    int exit_status;
} ErrorInfo;

/* 创建错误表 */
static const ErrorInfo ERROR_TABLE[] = {
    { ERR_INVALID_NUMBER,        "数字解析失败！请检查数字是否输入正确且未溢出 double 范围。\n",     ERR_INVALID_NUMBER },
    { ERR_INVALID_FACTOR,        "计算单元解析失败！请确保计算单元值存在且可求。\n",                 ERR_INVALID_FACTOR },
    { ERR_UNMATCHED_PARENTHESIS, "括号错误！请检查括号是否匹配。\n",                                ERR_UNMATCHED_PARENTHESIS },
    { ERR_DIVISION_BY_ZERO,      "除数不能为 0 ！\n",                                              ERR_DIVISION_BY_ZERO },
    { ERR_OVERFLOW,              "存在计算溢出！\n",                                               ERR_OVERFLOW },
};

/* 按错误码查找错误信息，未找到时返回 NULL */
static const ErrorInfo *find_error_info(int code){
    size_t i;
    for(i = 0; i < sizeof(ERROR_TABLE) / sizeof(ERROR_TABLE[0]); i++){
        if(ERROR_TABLE[i].code == code){
            return &ERROR_TABLE[i];
        }
    }
    return NULL;
}


// 定义函数接口

/* 此函数用于解析一个 double 类型数字
 * 
 * 参数：Parser *parser ：Parser结构体 的地址
 * 返回值：一个 double 类型的值，表示解析 parser->p 指向的数字的结果
 */
double parse_num(Parser *parser);           

/* 此函数用于解析一个表达式，识别并计算加减运算
 * 
 * 参数：Parser *parser ：Parser结构体 的地址
 * 返回值：一个 double 类型的值，表示解析 parser->p 指向的表达式的计算结果
 */
double parse_expression(Parser *parser);    

/* 此函数用于解析一个运算单元，识别并解析数字、括号内的表达式以及一元正负运算符
 * 
 * 参数：Parser *parser ：Parser结构体 的地址
 *       int *closed_group ：输出参数，本次运算单元以右括号结尾时置 1，否则置 0（用于识别隐式乘法）
 * 返回值：一个 double 类型的值，表示解析 parser->p 指向的运算单元的计算结果
 */
double parse_factor(Parser *parser, int *closed_group);

/* 此函数用于解析一个项，识别并计算乘除运算以及隐式乘法
 * 
 * 参数：Parser *parser ：Parser结构体 的地址
 * 返回值：一个 double 类型的值，表示解析 parser->p 指向的项的计算结果
 */
double parse_term(Parser *parser);


// 此函数用于解析一个 double 类型数字
double parse_num(Parser *parser){
    double tem;
    char *end;
    errno = 0;
    tem = strtod( parser->p, &end );
    if(end == parser->p || *end == '.'){
        parser->error = ERR_INVALID_NUMBER;
        return 0;
    }
    if( errno == ERANGE || !isfinite(tem)){
        parser->error = ERR_INVALID_NUMBER;
        return 0;
    }
    parser->p = end;
    return tem;
}

// 此函数用于识别和解析加减运算
double parse_expression(Parser *parser){
    double num1, num2, rst1;
    // 跳过空格
    while(isspace((unsigned char)*parser->p)){
        parser->p ++;
    }
    num1 = parse_term(parser);
    if(parser->error){
        // fprintf(stderr, "表达式错误！+或-前后应填写有值项\n");
        return 0;
    }
    rst1 = num1;
    // 跳过空格
    while(isspace((unsigned char)*parser->p)){
        parser->p ++;
    }
    // 如果操作符是+或-，就执行加减运算
    while(*parser->p == '+' || *parser->p == '-'){
        char opt = *parser->p;
        parser->p ++;
        // 跳过空格
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
        num2 = parse_term(parser);
        if(parser->error){
            // fprintf(stderr, "表达式错误！+或-前后应填写有值项\n");
            return 0;
        }
        // 执行加减运算
        switch(opt){
            case '+':
                rst1 = rst1 + num2;
                break;
            case '-':
                rst1 = rst1 - num2;
                break;
        }
        // 跳过空格
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
    }
    if(!isfinite(rst1)){
        parser->error = ERR_OVERFLOW;
        return 0;
    }
    return rst1;
}

// 此函数用于识别和解析一个运算单元
double parse_factor(Parser *parser, int *closed_group){
    *closed_group = 0;

    // 先跳过空格（如果有）
    while(isspace((unsigned char)*parser->p)){
        parser->p ++;
    }

    // 用于指示一元操作符导致的正负性变化，1=正、-1=负
    double positive_or_negative = 1;

    // 解决一元运算符'+'/'-'
    while(*parser->p == '+' || *parser->p == '-'){
        if(*parser->p == '-'){
            positive_or_negative = 0 - positive_or_negative;
        }
        parser->p ++;
        // 跳过空格
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
    }

    // 解析数字
    if(isdigit((unsigned char)*parser->p) || *parser->p == '.' ){
        return (parse_num(parser)) * positive_or_negative;
    }

    // 解析（）内的表达式
    else if(*parser->p == '('){
        parser->p ++;
        double tem;
        tem = parse_expression(parser);
        // 若 parse_exppresion() 解析失败，无需继续向下执行
        if(parser->error){
            return 0;
        }
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
        // 判断是否有与之匹配的右括号
        if(*parser->p == ')'){
            parser->p ++;
            *closed_group = 1;
            return tem * positive_or_negative;
        }
        else{
            // fprintf(stderr, "括号错误\n");
            parser->error = ERR_UNMATCHED_PARENTHESIS;
            return 0;
        }
    }
    // 否则为不可解析内容，设置错误值
    else{
        parser->error = ERR_INVALID_FACTOR;
        return 0;
    }
}


// 此函数用于识别和解析乘除运算
double parse_term(Parser *parser){
    double num1, num2, rst1;
    // 记录最近一次解析出的运算单元是否以 ')' 结尾（用于识别隐式乘法）
    int closed_group;
    // 跳过空格
    while(isspace((unsigned char)*parser->p)){
        parser->p ++;
    }
    num1 = parse_factor(parser, &closed_group);
    // 如果第一个数字解析错误，不必继续向下执行
    if(parser->error){
        // fprintf(stderr, "表达式错误！*或/前后应填写有值运算单元\n");
        return 0;
    }
    rst1 = num1;
    // 跳过空格
    while(isspace((unsigned char)*parser->p)){
        parser->p ++;
    }
    char opt;
    // 如果操作符是*或/，就执行乘除运算
    while(*parser->p == '*' || *parser->p == '/' || *parser->p == '(' 
        || (isdigit((unsigned char)*parser->p) && closed_group)){  // 可解决隐式乘法
        
        if(*parser->p == '*' || *parser->p == '/'){
            opt = *parser->p;
            parser->p ++;
        }
        else{
            opt = '*';
        }

        // 跳过空格
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
        num2 = parse_factor(parser, &closed_group);
        // 如果第二个数解析错误，也无需向下执行
        if(parser->error){
            // fprintf(stderr, "表达式错误！*或/前后应填写有值运算单元\n");
            return 0;
        }
        switch(opt){
            case '*':
                rst1 = rst1 * num2;
                break;
            case '/':
                // 除数不能为 0 的错误处理
                if(num2 == 0){
                    // fprintf(stderr, "除数不能为 0 \n");
                    parser->error = ERR_DIVISION_BY_ZERO;
                    return 0;
                }
                rst1 = rst1 / num2;
                break;
        }
        // 跳过空格
        while(isspace((unsigned char)*parser->p)){
            parser->p ++;
        }
    }
    if(!isfinite(rst1)){
        parser->error = ERR_OVERFLOW;
        return 0;
    }
    return rst1;
}



int main(void){
    Parser parser;

    // 创建 Command 对象，由它负责输入缓冲区的全部动态内存（main 不碰 malloc/free）
    Command *cmd = command_create();
    if(cmd == NULL){
        fprintf(stderr, "Failed to read command.\n");
        return EXIT_COMMAND_READ_FAILED;
    }

    // 读取输入：Command 模块自行扩容并维护字符串
    int read_status = command_read_line(cmd);
    if(read_status == COMMAND_ERR_NOMEM || read_status == COMMAND_ERR_INVALID_ARG){
        fprintf(stderr, "Failed to read command.\n");
        command_destroy(cmd);
        return EXIT_COMMAND_READ_FAILED;
    }
    /* read_status == COMMAND_EOF 时，缓冲区中是一个空字符串，
     * 与原程序一样交给解析器处理（会得到“计算单元解析失败”，退出码为 ERR_INVALID_FACTOR）；
     * read_status == COMMAND_OK 时是正常读到的一行。 */

    // Parser 只是借用 Command 内部字符串的地址，不拥有这块内存；
    // 因此 cmd 必须在整个解析、计算过程中保持有效
    parser.error = 0;
    parser.p = command_get_data(cmd);

    double result;
    result = parse_expression(&parser);
    while(isspace((unsigned char)*parser.p)){
        parser.p ++;
    }

    // 错误处理，并检查表达式是否被完全消费！（即检查是否有剩余无法处理的字符）
    if(parser.error || *(parser.p) != '\0'){
        fprintf(stderr, "错误：");
        if(parser.error){
            const ErrorInfo *info = find_error_info(parser.error);
            if(info != NULL){
                fprintf(stderr, "%s", info->message);
                command_destroy(cmd);
                return info->exit_status;
            }
        }
        if(*(parser.p) != '\0'){
            fprintf(stderr, "表达式末尾存在非法字符！\n");
            command_destroy(cmd);
            return EXIT_TRAILING_CHARACTERS;
        }
    }

    printf("%lf\n", result);
    command_destroy(cmd);

    return 0;
}
