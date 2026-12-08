#include "Library.h"
#include "Storage.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

// ============================================================
// 枚举转文字
// ============================================================
std::string borrowResultText(BorrowResult r) {
    switch (r) {
    case BorrowResult::Ok:              return "借阅成功";
    case BorrowResult::ReaderNotFound:  return "读者不存在";
    case BorrowResult::ResourceNotFound:return "资源不存在";
    case BorrowResult::NotAllowed:      return "当前身份不允许借阅该类资源";
    case BorrowResult::NoStock:         return "馆藏已全部借出 / 该资源不可外借";
    case BorrowResult::LimitReached:    return "已达到最大借阅数量";
    case BorrowResult::HasFine:         return "存在未缴罚款，请先缴清";
    case BorrowResult::AlreadyBorrowed: return "这本书尚未归还，不能重复借阅";
    }
    return "未知错误";
}

// ============================================================
// 构造 / 析构
// ============================================================
Library::Library(const std::string& name)
    : libraryName_(name), adminPassword_("admin123") {
}

Library::~Library() {
    clearAll();
}

// 释放所有堆对象，防止内存泄漏
void Library::clearAll() {
    for (std::size_t i = 0; i < resources_.size(); ++i) {
        delete resources_[i];
    }
    resources_.clear();

    for (std::size_t i = 0; i < readers_.size(); ++i) {
        delete readers_[i];
    }
    readers_.clear();

    records_.clear();
}

// ============================================================
// 资源管理
// ============================================================
bool Library::addResource(Resource* res) {
    if (res == nullptr) return false;
    // 编号重复则拒绝，避免台账出现两条同号资源
    if (findResource(res->getResId()) != nullptr) {
        return false;
    }
    resources_.push_back(res);
    return true;
}

bool Library::removeResource(const std::string& id) {
    // 还有未归还的借阅记录时不允许删除
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getResId() == id && !records_[i].isReturned()) {
            return false;
        }
    }

    for (std::vector<Resource*>::iterator it = resources_.begin();
        it != resources_.end(); ++it) {
        if ((*it)->getResId() == id) {
            delete* it;                 // 虚析构，正确释放派生类部分
            resources_.erase(it);
            return true;
        }
    }
    return false;
}

Resource* Library::findResource(const std::string& id) const {
    for (std::size_t i = 0; i < resources_.size(); ++i) {
        if (resources_[i]->getResId() == id) return resources_[i];
    }
    return nullptr;
}

std::vector<Resource*> Library::searchResources(const std::string& keyword) const {
    std::vector<Resource*> hit;
    for (std::size_t i = 0; i < resources_.size(); ++i) {
        Resource* r = resources_[i];
        if (r->getTitle().find(keyword) != std::string::npos ||
            r->getAuthor().find(keyword) != std::string::npos ||
            r->getResId().find(keyword) != std::string::npos) {
            hit.push_back(r);
        }
    }
    return hit;
}

void Library::displayAllResources() const {
    if (resources_.empty()) {
        std::cout << "  （暂无资源）" << std::endl;
        return;
    }
    std::cout << "共 " << resources_.size() << " 项资源：" << std::endl;
    for (std::size_t i = 0; i < resources_.size(); ++i) {
        std::cout << "[" << i + 1 << "] ";
        resources_[i]->display();       // 多态：不同类型输出不同内容
    }
}

bool Library::changeResourceCount(const std::string& id, int delta) {
    Resource* res = findResource(id);
    if (res == nullptr) return false;

    // 只有纸质资源才有"数量"概念
    PaperResource* paper = dynamic_cast<PaperResource*>(res);
    if (paper == nullptr) return false;

    int newTotal = paper->totalCount() + delta;
    if (newTotal < paper->lentCount()) return false;   // 不能少于已借出数量

    paper->setTotalCount(newTotal);
    return true;
}

// ============================================================
// 读者管理
// ============================================================
bool Library::addReader(Reader* rd) {
    if (rd == nullptr) return false;
    if (findReader(rd->getReaderId()) != nullptr) return false;
    readers_.push_back(rd);
    return true;
}

bool Library::removeReader(const std::string& id) {
    // 还有书没还就不允许注销
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getReaderId() == id && !records_[i].isReturned()) {
            return false;
        }
    }

    for (std::vector<Reader*>::iterator it = readers_.begin();
        it != readers_.end(); ++it) {
        if ((*it)->getReaderId() == id) {
            delete* it;
            readers_.erase(it);
            return true;
        }
    }
    return false;
}

Reader* Library::findReader(const std::string& id) const {
    for (std::size_t i = 0; i < readers_.size(); ++i) {
        if (readers_[i]->getReaderId() == id) return readers_[i];
    }
    return nullptr;
}

void Library::displayAllReaders() const {
    if (readers_.empty()) {
        std::cout << "  （暂无读者）" << std::endl;
        return;
    }
    std::cout << "共 " << readers_.size() << " 位读者：" << std::endl;
    for (std::size_t i = 0; i < readers_.size(); ++i) {
        readers_[i]->display();         // 多态：三类读者输出各自字段
    }
}

// ============================================================
// 核心业务：借书
//
// 这里就是"同一段代码，学生和教师走不同流程"的关键：
//   reader.canBorrowResource / reader.maxBorrowCount /
//   reader.borrowDaysOf / reader.fineDiscount 全是虚函数，
//   由运行时的实际对象类型决定，Library 完全不知道具体是谁。
// ============================================================
BorrowResult Library::borrowResource(Reader& reader, Resource& res, const Date& today) {
    // 1) 身份校验
    if (!reader.canBorrowResource(res)) {
        return BorrowResult::NotAllowed;
    }

    // 2) 罚款未缴清，先不给借（教师暂不受限，体现差异化规则）
    if (reader.getFine() > 0.001 && reader.getReaderType() != "教师") {
        return BorrowResult::HasFine;
    }

    // 3) 数量上限
    if (!reader.canBorrowMore()) {
        return BorrowResult::LimitReached;
    }

    // 4) 同一本书没还，不能再借
    if (hasActiveBorrow(reader.getReaderId(), res.getResId())) {
        return BorrowResult::AlreadyBorrowed;
    }

    // 5) 库存校验 + 出库
    if (!res.takeOne()) {
        return BorrowResult::NoStock;
    }

    // 6) 生成借阅记录：借期由读者类型决定（教师翻倍、研究生 +15 天）
    int days = reader.borrowDaysOf(res);
    Date due = today.addDays(days);

    BorrowRecord rec(reader.getReaderId(), res.getResId(), today, due);
    records_.push_back(rec);

    // 7) 更新读者已借数量
    reader.increaseBorrowed();

    return BorrowResult::Ok;
}

// ============================================================
// 核心业务：还书
// 返回是否成功，并通过引用带回罚款金额和逾期天数
// ============================================================
bool Library::returnResource(Reader& reader, Resource& res, const Date& today,
    double& fineOut, int& overdueOut) {
    fineOut = 0.0;
    overdueOut = 0;

    BorrowRecord* rec = findActiveRecord(reader.getReaderId(), res.getResId());
    if (rec == nullptr) return false;

    // 教师有 7 天宽限期，其它读者没有
    int grace = 0;
    if (reader.getReaderType() == "教师") {
        grace = 7;
    }

    int late = rec->overdueDays(today, grace);
    double fine = 0.0;
    if (late > 0) {
        // 罚款 = 逾期天数 × 该资源的日罚金 × 读者的罚款折扣
        fine = late * res.finePerDay() * reader.fineDiscount();
    }

    rec->doReturn(today, fine);
    res.giveBackOne();
    reader.decreaseBorrowed();
    if (fine > 0) {
        reader.addFine(fine);
    }

    fineOut = fine;
    overdueOut = late;
    return true;
}

// ============================================================
// 续借：在到期日基础上延长一个借期
// 实现上不改动原记录（它代表"第一次借阅"这一事实），
// 而是再压入一条新记录，台账因此完整保留每次借还的时间点。
// ============================================================
bool Library::renewResource(Reader& reader, Resource& res, const Date& today) {
    BorrowRecord* rec = findActiveRecord(reader.getReaderId(), res.getResId());
    if (rec == nullptr) return false;

    // 已逾期不允许续借（教师有宽限期，宽限期内仍可续借）
    int grace = (reader.getReaderType() == "教师") ? 7 : 0;
    if (rec->overdueDays(today, grace) > 0) return false;

    // 原记录结清（不产生罚款），再压一条新的借阅记录
    rec->doReturn(today, 0.0);

    int days = reader.borrowDaysOf(res);
    Date newDue = today.addDays(days);
    BorrowRecord next(reader.getReaderId(), res.getResId(), today, newDue);
    records_.push_back(next);

    // 续借时书仍在读者手上，馆藏数量不变（不调用 takeOne / giveBackOne）
    return true;
}

// ============================================================
// 查询
// ============================================================
BorrowRecord* Library::findActiveRecord(const std::string& readerId, const std::string& resId) {
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getReaderId() == readerId &&
            records_[i].getResId() == resId &&
            !records_[i].isReturned()) {
            return &records_[i];
        }
    }
    return nullptr;
}

bool Library::hasActiveBorrow(const std::string& readerId, const std::string& resId) const {
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getReaderId() == readerId &&
            records_[i].getResId() == resId &&
            !records_[i].isReturned()) {
            return true;
        }
    }
    return false;
}

int Library::countActiveBorrows(const std::string& readerId) const {
    int n = 0;
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getReaderId() == readerId && !records_[i].isReturned()) {
            ++n;
        }
    }
    return n;
}

std::vector<BorrowRecord> Library::getReaderRecords(const std::string& readerId) const {
    std::vector<BorrowRecord> out;
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].getReaderId() == readerId) {
            out.push_back(records_[i]);
        }
    }
    return out;
}

// ============================================================
// 统计
// ============================================================
void Library::showStatistics() const {
    int active = 0;
    int overdue = 0;
    double totalFine = 0.0;
    Date today = Date::today();

    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (!records_[i].isReturned()) {
            ++active;
            if (records_[i].overdueDays(today, 0) > 0) ++overdue;
        }
        totalFine += records_[i].getFine();
    }

    std::cout << "  资源总数：" << resources_.size() << " 项" << std::endl;
    std::cout << "  读者总数：" << readers_.size() << " 人" << std::endl;
    std::cout << "  借阅记录：" << records_.size() << " 条（其中在借 " << active
        << " 条，逾期 " << overdue << " 条）" << std::endl;
    std::cout << "  累计罚款：" << std::fixed << std::setprecision(2)
        << totalFine << " 元" << std::endl;
}

// 热门排行：统计每本资源被借次数，排序后取前 n 名
std::vector<std::pair<std::string, int> > Library::topBorrowedResources(int n) const {
    std::vector<std::string> ids;
    std::vector<int> counts;

    for (std::size_t i = 0; i < records_.size(); ++i) {
        const std::string& id = records_[i].getResId();
        bool found = false;
        for (std::size_t k = 0; k < ids.size(); ++k) {
            if (ids[k] == id) {
                ++counts[k];
                found = true;
                break;
            }
        }
        if (!found) {
            ids.push_back(id);
            counts.push_back(1);
        }
    }

    // 冒泡排序（简单直观，数据量很小完全够用）
    for (std::size_t i = 0; i + 1 < counts.size(); ++i) {
        for (std::size_t k = 0; k + 1 < counts.size() - i; ++k) {
            if (counts[k] < counts[k + 1]) {
                std::swap(counts[k], counts[k + 1]);
                std::swap(ids[k], ids[k + 1]);
            }
        }
    }

    std::vector<std::pair<std::string, int> > out;
    for (std::size_t i = 0; i < ids.size() && static_cast<int>(i) < n; ++i) {
        Resource* r = findResource(ids[i]);
        std::string title = (r != nullptr ? r->getTitle() : ids[i]);
        out.push_back(std::make_pair(title, counts[i]));
    }
    return out;
}

// ============================================================
// 持久化
// ============================================================
bool Library::saveAll() const {
    bool a = Storage::saveResources(resources_, Storage::resourceFile());
    bool b = Storage::saveReaders(readers_, Storage::readerFile());
    bool c = Storage::saveRecords(records_, Storage::recordFile());
    return a && b && c;
}

bool Library::loadAll() {
    // 先清空旧数据，避免重复点击"加载"导致数据翻倍、旧指针泄漏
    clearAll();

    std::vector<Resource*> res = Storage::loadResources(Storage::resourceFile());
    for (std::size_t i = 0; i < res.size(); ++i) {
        resources_.push_back(res[i]);
    }

    std::vector<Reader*> rd = Storage::loadReaders(Storage::readerFile());
    for (std::size_t i = 0; i < rd.size(); ++i) {
        readers_.push_back(rd[i]);
    }

    records_ = Storage::loadRecords(Storage::recordFile());
    return true;
}

// ============================================================
// 演示数据：单独放一个函数，不再硬编码在 main 里
// ============================================================
void Library::bootstrapDemoData() {
    addResource(new Book("B001", "C++程序设计", "谭浩强", "清华大学出版社",
        "9787302298229", 450, 5, 30));
    addResource(new Book("B002", "数据结构（C 语言版）", "严蔚敏", "清华大学出版社",
        "9787302147510", 380, 3, 30));
    addResource(new Book("B003", "算法导论", "Cormen", "机械工业出版社",
        "9787111187776", 780, 2, 45));
    addResource(new Magazine("M001", "计算机学报", "中国计算机学会", "计算机学报编辑部",
        "0254-4164", 2026, 6, 2, 14));
    addResource(new EResource("E001", "C++ Primer 第5版", "Lippman", "电子工业出版社",
        "PDF", 28.5, 30));

    addReader(new Student("2024001", "张三", "123456", "计算机学院", "2024级"));
    addReader(new Student("2024002", "李四", "123456", "软件学院", "2024级"));
    addReader(new Postgraduate("2023101", "王五", "123456", "计算机学院",
        "计算机技术", "刘老师"));
    addReader(new Teacher("T001", "刘老师", "123456", "计算机学院", "副教授"));
}
