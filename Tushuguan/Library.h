#ifndef LIBRARY_H
#define LIBRARY_H

#include <string>
#include <vector>

#include "BorrowRecord.h"
#include "Date.h"
#include "Reader.h"
#include "Resource.h"

// ============================================================
// 借阅结果：把原来只能返回 bool 的接口细化成具体原因
// 这样界面才能提示"没这本书"还是"没库存"还是"余额上限"
// ============================================================
enum class BorrowResult {
    Ok,                 // 借阅成功
    ReaderNotFound,     // 读者不存在
    ResourceNotFound,   // 资源不存在
    NotAllowed,         // 该读者身份不允许借这类资源
    NoStock,            // 馆藏已全部借出 / 电子资源不可外借
    LimitReached,       // 已达最大借阅数量
    HasFine,            // 有未缴罚款，必须先缴清
    AlreadyBorrowed     // 同一本书还没还又想借
};

// 用于把枚举转成中文提示
std::string borrowResultText(BorrowResult r);

// ============================================================
// 图书馆类（组合类）
//
// 实验二 组合关系：Library 由多个 Resource / Reader 对象组成（has-a）。
// 实验五 vector：用 vector 统一管理不同子类对象（基类指针），
//                 这正是"父类指针容器 + 虚函数"的经典组合。
// 因此 Library 是整个系统的核心，也是唯一持有数据的地方。
// ============================================================
class Library {
public:
    explicit Library(const std::string& name);
    ~Library();                                  // 负责 delete 所有指针

    // ---------- 资源管理 ----------
    bool      addResource(Resource* res);        // 添加（检查编号重复）
    bool      removeResource(const std::string& id);   // 删除（有在借则拒绝）
    Resource* findResource(const std::string& id) const;
    std::vector<Resource*> searchResources(const std::string& keyword) const;
    void      displayAllResources() const;
    bool      changeResourceCount(const std::string& id, int delta); // 增减馆藏

    // ---------- 读者管理 ----------
    bool    addReader(Reader* rd);
    bool    removeReader(const std::string& id);       // 有未还记录则拒绝
    Reader* findReader(const std::string& id) const;
    void    displayAllReaders() const;

    // ---------- 核心业务：借书 / 还书 / 续借 ----------
    // 注意参数用引用：体现"依赖关系"（Library 依赖 Reader 和 Resource）
    BorrowResult borrowResource(Reader& reader, Resource& res, const Date& today);
    bool         returnResource(Reader& reader, Resource& res, const Date& today,
        double& fineOut, int& overdueOut);
    bool         renewResource(Reader& reader, Resource& res, const Date& today);

    // ---------- 查询与统计 ----------
    std::vector<BorrowRecord> getReaderRecords(const std::string& readerId) const;
    std::vector<BorrowRecord> getAllRecords() const { return records_; }
    int  countActiveBorrows(const std::string& readerId) const;
    bool hasActiveBorrow(const std::string& readerId, const std::string& resId) const;

    void showStatistics() const;
    std::vector<std::pair<std::string, int> > topBorrowedResources(int n) const;  // 热门排行

    // ---------- 管理员 ----------
    bool verifyAdmin(const std::string& pwd) const { return pwd == adminPassword_; }
    void setAdminPassword(const std::string& pwd) { adminPassword_ = pwd; }

    // ---------- 持久化 ----------
    bool saveAll() const;
    bool loadAll();
    void clearAll();                             // 清空数据（loadAll 前先调用）

    // ---------- 演示数据 ----------
    void bootstrapDemoData();                    // 没有数据文件时预置示例数据

    std::string getLibraryName() const { return libraryName_; }
    int getResourceCount() const { return static_cast<int>(resources_.size()); }
    int getReaderCount()   const { return static_cast<int>(readers_.size()); }

private:
    std::string libraryName_;
    std::string adminPassword_;                  // 管理员密码，不再写死在函数里

    std::vector<Resource*>    resources_;        // 基类指针容器（多态）
    std::vector<Reader*>      readers_;          // 基类指针容器（多态）
    std::vector<BorrowRecord> records_;          // 借阅台账

    // 内部工具
    BorrowRecord* findActiveRecord(const std::string& readerId, const std::string& resId);
    Library(const Library&);                     // 禁止拷贝：内部管理裸指针
    Library& operator=(const Library&);
};

#endif // LIBRARY_H
