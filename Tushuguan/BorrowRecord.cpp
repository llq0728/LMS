#include "BorrowRecord.h"
#include "Date.h"

#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <vector>

namespace {

    // 按分隔符切分字符串
    std::vector<std::string> split(const std::string& line, char sep) {
        std::vector<std::string> parts;
        std::string item;
        std::istringstream is(line);
        while (std::getline(is, item, sep)) {
            parts.push_back(item);
        }
        return parts;
    }

} // namespace

// ============================================================
// 构造 / 析构
// 这里用动态分配的 Date 对象，是为了完整演示
// 实验一要求掌握的"构造函数 new + 析构函数 delete + 三法则"
// ============================================================
BorrowRecord::BorrowRecord()
    : readerId_(""), resId_(""),
    borrowDate_(new Date()), dueDate_(new Date()), returnDate_(new Date()),
    isReturned_(false), fine_(0.0) {
}

BorrowRecord::BorrowRecord(const std::string& readerId,
    const std::string& resId,
    const Date& borrowDate,
    const Date& dueDate)
    : readerId_(readerId), resId_(resId),
    borrowDate_(new Date(borrowDate)), dueDate_(new Date(dueDate)),
    returnDate_(new Date()),
    isReturned_(false), fine_(0.0) {
}

BorrowRecord::BorrowRecord(const BorrowRecord& other)
    : readerId_(other.readerId_), resId_(other.resId_),
    borrowDate_(new Date(*other.borrowDate_)),
    dueDate_(new Date(*other.dueDate_)),
    returnDate_(new Date(*other.returnDate_)),
    isReturned_(other.isReturned_), fine_(other.fine_) {
}

BorrowRecord& BorrowRecord::operator=(const BorrowRecord& other) {
    if (this == &other) return *this;        // 自赋值保护

    // 深拷贝：先复制内容，再释放旧指针，最后接管新指针
    std::string rid = other.readerId_;
    std::string sid = other.resId_;
    Date borrowCopy = *other.borrowDate_;
    Date dueCopy = *other.dueDate_;
    Date returnCopy = *other.returnDate_;
    bool ret = other.isReturned_;
    double f = other.fine_;

    delete borrowDate_;
    delete dueDate_;
    delete returnDate_;

    readerId_ = rid;
    resId_ = sid;
    borrowDate_ = new Date(borrowCopy);
    dueDate_ = new Date(dueCopy);
    returnDate_ = new Date(returnCopy);
    isReturned_ = ret;
    fine_ = f;
    return *this;
}

BorrowRecord::~BorrowRecord() {
    delete borrowDate_;
    delete dueDate_;
    delete returnDate_;
    borrowDate_ = nullptr;
    dueDate_ = nullptr;
    returnDate_ = nullptr;
}

void BorrowRecord::doReturn(const Date& returnDate, double fine) {
    *returnDate_ = returnDate;
    isReturned_ = true;
    fine_ = (fine > 0 ? fine : 0);
}

int BorrowRecord::overdueDays(const Date& checkDate, int graceDays) const {
    // dueDate 之后每过一天算一天逾期；教师等身份可以有宽限期
    int late = dueDate_->daysTo(checkDate);
    if (late <= graceDays) return 0;
    return late - graceDays;
}

std::string BorrowRecord::serialize() const {
    std::ostringstream os;
    os << readerId_ << '|'
        << resId_ << '|'
        << borrowDate_->toString() << '|'
        << dueDate_->toString() << '|'
        << returnDate_->toString() << '|'
        << (isReturned_ ? 1 : 0) << '|'
        << std::fixed << std::setprecision(2) << fine_;
    return os.str();
}

// ============================================================
// 从一行文本还原记录（静态工厂函数）
// ============================================================
BorrowRecord BorrowRecord::fromLine(const std::string& line) {
    BorrowRecord rec;
    std::vector<std::string> f = split(line, '|');
    if (f.size() < 7) return rec;    // 字段不足，返回空记录

    rec.readerId_ = f[0];
    rec.resId_ = f[1];
    *rec.borrowDate_ = Date(f[2]);
    *rec.dueDate_ = Date(f[3]);
    *rec.returnDate_ = Date(f[4]);
    rec.isReturned_ = (std::atoi(f[5].c_str()) != 0);
    rec.fine_ = std::atof(f[6].c_str());
    return rec;
}
