# Calculator v1.1

A command-line calculator written in C11. It reads one arithmetic expression from standard input, evaluates it using `double` precision, and prints the result with six digits after the decimal point. It exits after processing the first line.

## Build and run

The supplied Makefile uses GCC and links against the math library (`-lm`). Run these commands from the project directory:

```sh
make
./main
```

Type an expression and press Enter. You can also use `make run` to build and launch the calculator, or `make clean` to remove the executable and object files.

To pass an expression from a shell script, pipe it directly to the executable:

```sh
printf '%s\n' '2(3 + 4) - 1e-1' | ./main
# 13.900000
```

## Supported expressions

| Feature | Expression | Output |
| --- | --- | --- |
| Addition, subtraction, multiplication, and division | `2 + 3 * 4 - 8 / 2` | `10.000000` |
| Nested parentheses | `(2 + (3 * 4)) / 2` | `7.000000` |
| Unary `+` and `-`, including repeated signs | `--2 + -(+3)` | `-1.000000` |
| Decimal numbers and scientific notation | `.5 + 1e-1` | `0.600000` |
| Implicit multiplication before `(` | `2(3 + 4)` | `14.000000` |
| Implicit multiplication between groups | `(1 + 2)(3 + 4)` | `21.000000` |
| Implicit multiplication after `)` when the next number begins with a digit | `(1 + 2)4` | `12.000000` |

Whitespace is allowed between tokens. Unary signs bind more tightly than multiplication and division, which bind more tightly than addition and subtraction. Explicit and implicit multiplication have the same precedence as division, and operations at each binary precedence level are evaluated left to right. For example, `8 / 2(2 + 2)` evaluates to `16.000000`.

Two adjacent numbers such as `2 3` are not treated as multiplication. After `)`, use an explicit `*` before a number starting with a decimal point, as in `(1 + 2) * .5`. The calculator does not support `%`, `^`, variables, or functions.

## Exit codes

Results are written to standard output; error messages are written to standard error. Most error messages are in Chinese.

| Code | Meaning |
| --- | --- |
| `0` | Evaluation succeeded. |
| `1` | Invalid number, non-finite value, or numeric literal outside the `double` range. |
| `2` | Missing or unrecognized operand, including blank input or end-of-file before any input. |
| `3` | A parsed parenthesized expression is missing its closing `)`. |
| `4` | Division by zero. |
| `5` | The computed value is not finite, such as after arithmetic overflow. |
| `6` | Unexpected trailing characters after an otherwise valid expression, such as an extra `)`. |
| `7` | The input buffer could not be created or grown, or the input object was invalid. |

## Source files

| File | Role |
| --- | --- |
| [main.c](main.c) | Program entry point, recursive-descent parser, evaluator, and error reporting. |
| [command.c](command.c), [command.h](command.h) | Input module that owns and grows the line buffer as needed. The parser borrows a read-only pointer to the buffer. |
| [Makefile](Makefile) | Builds `main` from `main.c` and `command.c`. |
| [calculator.c](calculator.c) | Earlier standalone implementation with its own `main` function. It is not part of the v1.1 build. |

---

# 计算器 v1.1

一个用 C11 编写的命令行计算器。它从标准输入读取一条算术表达式，使用 `double` 精度求值，并输出保留小数点后六位的结果。处理完第一行后，程序即退出。

## 构建与运行

项目自带的 Makefile 使用 GCC，并链接数学库（`-lm`）。在项目目录中执行以下命令：

```sh
make
./main
```

输入表达式后按回车。也可以用 `make run` 构建并启动计算器，或用 `make clean` 删除可执行文件和目标文件。

在 Shell 脚本中，可以通过管道将表达式直接传给可执行文件：

```sh
printf '%s\n' '2(3 + 4) - 1e-1' | ./main
# 13.900000
```

## 支持的表达式

| 功能 | 表达式 | 输出 |
| --- | --- | --- |
| 加、减、乘、除 | `2 + 3 * 4 - 8 / 2` | `10.000000` |
| 嵌套括号 | `(2 + (3 * 4)) / 2` | `7.000000` |
| 一元 `+` 和 `-`，可连续使用 | `--2 + -(+3)` | `-1.000000` |
| 小数和科学计数法 | `.5 + 1e-1` | `0.600000` |
| `(` 前的隐式乘法 | `2(3 + 4)` | `14.000000` |
| 两组括号之间的隐式乘法 | `(1 + 2)(3 + 4)` | `21.000000` |
| `)` 后接以数字开头的数时的隐式乘法 | `(1 + 2)4` | `12.000000` |

表达式的各个记号之间允许有空白字符。一元正负号的优先级高于乘除，乘除的优先级高于加减。显式乘法、隐式乘法和除法优先级相同；同一优先级的二元运算从左到右求值。例如，`8 / 2(2 + 2)` 的结果是 `16.000000`。

两个相邻的数（如 `2 3`）不会被视为乘法。若 `)` 后的数以小数点开头，必须显式写出 `*`，例如 `(1 + 2) * .5`。计算器不支持 `%`、`^`、变量或函数。

## 退出码

计算结果写入标准输出，错误消息写入标准错误。大部分错误消息为中文。

| 退出码 | 含义 |
| --- | --- |
| `0` | 求值成功。 |
| `1` | 数字无效、数值非有限，或数字字面量超出 `double` 的范围。 |
| `2` | 缺少操作数或无法识别操作数，包括输入为空或尚未读到任何内容就遇到文件结束。 |
| `3` | 已解析的括号内表达式缺少配对的右括号 `)`。 |
| `4` | 除数为零。 |
| `5` | 计算结果为非有限值，例如算术运算溢出。 |
| `6` | 原本有效的表达式后存在意外字符，例如多余的右括号 `)`。 |
| `7` | 无法创建或扩展输入缓冲区，或输入对象无效。 |

## 源文件

| 文件 | 用途 |
| --- | --- |
| [main.c](main.c) | 程序入口、递归下降解析、表达式求值和错误报告。 |
| [command.c](command.c)、[command.h](command.h) | 输入模块，负责管理输入行的缓冲区并按需扩容。解析器只借用缓冲区的只读指针。 |
| [Makefile](Makefile) | 将 `main.c` 和 `command.c` 构建为 `main`。 |
| [calculator.c](calculator.c) | 早期的单文件实现，自带 `main` 函数，不参与 v1.1 的构建。 |
