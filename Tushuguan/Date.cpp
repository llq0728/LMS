#include "Date.h"

#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>

// ============================================================
// 构造与校验
// ============================================================
Date::Date() : year_(1900), month_(1), day_(1) {}

Date::Date(int y, int m, int d) {
    setDate(y, m, d);
}

Date::Date(const std::string& text) : year_(1900), month_(1), day_(1) {
    // 期望格式 "YYYY-MM-DD"，长度不合法则保持默认值
    if (text.size() < 10) {
        return;
    }
    int y = std::atoi(text.substr(0, 4).c_str());
    int m = std::atoi(text.substr(5, 2).c_str());
    int d = std::atoi(text.substr(8, 2).c_str());
    setDate(y, m, d);
}

void Date::setDate(int y, int m, int d) {
    // 非法日期统一回退为 1900-01-01，保证对象始终处于有效状态
    if (!checkDate(y, m, d)) {
        year_ = 1900;
        month_ = 1;
        day_ = 1;
        return;
    }
    year_ = y;
    month_ = m;
    day_ = d;
}

bool Date::checkDate(int y, int m, int d) {
    if (y < 1900 || y > 2999) return false;
    if (m < 1 || m > 12)      return false;
    if (d < 1)                return false;

    static const int DAYS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int limit = DAYS[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) limit = 29;

    return d <= limit;
}

bool Date::isValid() const {
    return checkDate(year_, month_, day_);
}

bool Date::isLeapYear() const {
    return (year_ % 4 == 0 && year_ % 100 != 0) || (year_ % 400 == 0);
}

int Date::daysInMonth() const {
    static const int DAYS[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int limit = DAYS[month_ - 1];
    if (month_ == 2 && isLeapYear()) limit = 29;
    return limit;
}

// ============================================================
// 输出
// ============================================================
std::string Date::toString() const {
    std::ostringstream os;
    os << std::setfill('0')
        << std::setw(4) << year_ << "-"
        << std::setw(2) << month_ << "-"
        << std::setw(2) << day_;
    return os.str();
}

void Date::display() const {
    std::cout << toString();
}

// ============================================================
// 日期运算
// ============================================================

// 把日期换算成"距离 1900-01-01 的天数"，这样加减和求差都变成整数运算
int Date::toDayNumber(const Date& d) {
    int total = 0;
    // 整年部分
    for (int y = 1900; y < d.year_; ++y) {
        total += ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 366 : 365;
    }
    // 本年已过整月部分
    for (int m = 1; m < d.month_; ++m) {
        Date tmp(d.year_, m, 1);
        total += tmp.daysInMonth();
    }
    // 本月已过天数
    total += d.day_ - 1;
    return total;
}

Date Date::addDays(int n) const {
    int total = toDayNumber(*this) + n;
    if (total < 0) total = 0;

    int y = 1900;
    while (true) {
        bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        int yearDays = leap ? 366 : 365;
        if (total < yearDays) break;
        total -= yearDays;
        ++y;
    }

    int m = 1;
    while (true) {
        Date tmp(y, m, 1);
        int monthDays = tmp.daysInMonth();
        if (total < monthDays) break;
        total -= monthDays;
        ++m;
    }

    return Date(y, m, total + 1);
}

int Date::daysTo(const Date& other) const {
    return toDayNumber(other) - toDayNumber(*this);
}

bool Date::operator<(const Date& other) const {
    return toDayNumber(*this) < toDayNumber(other);
}

bool Date::operator==(const Date& other) const {
    return toDayNumber(*this) == toDayNumber(other);
}

Date Date::today() {
    std::time_t t = std::time(nullptr);
#ifdef _WIN32
    std::tm localBuf;                     // MSVC 要求使用安全版本 localtime_s
    if (localtime_s(&localBuf, &t) != 0) return Date(2026, 1, 1);
    std::tm* local = &localBuf;
#else
    std::tm* local = std::localtime(&t);
#endif
    if (local == nullptr) return Date(2026, 1, 1);
    return Date(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
}
