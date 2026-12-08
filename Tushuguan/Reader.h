#ifndef READER_H
#define READER_H

#include <string>
#include <iostream>

class Resource;   // 前置声明：Reader 只用到指针/引用，不需要完整定义

// ============================================================
// 读者基类（抽象类）
//
// 实验三 继承与派生 / 实验四 多态性与虚函数：
//   Reader
//     +-- Student      （本科生）
//     +-- Postgraduate （研究生）
//     +-- Teacher      （教师）
//
// 【重点】借阅规则通过纯虚函数交给每个子类自己决定：
//     maxBorrowCount()  —— 最多能借几本
//     borrowDaysOf()    —— 某种资源的实际借期
//     fineDiscount()    —— 罚款折扣
//     canBorrowResource()—— 能不能借这一类资源
// 这样 Library::borrowResource 里写同一段代码，
// 学生和教师走的是两套规则，就是所谓"同一消息、不同响应"。
// ============================================================
class Reader {
public:
    Reader();
    Reader(const std::string& id,
        const std::string& name,
        const std::string& password,
        const std::string& department,
        int currentBorrowed);
    virtual ~Reader();                     // 虚析构，多态删除

    // ---------- 纯虚函数：由派生类实现 ----------
    virtual std::string getReaderType() const = 0;
    virtual int  maxBorrowCount()     const = 0;   // 最大可借数量
    virtual int  borrowDaysOf(const Resource& res) const = 0;  // 实际借期
    virtual double fineDiscount()     const = 0;   // 罚款折扣（1.0 = 不打折）
    virtual bool canBorrowResource(const Resource& res) const = 0; // 能否借该类资源

    // 输出派生类特有信息（display 里被基类回调，体现多态）
    virtual void displayExtra() const = 0;
    virtual std::string extraInfo() const = 0;     // 存盘用的附加字段

    // ---------- 公共虚函数 ----------
    virtual void display() const;          // 打印基本信息 + 派生信息

    // ---------- 借还状态维护 ----------
    bool canBorrowMore() const;
    void increaseBorrowed();
    void decreaseBorrowed();

    // ---------- 罚款 ----------
    void   addFine(double money);
    bool   payFine(double money);          // 缴费，超额或非正数返回 false

    // ---------- 密码 ----------
    bool checkPassword(const std::string& pwd) const;
    void setPassword(const std::string& pwd);

    // ---------- 存取 ----------
    std::string serialize() const;         // 一行的文本表示

    std::string getReaderId()    const { return readerId_; }
    std::string getName()        const { return name_; }
    std::string getDepartment()  const { return department_; }
    int         getCurrentBorrowed() const { return currentBorrowed_; }
    double      getFine()        const { return fine_; }
    std::string getPassword()    const { return password_; }

    void setName(const std::string& n) { name_ = n; }
    void setDepartment(const std::string& d) { department_ = d; }

protected:
    std::string readerId_;        // 学号 / 工号
    std::string name_;            // 姓名
    std::string password_;        // 登录密码
    std::string department_;      // 院系
    int         currentBorrowed_; // 当前已借数量
    double      fine_;            // 待缴罚款
};

// ------------------------------------------------------------
// 本科生：可借 5 本，最长 30 天，不可借电子资源，罚款不打折
// ------------------------------------------------------------
class Student : public Reader {
public:
    Student();
    Student(const std::string& id,
        const std::string& name,
        const std::string& password,
        const std::string& department,
        const std::string& grade,
        int currentBorrowed = 0,
        double fine = 0.0);

    std::string getReaderType() const override { return "本科生"; }
    int    maxBorrowCount() const override { return 5; }
    int    borrowDaysOf(const Resource& res) const override;
    double fineDiscount() const override { return 1.0; }
    bool   canBorrowResource(const Resource& res) const override;
    void   displayExtra() const override;
    std::string extraInfo() const override { return grade_; }

    std::string getGrade() const { return grade_; }

private:
    std::string grade_;   // 年级，例如"2024级"
};

// ------------------------------------------------------------
// 研究生：可借 8 本，最长 45 天，可借电子资源，罚款 9 折
// ------------------------------------------------------------
class Postgraduate : public Reader {
public:
    Postgraduate();
    Postgraduate(const std::string& id,
        const std::string& name,
        const std::string& password,
        const std::string& department,
        const std::string& major,
        const std::string& supervisor,
        int currentBorrowed = 0,
        double fine = 0.0);

    std::string getReaderType() const override { return "研究生"; }
    int    maxBorrowCount() const override { return 8; }
    int    borrowDaysOf(const Resource& res) const override;
    double fineDiscount() const override { return 0.9; }
    bool   canBorrowResource(const Resource& res) const override;
    void   displayExtra() const override;
    std::string extraInfo() const override;

    std::string getMajor()      const { return major_; }
    std::string getSupervisor() const { return supervisor_; }

private:
    std::string major_;       // 专业
    std::string supervisor_;  // 导师
};

// ------------------------------------------------------------
// 教师：可借 15 本，最长 90 天，可借电子资源，逾期宽限 7 天，罚款 5 折
// ------------------------------------------------------------
class Teacher : public Reader {
public:
    Teacher();
    Teacher(const std::string& id,
        const std::string& name,
        const std::string& password,
        const std::string& department,
        const std::string& title,
        int currentBorrowed = 0,
        double fine = 0.0);

    std::string getReaderType() const override { return "教师"; }
    int    maxBorrowCount() const override { return 15; }
    int    borrowDaysOf(const Resource& res) const override;
    double fineDiscount() const override { return 0.5; }
    bool   canBorrowResource(const Resource& res) const override;
    void   displayExtra() const override;
    std::string extraInfo() const override { return title_; }

    int  graceDays() const { return 7; }   // 逾期宽限天数（额外需求）
    std::string getTitle() const { return title_; }

private:
    std::string title_;   // 职称，例如"副教授"
};

#endif // READER_H
