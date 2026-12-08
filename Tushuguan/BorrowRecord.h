#ifndef BORROWRECORD_H
#define BORROWRECORD_H

#include <string>

class Date;

// ============================================================
// 借阅记录类：保存一次借书从"借出"到"归还"的全部信息
// 一个记录对象对应图书馆台账里的一行
// ============================================================
class BorrowRecord {
public:
    BorrowRecord();
    BorrowRecord(const std::string& readerId,
        const std::string& resId,
        const Date& borrowDate,
        const Date& dueDate);

    // 三法则：析构函数自己管理 Date 指针，因此必须同时提供
    // 拷贝构造函数和赋值运算符，否则默认的浅拷贝会导致 double delete
    BorrowRecord(const BorrowRecord& other);
    BorrowRecord& operator=(const BorrowRecord& other);
    ~BorrowRecord();

    // 办理归还：写入归还日期与产生的罚款
    void doReturn(const Date& returnDate, double fine);

    // 逾期天数（未逾期返回 0，会扣掉该读者类型给的宽限天数）
    int overdueDays(const Date& checkDate, int graceDays = 0) const;

    // 序列化，字段用 '|' 分隔
    std::string serialize() const;

    // 从一行文本还原记录
    static BorrowRecord fromLine(const std::string& line);

    std::string getReaderId()  const { return readerId_; }
    std::string getResId()     const { return resId_; }
    const Date& getBorrowDate()const { return *borrowDate_; }
    const Date& getDueDate()   const { return *dueDate_; }
    const Date& getReturnDate()const { return *returnDate_; }
    bool        isReturned()   const { return isReturned_; }
    double      getFine()      const { return fine_; }

    void setReturned(bool v) { isReturned_ = v; }
    void setFine(double f) { fine_ = (f > 0 ? f : 0); }

private:
    std::string readerId_;   // 借阅人编号
    std::string resId_;      // 资源编号
    Date* borrowDate_;       // 借出日期（用指针，体现构造函数里 new / 析构里 delete）
    Date* dueDate_;          // 应还日期
    Date* returnDate_;       // 实际归还日期（未还时为默认值）
    bool   isReturned_;      // 是否已归还
    double fine_;            // 该次借阅产生的罚款
};

#endif // BORROWRECORD_H
