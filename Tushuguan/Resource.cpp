#include "Resource.h"

#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace {

    // 把字符串安全转换成 int，非法返回默认值
    int toInt(const std::string& s, int fallback = 0) {
        if (s.empty()) return fallback;
        char* end = nullptr;
        long v = std::strtol(s.c_str(), &end, 10);
        if (end == s.c_str()) return fallback;   // 一个数字都没解析到
        return static_cast<int>(v);
    }

    // 把字符串安全转换成 double
    double toDouble(const std::string& s, double fallback = 0.0) {
        if (s.empty()) return fallback;
        char* end = nullptr;
        double v = std::strtod(s.c_str(), &end);
        if (end == s.c_str()) return fallback;
        return v;
    }

    // 序号字段的起始位置：类型|编号|标题|作者|出版社|借期 => 共 6 个前缀字段
    const int EXTRA_BEGIN = 6;

} // namespace

// ============================================================
// Resource（抽象基类）
// ============================================================
Resource::Resource()
    : resId_(""), title_(""), author_(""), publisher_(""), borrowDays_(30) {
}

Resource::Resource(const std::string& id,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    int borrowDays)
    : resId_(id),
    title_(title),
    author_(author),
    publisher_(publisher),
    borrowDays_(borrowDays > 0 ? borrowDays : 1) {
}

Resource::~Resource() {
    // 没有动态成员，无需特殊处理；声明虚析构是为了多态删除
}

bool Resource::takeOne() { return true; }
bool Resource::giveBackOne() { return true; }

void Resource::displayCommon() const {
    std::cout << "  类型：" << getTypeName()
        << "   编号：" << resId_
        << "   标题：" << title_ << std::endl;
    std::cout << "  作者：" << author_
        << "   出版方：" << publisher_
        << "   借期：" << borrowDays_ << " 天" << std::endl;
}

std::string Resource::serialize() const {
    std::ostringstream os;
    // 字段之间用 '|' 分隔，避免书名里带空格时被截断
    os << getTypeName() << '|'
        << resId_ << '|'
        << title_ << '|'
        << author_ << '|'
        << publisher_ << '|'
        << borrowDays_;
    writeExtra(os);          // 派生类继续追加自己的字段（多态调用）
    return os.str();
}

// ============================================================
// PaperResource
// ============================================================
PaperResource::PaperResource() : Resource(), total_(0), available_(0) {
}

PaperResource::PaperResource(const std::string& id,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    int totalCount,
    int borrowDays)
    : Resource(id, title, author, publisher, borrowDays),
    total_(totalCount > 0 ? totalCount : 0),
    available_(totalCount > 0 ? totalCount : 0) {
}

bool PaperResource::takeOne() {
    if (available_ <= 0) return false;
    --available_;
    return true;
}

bool PaperResource::giveBackOne() {
    if (available_ >= total_) return false;   // 防止归还超过馆藏
    ++available_;
    return true;
}

void PaperResource::setAvailableCount(int n) {
    if (n < 0) n = 0;
    if (n > total_) n = total_;
    available_ = n;
}

void PaperResource::setTotalCount(int n) {
    if (n < 0) n = 0;
    // 修改馆藏总数时，同时调整可借数量，保证 0 <= 可借 <= 总数
    int lent = total_ - available_;
    total_ = n;
    available_ = (n - lent > 0) ? (n - lent) : 0;
    if (available_ > total_) available_ = total_;
}

// ============================================================
// Book
// ============================================================
Book::Book() : PaperResource(), isbn_(""), pages_(0) {
}

Book::Book(const std::string& id,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    const std::string& isbn,
    int pages,
    int totalCount,
    int borrowDays)
    : PaperResource(id, title, author, publisher, totalCount, borrowDays),
    isbn_(isbn),
    pages_(pages > 0 ? pages : 1) {
}

bool Book::isValidIsbn(const std::string& isbn) {
    // 只做最基本的格式校验：10 位或 13 位，且全部是数字
    if (isbn.size() != 10 && isbn.size() != 13) return false;
    for (std::size_t i = 0; i < isbn.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(isbn[i]))) return false;
    }
    return true;
}

void Book::display() const {
    displayCommon();
    std::cout << "  ISBN：" << isbn_
        << "   页数：" << pages_
        << "   馆藏：" << total_ << " 本"
        << "   可借：" << available_ << " 本"
        << "   逾期罚款：" << finePerDay() << " 元/天" << std::endl;
}

void Book::writeExtra(std::ostream& os) const {
    os << '|' << isbn_ << '|' << pages_ << '|' << total_ << '|' << available_;
}

bool Book::readExtra(const std::string* fields, int count) {
    // 图书派生字段：ISBN、页数、馆藏总数、可借数量（共 4 个）
    if (count < EXTRA_BEGIN + 4) return false;
    isbn_ = fields[EXTRA_BEGIN + 0];
    pages_ = toInt(fields[EXTRA_BEGIN + 1], 1);
    total_ = toInt(fields[EXTRA_BEGIN + 2], 0);
    available_ = toInt(fields[EXTRA_BEGIN + 3], total_);
    setAvailableCount(available_);
    return true;
}

// ============================================================
// Magazine
// ============================================================
Magazine::Magazine() : PaperResource(), issn_(""), year_(2000), issue_(1) {
}

Magazine::Magazine(const std::string& id,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    const std::string& issn,
    int year,
    int issue,
    int totalCount,
    int borrowDays)
    : PaperResource(id, title, author, publisher, totalCount, borrowDays),
    issn_(issn),
    year_(year),
    issue_(issue) {
}

bool Magazine::isValidIssn(const std::string& issn) {
    // ISSN 形如 0254-4164：8 位数字，中间一个 '-'
    if (issn.size() != 9) return false;
    if (issn[4] != '-')   return false;
    for (std::size_t i = 0; i < issn.size(); ++i) {
        if (i == 4) continue;
        if (!std::isdigit(static_cast<unsigned char>(issn[i]))) return false;
    }
    return true;
}

void Magazine::display() const {
    displayCommon();
    std::cout << "  ISSN：" << issn_
        << "   " << year_ << " 年第 " << issue_ << " 期"
        << "   馆藏：" << total_ << " 本"
        << "   可借：" << available_ << " 本"
        << "   逾期罚款：" << finePerDay() << " 元/天" << std::endl;
}

void Magazine::writeExtra(std::ostream& os) const {
    os << '|' << issn_ << '|' << year_ << '|' << issue_
        << '|' << total_ << '|' << available_;
}

bool Magazine::readExtra(const std::string* fields, int count) {
    if (count < EXTRA_BEGIN + 5) return false;
    issn_ = fields[EXTRA_BEGIN + 0];
    year_ = toInt(fields[EXTRA_BEGIN + 1], 2000);
    issue_ = toInt(fields[EXTRA_BEGIN + 2], 1);
    total_ = toInt(fields[EXTRA_BEGIN + 3], 0);
    available_ = toInt(fields[EXTRA_BEGIN + 4], total_);
    setAvailableCount(available_);
    return true;
}

// ============================================================
// EResource
// ============================================================
EResource::EResource() : Resource(), format_("PDF"), sizeMb_(0.0) {
}

EResource::EResource(const std::string& id,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    const std::string& format,
    double sizeMb,
    int borrowDays)
    : Resource(id, title, author, publisher, borrowDays),
    format_(format),
    sizeMb_(sizeMb > 0 ? sizeMb : 0.0) {
}

void EResource::display() const {
    displayCommon();
    std::cout << "  格式：" << format_
        << "   大小：" << std::fixed << std::setprecision(1) << sizeMb_ << " MB"
        << "   说明：电子资源仅支持在线阅读，不可外借" << std::endl;
}

void EResource::writeExtra(std::ostream& os) const {
    os << '|' << format_ << '|' << sizeMb_;
}

bool EResource::readExtra(const std::string* fields, int count) {
    if (count < EXTRA_BEGIN + 2) return false;
    format_ = fields[EXTRA_BEGIN + 0];
    sizeMb_ = toDouble(fields[EXTRA_BEGIN + 1], 0.0);
    return true;
}
