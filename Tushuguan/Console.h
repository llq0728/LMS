#ifndef CONSOLE_H
#define CONSOLE_H

#include <iostream>
#include <string>

// ============================================================
// 控制台辅助类（实验六：输入输出流 的使用包装）
// 把 "安全读取一行" / "读取整数" / "暂停" / "清屏" 这些重复劳动收进来。
//
// 之所以不写成全局函数，是为了避免全局状态；
// 所有成员都是 static，因为这类工具不保存任何数据，只提供功能。
// ============================================================
class Console {
public:
    // 输出提示并读取一整行（允许中间有空格，如书名）
    // 若输入流已结束（EOF），返回空串并把 eof 标记置位
    static std::string readLine(const std::string& prompt);

    // 输入流是否已经结束（配合 readLine 判断是否该退出程序）
    static bool eof();

    // 输出提示并读取一个整数，输入非法时重新输入
    static int readInt(const std::string& prompt);

    // 输出提示并读取一个浮点数，输入非法时重新输入
    static double readDouble(const std::string& prompt);

    // 暂停，等待用户按回车
    static void pause();

    // 清屏（Windows 用 cls，其它系统用 ANSI 转义序列）
    static void clearScreen();

    // 输出一行分隔线
    static void printLine(char ch = '-', int width = 64);
};

#endif // CONSOLE_H
