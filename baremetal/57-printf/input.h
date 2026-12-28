#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

/**
 * enum input_status - 提交一行后的解析结果
 * @INPUT_OK: 已取得两个有效整数
 * @INPUT_INVALID: 格式错误或操作数超出 int 范围
 * @INPUT_TOO_LONG: 输入超长，已丢弃至行尾
 */
enum input_status {
	INPUT_OK,
	INPUT_INVALID,
	INPUT_TOO_LONG,
};

/**
 * read_pair() - 回显并读取一行以空格或制表符分隔的两个十进制整数
 * @skip_lf: 非空指针，调用者首次初始化为 false，随后保留跨行状态
 * @first: 第一个整数的有效输出地址
 * @second: 第二个整数的有效输出地址，不能与 @first 相同
 *
 * Context: 在主循环中独占 UART1，轮询至 CR 或 LF。
 * Return: 仅返回 INPUT_OK 时写入两个结果，否则保持原值。
 */
enum input_status read_pair(bool *skip_lf, int *first, int *second);

#endif
