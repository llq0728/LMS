#ifndef UI_H
#define UI_H

#include <string>

#include "Date.h"
#include "Library.h"
#include "Reader.h"

// ============================================================
// 界面类（原程序用全局变量 + 全 static 函数实现，本类做了两点改造）
//
//   1) 去掉全局变量 lib / currentReader
//      改为私有成员 library_ 和 currentReader_，谁拥有数据一目了然；
//   2) 去掉所有 static
//      界面是一个真实的对象，由 main 创建一次，生命周期清楚。
// ============================================================
class UI {
public:
    explicit UI(Library& lib);

    void run();                              // 程序主循环：登录 -> 菜单 -> 退出

private:
    Library& library_;                       // 引用：只"使用"图书馆，不负责它的生死
    Reader* currentReader_;                 // 当前登录的读者，未登录为 nullptr
    Date     today_;                         // 本次运行使用的"今天"（可模拟日期）

    // ---------- 顶层菜单 ----------
    void mainLoop();
    void doReaderLogin();
    void doAdminLogin();

    // ---------- 读者菜单 ----------
    void readerLoop();
    void readerSearch();
    void readerBorrow();
    void readerReturn();
    void readerRenew();
    void readerMyRecords();
    void readerMyInfo();
    void readerPayFine();

    // ---------- 管理员菜单 ----------
    void adminLoop();
    void adminAddResource();
    void adminRemoveResource();
    void adminChangeCount();
    void adminEditResource();
    void adminListResources();
    void adminSearchResource();

    void adminAddReader();
    void adminRemoveReader();
    void adminEditReader();
    void adminListReaders();

    void adminAllRecords();
    void adminStatistics();
    void adminTopRank();
    void adminExportReport();
    void adminSave();
    void adminLoad();
    void adminSetDate();

    // ---------- 公共小工具 ----------
    void showResourceDetail(const Resource* res) const;
    void printHeader(const std::string& title) const;
    bool readDateFromInput(const std::string& prompt, Date& out) const;
};

#endif // UI_H
