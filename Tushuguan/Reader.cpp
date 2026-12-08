#include "Reader.h"
#include "Resource.h"

#include <iomanip>
#include <sstream>   // serialize() 里用到 std::ostringstream

// ============================================================
// Reader（抽象基类）
// ============================================================
Reader::Reader()
    : readerId_(""), name_(""), password_(""), department_(""),
    currentBorrowed_(0), fine_(0.0) {
}

Reader::Reader(const std::string& id,
    const std::string& name,
    const std::string& password,
    const std::string& department,
    int currentBorrowed)
    : readerId_(id),
    name_(name),
    password_(password),
    department_(department),
    currentBorrowed_(currentBorrowed),
    fine_(0.0) {
}

Reader::~Reader() {
}

void Reader::display() const {
    std::cout << "  " << getReaderType()
        << " | 编号：" << readerId_
        << " | 姓名：" << name_
        << " | 院系：" << department_
        << " | 已借：" << currentBorrowed_ << "/" << maxBorrowCount() << " 本";
    if (fine_ > 0.001) {
        std::cout << " | 待缴罚款：" << std::fixed << std::setprecision(2) << fine_ << " 元";
    }
    std::cout << std::endl;
    displayExtra();   // 多态：调用派生类自己的输出
}

bool Reader::canBorrowMore() const {
    return currentBorrowed_ < maxBorrowCount();
}

void Reader::increaseBorrowed() {
    ++currentBorrowed_;
}

void Reader::decreaseBorrowed() {
    if (currentBorrowed_ > 0) --currentBorrowed_;
}

void Reader::addFine(double money) {
    if (money > 0) fine_ += money;
}

bool Reader::payFine(double money) {
    // 必须为正数，且不能超过欠款额
    if (money <= 0 || money > fine_ + 1e-6) return false;
    fine_ -= money;
    if (fine_ < 0) fine_ = 0;
    return true;
}

bool Reader::checkPassword(const std::string& pwd) const {
    return password_ == pwd;
}

void Reader::setPassword(const std::string& pwd) {
    password_ = pwd;
}

std::string Reader::serialize() const {
    // 格式：类型|编号|姓名|密码|院系|已借数量|罚款|附加字段
    std::ostringstream os;
    os << getReaderType() << '|'
        << readerId_ << '|'
        << name_ << '|'
        << password_ << '|'
        << department_ << '|'
        << currentBorrowed_ << '|'
        << std::fixed << std::setprecision(2) << fine_ << '|'
        << extraInfo();
    return os.str();
}

// ============================================================
// Student（本科生）
// ============================================================
Student::Student() : Reader(), grade_("2024级") {
}

Student::Student(const std::string& id,
    const std::string& name,
    const std::string& password,
    const std::string& department,
    const std::string& grade,
    int currentBorrowed,
    double fine)
    : Reader(id, name, password, department, currentBorrowed), grade_(grade) {
    fine_ = fine;
}

int Student::borrowDaysOf(const Resource& res) const {
    // 学生：纸质资源按资源本身的借期，电子资源借期固定 7 天（在线阅读不计期）
    if (!res.canBorrow()) return 7;
    return res.getBorrowDays();
}

bool Student::canBorrowResource(const Resource& res) const {
    // 本科生只能借纸质的（图书 / 杂志），电子资源只能馆内阅读
    return res.canBorrow();
}

void Student::displayExtra() const {
    std::cout << "    年级：" << grade_
        << "   罚款折扣：不打折" << std::endl;
}

// ============================================================
// Postgraduate（研究生）
// ============================================================
Postgraduate::Postgraduate()
    : Reader(), major_("计算机技术"), supervisor_("未指定") {
}

Postgraduate::Postgraduate(const std::string& id,
    const std::string& name,
    const std::string& password,
    const std::string& department,
    const std::string& major,
    const std::string& supervisor,
    int currentBorrowed,
    double fine)
    : Reader(id, name, password, department, currentBorrowed),
    major_(major), supervisor_(supervisor) {
    fine_ = fine;
}

int Postgraduate::borrowDaysOf(const Resource& res) const {
    // 研究生在资源原借期上加 15 天，做毕业设计可以借久一点
    return res.getBorrowDays() + 15;
}

bool Postgraduate::canBorrowResource(const Resource&) const {
    // 研究生可以借纸质资源，也可以"借"电子资源（授权下载）
    return true;
}

void Postgraduate::displayExtra() const {
    std::cout << "    专业：" << major_
        << "   导师：" << supervisor_
        << "   罚款折扣：9 折" << std::endl;
}

std::string Postgraduate::extraInfo() const {
    return major_ + "|" + supervisor_;
}

// ============================================================
// Teacher（教师）
// ============================================================
Teacher::Teacher() : Reader(), title_("讲师") {
}

Teacher::Teacher(const std::string& id,
    const std::string& name,
    const std::string& password,
    const std::string& department,
    const std::string& title,
    int currentBorrowed,
    double fine)
    : Reader(id, name, password, department, currentBorrowed), title_(title) {
    fine_ = fine;
}

int Teacher::borrowDaysOf(const Resource& res) const {
    // 教师借期翻倍，用于科研教学
    return res.getBorrowDays() * 2;
}

bool Teacher::canBorrowResource(const Resource&) const {
    // 教师权限最宽，纸质和电子都可以
    return true;
}

void Teacher::displayExtra() const {
    std::cout << "    职称：" << title_
        << "   逾期宽限：" << graceDays() << " 天"
        << "   罚款折扣：5 折" << std::endl;
}
