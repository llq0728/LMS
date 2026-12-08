#include "UI.h"
#include "Console.h"
#include "Storage.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

// ============================================================
// 构造
// ============================================================
UI::UI(Library& lib)
    : library_(lib), currentReader_(nullptr), today_(Date::today()) {
}

// ============================================================
// 主流程
// ============================================================
void UI::run() {
    mainLoop();
}

void UI::printHeader(const std::string& title) const {
    Console::clearScreen();
    Console::printLine('=');
    std::cout << "  " << title << std::endl;
    std::cout << "  图书馆：" << library_.getLibraryName()
        << "    系统日期：" << today_.toString() << std::endl;
    Console::printLine('=');
}

void UI::mainLoop() {
    bool running = true;
    while (running) {
        printHeader("图书馆借阅管理系统");
        std::cout << "  1. 读者登录" << std::endl;
        std::cout << "  2. 管理员登录" << std::endl;
        std::cout << "  3. 查看全部资源（无需登录）" << std::endl;
        std::cout << "  0. 退出系统" << std::endl;
        Console::printLine('-');

        std::string op = Console::readLine("请选择：");
        if (Console::eof()) {
            library_.saveAll();
            return;                       // 输入结束（Ctrl+D 或重定向文件读完）
        }
        if (op == "1") {
            doReaderLogin();
        }
        else if (op == "2") {
            doAdminLogin();
        }
        else if (op == "3") {
            printHeader("全部资源");
            library_.displayAllResources();
            Console::pause();
        }
        else if (op == "0") {
            // 退出前自动存盘，避免用户忘记保存
            library_.saveAll();
            std::cout << "  数据已保存，感谢使用，再见！" << std::endl;
            running = false;
        }
        else {
            std::cout << "  选项不存在，请重新输入。" << std::endl;
            Console::pause();
        }
    }
}

void UI::doReaderLogin() {
    printHeader("读者登录");
    std::string id = Console::readLine("读者编号（学号/工号）：");
    std::string pwd = Console::readLine("登录密码：");

    Reader* rd = library_.findReader(id);
    if (rd == nullptr) {
        std::cout << "  该编号不存在。" << std::endl;
        Console::pause();
        return;
    }
    if (!rd->checkPassword(pwd)) {
        std::cout << "  密码错误。" << std::endl;
        Console::pause();
        return;
    }

    currentReader_ = rd;
    std::cout << "  登录成功，欢迎 " << rd->getName() << " " << rd->getReaderType() << "！" << std::endl;
    Console::pause();
    readerLoop();
    currentReader_ = nullptr;      // 退出登录
}

void UI::doAdminLogin() {
    printHeader("管理员登录");
    std::string pwd = Console::readLine("管理员密码：");
    if (!library_.verifyAdmin(pwd)) {
        std::cout << "  密码错误。" << std::endl;
        Console::pause();
        return;
    }
    adminLoop();
}

// ============================================================
// 读者菜单
// ============================================================
void UI::readerLoop() {
    bool back = false;
    while (!back) {
        printHeader("读者菜单 —— " + currentReader_->getName()
            + "（" + currentReader_->getReaderType() + "）");
        std::cout << "  已借 " << currentReader_->getCurrentBorrowed()
            << "/" << currentReader_->maxBorrowCount() << " 本";
        if (currentReader_->getFine() > 0.001) {
            std::cout << "    待缴罚款 " << std::fixed << std::setprecision(2)
                << currentReader_->getFine() << " 元";
        }
        std::cout << std::endl;
        Console::printLine('-');
        std::cout << "  1. 检索资源" << std::endl;
        std::cout << "  2. 借阅资源" << std::endl;
        std::cout << "  3. 归还资源" << std::endl;
        std::cout << "  4. 续借资源" << std::endl;
        std::cout << "  5. 我的借阅记录" << std::endl;
        std::cout << "  6. 我的信息 / 缴罚款" << std::endl;
        std::cout << "  0. 退出登录" << std::endl;
        Console::printLine('-');

        std::string op = Console::readLine("请选择：");
        if (Console::eof()) return;
        if (op == "1")      readerSearch();
        else if (op == "2") readerBorrow();
        else if (op == "3") readerReturn();
        else if (op == "4") readerRenew();
        else if (op == "5") readerMyRecords();
        else if (op == "6") { readerMyInfo(); readerPayFine(); }
        else if (op == "0") back = true;
        else {
            std::cout << "  选项不存在，请重新输入。" << std::endl;
            Console::pause();
        }
    }
}

void UI::readerSearch() {
    printHeader("检索资源");
    std::string key = Console::readLine("输入关键词（书名 / 作者 / 编号，直接回车看全部）：");

    std::vector<Resource*> list;
    if (key.empty()) {
        list = library_.searchResources("");
    }
    else {
        list = library_.searchResources(key);
    }

    std::cout << "\n  命中 " << list.size() << " 项：" << std::endl;
    for (std::size_t i = 0; i < list.size(); ++i) {
        std::cout << "  [" << i + 1 << "] ";
        std::cout << list[i]->getTypeName()
            << " | " << list[i]->getResId()
            << " | " << list[i]->getTitle();
        if (list[i]->canBorrow()) {
            std::cout << " | 可借 " << (list[i]->totalCount() - list[i]->lentCount()) << " 本";
        }
        else {
            std::cout << " | 仅馆内阅读";
        }
        std::cout << std::endl;
    }
    Console::pause();
}

void UI::readerBorrow() {
    printHeader("借阅资源");
    std::string id = Console::readLine("输入资源编号：");

    Resource* res = library_.findResource(id);
    if (res == nullptr) {
        std::cout << "  " << borrowResultText(BorrowResult::ResourceNotFound) << std::endl;
        Console::pause();
        return;
    }

    // 借阅前先把规则摆出来，界面更友好
    std::cout << "\n  该资源借期基准：" << res->getBorrowDays() << " 天" << std::endl;
    std::cout << "  您（" << currentReader_->getReaderType() << "）的实际借期："
        << currentReader_->borrowDaysOf(*res) << " 天" << std::endl;
    if (res->canBorrow() == false) {
        std::cout << "  （提示：该资源为电子资源，可在馆内在线阅读）" << std::endl;
    }

    BorrowResult r = library_.borrowResource(*currentReader_, *res, today_);
    std::cout << "\n  " << borrowResultText(r) << std::endl;
    if (r == BorrowResult::Ok) {
        std::cout << "  请于 " << today_.addDays(currentReader_->borrowDaysOf(*res)).toString()
            << " 前归还。" << std::endl;
    }
    Console::pause();
}

void UI::readerReturn() {
    printHeader("归还资源");
    std::string id = Console::readLine("输入资源编号：");

    Resource* res = library_.findResource(id);
    if (res == nullptr) {
        std::cout << "  资源不存在。" << std::endl;
        Console::pause();
        return;
    }

    double fine = 0.0;
    int late = 0;
    if (!library_.returnResource(*currentReader_, *res, today_, fine, late)) {
        std::cout << "  归还失败：您没有该资源的在借记录。" << std::endl;
        Console::pause();
        return;
    }

    std::cout << "  归还成功。";
    if (late > 0) {
        std::cout << "逾期 " << late << " 天，产生罚款 "
            << std::fixed << std::setprecision(2) << fine << " 元。" << std::endl;
    }
    else {
        std::cout << "未逾期。" << std::endl;
    }
    Console::pause();
}

void UI::readerRenew() {
    printHeader("续借资源");
    std::string id = Console::readLine("输入资源编号：");

    Resource* res = library_.findResource(id);
    if (res == nullptr) {
        std::cout << "  资源不存在。" << std::endl;
        Console::pause();
        return;
    }

    if (library_.renewResource(*currentReader_, *res, today_)) {
        std::cout << "  续借成功，新的到期日："
            << today_.addDays(currentReader_->borrowDaysOf(*res)).toString() << std::endl;
    }
    else {
        std::cout << "  续借失败：没有在借记录，或已经逾期。" << std::endl;
    }
    Console::pause();
}

void UI::readerMyRecords() {
    printHeader("我的借阅记录");
    std::vector<BorrowRecord> list = library_.getReaderRecords(currentReader_->getReaderId());

    if (list.empty()) {
        std::cout << "  暂无借阅记录。" << std::endl;
        Console::pause();
        return;
    }

    std::cout << "  共 " << list.size() << " 条记录：" << std::endl;
    Console::printLine('-');
    for (std::size_t i = 0; i < list.size(); ++i) {
        const BorrowRecord& rec = list[i];
        Resource* res = library_.findResource(rec.getResId());
        std::string title = (res != nullptr ? res->getTitle() : "（已下架）");

        std::cout << "  [" << i + 1 << "] " << title << std::endl;
        std::cout << "      借出：" << rec.getBorrowDate().toString()
            << "   应还：" << rec.getDueDate().toString();
        if (rec.isReturned()) {
            std::cout << "   状态：已归还（" << rec.getReturnDate().toString() << "）";
            if (rec.getFine() > 0.001) {
                std::cout << "   罚款 " << std::fixed << std::setprecision(2) << rec.getFine() << " 元";
            }
        }
        else {
            int late = rec.overdueDays(today_, 0);
            if (late > 0) {
                std::cout << "   状态：在借【已逾期 " << late << " 天】";
            }
            else {
                std::cout << "   状态：在借";
            }
        }
        std::cout << std::endl;
    }
    Console::pause();
}

void UI::readerMyInfo() {
    printHeader("我的信息");
    currentReader_->display();
    Console::pause();
}

void UI::readerPayFine() {
    if (currentReader_->getFine() <= 0.001) return;   // 没欠款就不打扰

    std::cout << "\n  您有待缴罚款 " << std::fixed << std::setprecision(2)
        << currentReader_->getFine() << " 元。" << std::endl;
    std::string ans = Console::readLine("  现在缴纳吗？（y/n）：");
    if (ans != "y" && ans != "Y") return;

    double money = Console::readDouble("  缴纳金额：");
    if (currentReader_->payFine(money)) {
        std::cout << "  缴费成功，剩余欠款 "
            << std::fixed << std::setprecision(2) << currentReader_->getFine() << " 元。"
            << std::endl;
    }
    else {
        std::cout << "  缴费失败：金额需大于 0 且不超过欠款额。" << std::endl;
    }
    Console::pause();
}

// ============================================================
// 管理员菜单
// ============================================================
void UI::adminLoop() {
    bool back = false;
    while (!back) {
        printHeader("管理员菜单");
        std::cout << "  ---- 资源管理 ----" << std::endl;
        std::cout << "   1. 添加资源" << std::endl;
        std::cout << "   2. 删除资源" << std::endl;
        std::cout << "   3. 增加 / 减少馆藏数量" << std::endl;
        std::cout << "   4. 修改资源信息" << std::endl;
        std::cout << "   5. 查看全部资源" << std::endl;
        std::cout << "   6. 按关键词查找资源" << std::endl;
        std::cout << "  ---- 读者管理 ----" << std::endl;
        std::cout << "   7. 添加读者" << std::endl;
        std::cout << "   8. 删除读者" << std::endl;
        std::cout << "   9. 修改读者信息" << std::endl;
        std::cout << "  10. 查看全部读者" << std::endl;
        std::cout << "  ---- 借阅与统计 ----" << std::endl;
        std::cout << "  11. 查看全部借阅记录" << std::endl;
        std::cout << "  12. 统计信息" << std::endl;
        std::cout << "  13. 借阅热门排行" << std::endl;
        std::cout << "  14. 导出借阅报表" << std::endl;
        std::cout << "  ---- 系统 ----" << std::endl;
        std::cout << "  15. 保存数据" << std::endl;
        std::cout << "  16. 重新加载数据" << std::endl;
        std::cout << "  17. 设置系统日期" << std::endl;
        std::cout << "   0. 退出登录" << std::endl;
        Console::printLine('-');

        std::string op = Console::readLine("请选择：");
        if (Console::eof()) return;
        if (op == "1")       adminAddResource();
        else if (op == "2")  adminRemoveResource();
        else if (op == "3")  adminChangeCount();
        else if (op == "4")  adminEditResource();
        else if (op == "5")  adminListResources();
        else if (op == "6")  adminSearchResource();
        else if (op == "7")  adminAddReader();
        else if (op == "8")  adminRemoveReader();
        else if (op == "9")  adminEditReader();
        else if (op == "10") adminListReaders();
        else if (op == "11") adminAllRecords();
        else if (op == "12") adminStatistics();
        else if (op == "13") adminTopRank();
        else if (op == "14") adminExportReport();
        else if (op == "15") adminSave();
        else if (op == "16") adminLoad();
        else if (op == "17") adminSetDate();
        else if (op == "0")  back = true;
        else {
            std::cout << "  选项不存在，请重新输入。" << std::endl;
            Console::pause();
        }
    }
}

void UI::adminAddResource() {
    printHeader("添加资源");
    std::cout << "  资源类型：1-图书  2-杂志  3-电子资源" << std::endl;
    std::string type = Console::readLine("请选择类型：");

    std::string id = Console::readLine("资源编号：");
    std::string title = Console::readLine("标题（书名 / 刊名）：");
    std::string auth = Console::readLine("作者 / 主办单位：");
    std::string pub = Console::readLine("出版社 / 发布方：");
    int days = Console::readInt("借阅期限（天）：");
    if (days <= 0) days = 30;

    Resource* res = nullptr;
    if (type == "1") {
        std::string isbn = Console::readLine("ISBN（10 或 13 位数字）：");
        if (!Book::isValidIsbn(isbn)) {
            std::cout << "  ISBN 格式不合法，添加失败。" << std::endl;
            Console::pause();
            return;
        }
        int pages = Console::readInt("页数：");
        int total = Console::readInt("馆藏总数：");
        res = new Book(id, title, auth, pub, isbn, pages, total, days);
    }
    else if (type == "2") {
        std::string issn = Console::readLine("ISSN（形如 0254-4164）：");
        if (!Magazine::isValidIssn(issn)) {
            std::cout << "  ISSN 格式不合法，添加失败。" << std::endl;
            Console::pause();
            return;
        }
        int year = Console::readInt("出版年份：");
        int issue = Console::readInt("期号：");
        int total = Console::readInt("馆藏总数：");
        res = new Magazine(id, title, auth, pub, issn, year, issue, total, days);
    }
    else if (type == "3") {
        std::string format = Console::readLine("文件格式（PDF / EPUB）：");
        double size = Console::readDouble("文件大小（MB）：");
        res = new EResource(id, title, auth, pub, format, size, days);
    }
    else {
        std::cout << "  类型不存在，添加失败。" << std::endl;
        Console::pause();
        return;
    }

    if (library_.addResource(res)) {
        std::cout << "  添加成功。" << std::endl;
    }
    else {
        std::cout << "  添加失败：编号已存在。" << std::endl;
        delete res;                     // 未入账的对象必须自己释放
    }
    Console::pause();
}

void UI::adminRemoveResource() {
    printHeader("删除资源");
    std::string id = Console::readLine("要删除的资源编号：");
    if (library_.removeResource(id)) {
        std::cout << "  删除成功。" << std::endl;
    }
    else {
        std::cout << "  删除失败：编号不存在，或该资源仍有未归还的借阅。" << std::endl;
    }
    Console::pause();
}

void UI::adminChangeCount() {
    printHeader("增减馆藏");
    std::string id = Console::readLine("资源编号：");
    Resource* res = library_.findResource(id);
    if (res == nullptr) {
        std::cout << "  资源不存在。" << std::endl;
        Console::pause();
        return;
    }
    res->display();

    std::cout << "\n  1-增加馆藏   2-减少馆藏" << std::endl;
    std::string op = Console::readLine("请选择：");
    int n = Console::readInt("数量：");
    if (n <= 0) {
        std::cout << "  数量必须大于 0。" << std::endl;
        Console::pause();
        return;
    }

    int delta = (op == "2") ? -n : n;
    if (library_.changeResourceCount(id, delta)) {
        std::cout << "  操作成功，当前：" << std::endl;
        res->display();
    }
    else {
        std::cout << "  操作失败：电子资源没有馆藏概念，或数量将少于已借出数。" << std::endl;
    }
    Console::pause();
}

void UI::adminEditResource() {
    printHeader("修改资源信息");
    std::string id = Console::readLine("资源编号：");
    Resource* res = library_.findResource(id);
    if (res == nullptr) {
        std::cout << "  资源不存在。" << std::endl;
        Console::pause();
        return;
    }
    res->display();

    std::cout << "\n  直接回车表示不修改该项。" << std::endl;
    std::string t = Console::readLine("新标题：");
    if (!t.empty()) res->setTitle(t);

    std::string a = Console::readLine("新作者：");
    if (!a.empty()) res->setAuthor(a);

    std::string p = Console::readLine("新出版社：");
    if (!p.empty()) res->setPublisher(p);

    std::string d = Console::readLine("新借阅期限（天）：");
    if (!d.empty()) {
        std::istringstream is(d);
        int days = 0;
        if (is >> days && days > 0) res->setBorrowDays(days);
    }

    std::cout << "  修改完成，当前信息：" << std::endl;
    res->display();
    Console::pause();
}

void UI::adminListResources() {
    printHeader("全部资源");
    library_.displayAllResources();
    Console::pause();
}

void UI::adminSearchResource() {
    printHeader("查找资源");
    std::string key = Console::readLine("关键词：");
    std::vector<Resource*> list = library_.searchResources(key);
    std::cout << "\n  命中 " << list.size() << " 项：" << std::endl;
    for (std::size_t i = 0; i < list.size(); ++i) {
        std::cout << "  ---- 第 " << i + 1 << " 项 ----" << std::endl;
        list[i]->display();
    }
    Console::pause();
}

void UI::adminAddReader() {
    printHeader("添加读者");
    std::cout << "  读者类型：1-本科生  2-研究生  3-教师" << std::endl;
    std::string type = Console::readLine("请选择类型：");

    std::string id = Console::readLine("读者编号：");
    std::string name = Console::readLine("姓名：");
    std::string pwd = Console::readLine("登录密码：");
    std::string dept = Console::readLine("院系：");

    Reader* rd = nullptr;
    if (type == "1") {
        std::string grade = Console::readLine("年级（如 2024级）：");
        rd = new Student(id, name, pwd, dept, grade);
    }
    else if (type == "2") {
        std::string major = Console::readLine("专业：");
        std::string tutor = Console::readLine("导师：");
        rd = new Postgraduate(id, name, pwd, dept, major, tutor);
    }
    else if (type == "3") {
        std::string title = Console::readLine("职称：");
        rd = new Teacher(id, name, pwd, dept, title);
    }
    else {
        std::cout << "  类型不存在，添加失败。" << std::endl;
        Console::pause();
        return;
    }

    if (library_.addReader(rd)) {
        std::cout << "  添加成功。" << std::endl;
    }
    else {
        std::cout << "  添加失败：编号已存在。" << std::endl;
        delete rd;
    }
    Console::pause();
}

void UI::adminRemoveReader() {
    printHeader("删除读者");
    std::string id = Console::readLine("要删除的读者编号：");
    if (library_.removeReader(id)) {
        std::cout << "  删除成功。" << std::endl;
    }
    else {
        std::cout << "  删除失败：编号不存在，或该读者还有未归还的图书。" << std::endl;
    }
    Console::pause();
}

void UI::adminEditReader() {
    printHeader("修改读者信息");
    std::string id = Console::readLine("读者编号：");
    Reader* rd = library_.findReader(id);
    if (rd == nullptr) {
        std::cout << "  读者不存在。" << std::endl;
        Console::pause();
        return;
    }
    rd->display();

    std::cout << "\n  直接回车表示不修改。" << std::endl;
    std::string n = Console::readLine("新姓名：");
    if (!n.empty()) rd->setName(n);

    std::string d = Console::readLine("新院系：");
    if (!d.empty()) rd->setDepartment(d);

    std::string p = Console::readLine("新密码：");
    if (!p.empty()) rd->setPassword(p);

    std::cout << "  修改完成。" << std::endl;
    Console::pause();
}

void UI::adminListReaders() {
    printHeader("全部读者");
    library_.displayAllReaders();
    Console::pause();
}

void UI::adminAllRecords() {
    printHeader("全部借阅记录");
    std::vector<BorrowRecord> list = library_.getAllRecords();

    if (list.empty()) {
        std::cout << "  暂无记录。" << std::endl;
        Console::pause();
        return;
    }

    std::cout << "  共 " << list.size() << " 条：" << std::endl;
    Console::printLine('-');
    for (std::size_t i = 0; i < list.size(); ++i) {
        const BorrowRecord& rec = list[i];
        Reader* rd = library_.findReader(rec.getReaderId());
        Resource* res = library_.findResource(rec.getResId());

        std::cout << "  [" << i + 1 << "] "
            << (rd != nullptr ? rd->getName() : "（已注销）")
            << " 借《" << (res != nullptr ? res->getTitle() : "（已下架）") << "》"
            << std::endl;
        std::cout << "      借出 " << rec.getBorrowDate().toString()
            << "   应还 " << rec.getDueDate().toString();
        if (rec.isReturned()) {
            std::cout << "   已还 " << rec.getReturnDate().toString()
                << "   罚款 " << std::fixed << std::setprecision(2) << rec.getFine() << " 元";
        }
        else {
            int late = rec.overdueDays(today_, 0);
            std::cout << "   在借" << (late > 0 ? "（逾期）" : "");
        }
        std::cout << std::endl;
    }
    Console::pause();
}

void UI::adminStatistics() {
    printHeader("统计信息");
    library_.showStatistics();
    Console::pause();
}

void UI::adminTopRank() {
    printHeader("借阅热门排行");
    int n = Console::readInt("查看前几名（回车默认 5）：");
    if (n <= 0) n = 5;

    std::vector<std::pair<std::string, int> > rank = library_.topBorrowedResources(n);
    if (rank.empty()) {
        std::cout << "  暂无借阅数据。" << std::endl;
        Console::pause();
        return;
    }

    Console::printLine('-');
    for (std::size_t i = 0; i < rank.size(); ++i) {
        std::cout << "  第 " << i + 1 << " 名  《" << rank[i].first
            << "》  被借 " << rank[i].second << " 次" << std::endl;
    }
    Console::pause();
}

// 扩展功能：把借阅台账导出成 CSV，方便用 Excel 打开做报表
void UI::adminExportReport() {
    printHeader("导出借阅报表");
    std::string filename = Console::readLine("文件名（默认 report.csv）：");
    if (filename.empty()) filename = "report.csv";

    std::ofstream fout(filename.c_str());
    if (!fout.is_open()) {
        std::cout << "  文件打开失败。" << std::endl;
        Console::pause();
        return;
    }

    fout << "读者编号,读者姓名,资源编号,资源名称,借出日期,应还日期,归还日期,状态,罚款" << std::endl;

    const std::vector<BorrowRecord>& list = library_.getAllRecords();
    for (std::size_t i = 0; i < list.size(); ++i) {
        const BorrowRecord& rec = list[i];
        Reader* rd = library_.findReader(rec.getReaderId());
        Resource* res = library_.findResource(rec.getResId());

        fout << rec.getReaderId() << ','
            << (rd != nullptr ? rd->getName() : "已注销") << ','
            << rec.getResId() << ','
            << (res != nullptr ? res->getTitle() : "已下架") << ','
            << rec.getBorrowDate().toString() << ','
            << rec.getDueDate().toString() << ','
            << (rec.isReturned() ? rec.getReturnDate().toString() : std::string("-")) << ','
            << (rec.isReturned() ? "已归还" : "在借") << ','
            << std::fixed << std::setprecision(2) << rec.getFine() << std::endl;
    }
    fout.close();

    std::cout << "  已导出 " << list.size() << " 条记录到 " << filename << std::endl;
    Console::pause();
}

void UI::adminSave() {
    printHeader("保存数据");
    if (library_.saveAll()) {
        std::cout << "  保存成功：resources.txt / readers.txt / records.txt" << std::endl;
    }
    else {
        std::cout << "  保存失败，请检查目录写入权限。" << std::endl;
    }
    Console::pause();
}

void UI::adminLoad() {
    printHeader("重新加载数据");
    std::cout << "  注意：当前内存中的数据将被文件内容覆盖。" << std::endl;
    std::string ans = Console::readLine("确认继续？（y/n）：");
    if (ans != "y" && ans != "Y") return;

    library_.loadAll();
    std::cout << "  加载完成，当前共 " << library_.getResourceCount() << " 项资源，"
        << library_.getReaderCount() << " 位读者。" << std::endl;
    Console::pause();
}

// 扩展功能：模拟日期，方便演示逾期和罚款
void UI::adminSetDate() {
    printHeader("设置系统日期");
    std::cout << "  当前系统日期：" << today_.toString() << std::endl;
    std::cout << "  作用：演示时可以把日期往后调，观察逾期罚款的计算。" << std::endl;

    Date d;
    if (readDateFromInput("新日期（YYYY-MM-DD，直接回车保持不变）：", d)) {
        today_ = d;
        std::cout << "  已设置为 " << today_.toString() << std::endl;
    }
    Console::pause();
}

bool UI::readDateFromInput(const std::string& prompt, Date& out) const {
    std::string s = Console::readLine(prompt);
    if (s.empty()) return false;

    Date d(s);
    // 若解析失败会退回到 1900-01-01，用它判断输入是否合法
    if (d.getYear() == 1900 && d.getMonth() == 1 && d.getDay() == 1) {
        std::cout << "  日期格式不正确，未做修改。" << std::endl;
        return false;
    }
    out = d;
    return true;
}

void UI::showResourceDetail(const Resource* res) const {
    if (res == nullptr) return;
    res->display();
}
