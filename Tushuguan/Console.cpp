#include "Console.h"

#include <cstdlib>
#include <limits>

// ============================================================
// 为什么原程序会"闪退 / 刷屏"？
//   cin >> 变量 只取走数据，把 '\n' 留在缓冲区里；
//   下一次 cin.get() 立刻读到这个 '\n'，pause 形同虚设，
//   菜单 while 循环瞬间又转一圈并 system("cls")，看起来就是闪退。
// 这里的做法：
//   1) 每读完一个值，就把该行剩下的字符全部丢掉（含 '\n'）；
//   2) 一旦进入失败状态，先 cin.clear() 恢复，再丢弃整行。
// ============================================================

std::string Console::readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        // 输入流已结束（例如被重定向到文件末尾），返回空串，
        // 由调用方通过 Console::eof() 判断并退出，避免死循环
        line.clear();
    }
    return line;
}

bool Console::eof() {
    return std::cin.eof();
}

int Console::readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int value = 0;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        // 输入非法：恢复流状态 -> 丢弃这一行 -> 重新输入
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  输入不合法，请输入整数。" << std::endl;
    }
}

double Console::readDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        double value = 0.0;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  输入不合法，请输入数字。" << std::endl;
    }
}

void Console::pause() {
    std::cout << "\n按回车键继续..." << std::flush;
    // 若输入流已到结尾（例如被重定向到文件），直接返回，避免永远等待
    if (std::cin.eof()) {
        std::cout << std::endl;
        return;
    }
    std::string dummy;
    if (!std::getline(std::cin, dummy)) {
        std::cin.clear();     // 拿到 EOF 后恢复流状态，让后续菜单仍可读取
    }
    std::cout << std::endl;
}

void Console::clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}

void Console::printLine(char ch, int width) {
    std::cout << std::string(width, ch) << std::endl;
}
