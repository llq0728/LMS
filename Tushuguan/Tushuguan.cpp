// ============================================================
// 面向对象程序设计（C++）课程设计
// 题目：图书馆借阅管理系统
//
// 用到的知识点（对应实验一到实验六）：
//   实验一 类与对象      —— Date 类、Book 类的 ISBN 校验、构造/析构/三法则
//   实验二 组合与依赖    —— Library 组合 Resource/Reader，借还函数以引用传参
//   实验三 继承与派生    —— Resource -> PaperResource -> Book/Magazine，
//                          Resource -> EResource，Reader -> Student/Postgraduate/Teacher
//   实验四 多态与虚函数  —— 纯虚函数 + 基类指针容器，借阅规则由子类各自实现
//   实验五 vector        —— 用 vector<Resource*> / vector<Reader*> 统一管理对象
//   实验六 输入输出流    —— fstream 保存与读取资源、读者、借阅记录
//
// 编译：g++ -std=c++20 -o LibrarySystem *.cpp
// ============================================================
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "Library.h"
#include "UI.h"

int main() {
#ifdef _WIN32
    // 让 Windows 控制台按 UTF-8 输出/输入，配合 /utf-8 编译选项避免中文乱码
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // Library 是栈对象：离开作用域自动析构，无需 delete
    Library library("西南科技大学图书馆");

    // 优先从数据文件读取；文件不存在（首次运行）则预置示例数据
    library.loadAll();
    if (library.getResourceCount() == 0 && library.getReaderCount() == 0) {
        library.bootstrapDemoData();
        std::cout << "首次运行，已生成示例数据。" << std::endl;
    }

    // UI 只持有 Library 的引用，不负责它的生命周期
    UI ui(library);
    ui.run();

    return 0;
}
