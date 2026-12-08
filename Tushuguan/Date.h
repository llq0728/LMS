#ifndef DATE_H
#define DATE_H

#include <string>
#include <iostream>

// ============================================================
// 日期类（实验一：类与对象 —— 数据合法性校验）
// 提供：日期合法性判断、字符串互转、加减天数、求相差天数、取今天
// ============================================================
class Date {
public:
    Date();                                  // 默认构造：1900-01-01
    Date(int y, int m, int d);               // 带参构造（会做合法性校验）
    Date(const std::string& text);           // 由 "2026-10-25" 构造

    bool isValid() const;                    // 是否为合法日期
    bool isLeapYear() const;                 // 是否闰年
    int  daysInMonth() const;                // 本月有多少天

    int getYear()  const { return year_; }
    int getMonth() const { return month_; }
    int getDay()   const { return day_; }

    void setDate(int y, int m, int d);       // 修改并校验

    std::string toString() const;            // 转成 "YYYY-MM-DD"
    void display() const;

    // 日期运算：返回新对象，不改变自身
    Date addDays(int n) const;
    int  daysTo(const Date& other) const;    // other - *this，单位：天

    bool operator<(const Date& other) const;
    bool operator==(const Date& other) const;

    static Date today();                     // 取系统当前日期
    static int  toDayNumber(const Date& d);  // 内部用：转成"第几天"

private:
    int year_;
    int month_;
    int day_;

    static bool checkDate(int y, int m, int d);
};

#endif // DATE_H
