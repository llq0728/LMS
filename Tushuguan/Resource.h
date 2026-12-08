#ifndef RESOURCE_H
#define RESOURCE_H

#include <string>
#include <iostream>

// ============================================================
// 资源基类（抽象类）
//
// 实验三 继承与派生 / 实验四 多态性与虚函数：
//   * Resource 拥有纯虚函数，所以是抽象类，统一接口，不能直接实例化；
//   * 派生链：Resource
//               +-- PaperResource（纸质，有馆藏，可借）
//               |      +-- Book
//               |      +-- Magazine
//               +-- EResource（电子，不可外借）
//   * 虚析构函数：保证 delete 基类指针时能正确释放派生类部分的内存。
// ============================================================
class Resource {
public:
    Resource();
    Resource(const std::string& id,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        int borrowDays);
    virtual ~Resource();                 // 虚析构函数，多态删除的必要条件

    // ---------- 纯虚函数：由各派生类给出自己的实现 ----------
    virtual std::string getTypeName() const = 0;   // 类型名，用于显示与存储
    virtual void        display()     const = 0;   // 按类型输出完整信息
    virtual bool        canBorrow()   const = 0;   // 这种资源能不能外借
    virtual double      finePerDay()  const = 0;   // 每天逾期罚款（元）
    virtual int         totalCount()  const = 0;   // 馆藏总数（电子资源返回 0）
    virtual int         lentCount()   const = 0;   // 已借出数量

    // 序列化：派生类往 ostr 里追加自己的私有字段
    virtual void writeExtra(std::ostream& os) const = 0;

    // 序列化：派生类从字段串里还原自己的私有字段
    // fields 是本条记录按 '|' 切开后的字段数组
    virtual bool readExtra(const std::string* fields, int count) = 0;

    // ---------- 公有接口：基类字段 ----------
    virtual bool takeOne();              // 借出一本（默认成功，纸质类会覆写）
    virtual bool giveBackOne();          // 归还一本（默认成功）

    std::string getResId()     const { return resId_; }
    std::string getTitle()     const { return title_; }
    std::string getAuthor()    const { return author_; }
    std::string getPublisher() const { return publisher_; }
    int         getBorrowDays()const { return borrowDays_; }

    void setTitle(const std::string& t) { title_ = t; }
    void setAuthor(const std::string& a) { author_ = a; }
    void setPublisher(const std::string& p) { publisher_ = p; }
    void setBorrowDays(int d) { borrowDays_ = (d > 0 ? d : 1); }

    // 仅供文件读取时还原编号使用：编号一旦确定就不允许在业务层修改，
    // 所以不放进 public，改成由基类提供、Storage 通过友元访问
    friend class Storage;

    // 输出基类公共字段（派生类 display 里复用，避免重复代码）
    void displayCommon() const;

    // 整个对象序列化为一行文本："类型|编号|标题|作者|出版社|借期|...派生字段"
    std::string serialize() const;

protected:
    std::string resId_;      // 资源编号
    std::string title_;      // 标题 / 书名 / 刊名
    std::string author_;     // 作者 / 主办单位
    std::string publisher_;  // 出版社 / 发布方
    int         borrowDays_; // 借阅期限（天）
};

// ------------------------------------------------------------
// 纸质资源（中间类）：图书和杂志的公共部分 —— 馆藏数量
// 本类不实现全部纯虚函数，因此仍是抽象类
// ------------------------------------------------------------
class PaperResource : public Resource {
public:
    PaperResource();
    PaperResource(const std::string& id,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        int totalCount,
        int borrowDays);

    bool canBorrow()  const override { return available_ > 0; }
    int  totalCount() const override { return total_; }
    int  lentCount()  const override { return total_ - available_; }

    bool takeOne()     override;                 // 可借数 -1
    bool giveBackOne() override;                 // 可借数 +1

    int getAvailableCount() const { return available_; }
    void setAvailableCount(int n);
    void setTotalCount(int n);

protected:
    int total_;      // 馆藏总数
    int available_;  // 当前可借数量
};

// ------------------------------------------------------------
// 图书
// ------------------------------------------------------------
class Book : public PaperResource {
public:
    Book();
    Book(const std::string& id,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        const std::string& isbn,
        int pages,
        int totalCount,
        int borrowDays);

    std::string getTypeName() const override { return "图书"; }
    void   display()      const override;
    double finePerDay()   const override { return 0.10; }   // 每天 0.1 元

    void writeExtra(std::ostream& os) const override;
    bool readExtra(const std::string* fields, int count) override;

    static bool isValidIsbn(const std::string& isbn);       // ISBN 合法性验证
    std::string getIsbn() const { return isbn_; }
    int         getPages() const { return pages_; }
    void setIsbn(const std::string& v) { if (isValidIsbn(v)) isbn_ = v; }
    void setPages(int p) { pages_ = (p > 0 ? p : 1); }

private:
    std::string isbn_;   // ISBN 号
    int         pages_;  // 页数
};

// ------------------------------------------------------------
// 杂志
// ------------------------------------------------------------
class Magazine : public PaperResource {
public:
    Magazine();
    Magazine(const std::string& id,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        const std::string& issn,
        int year,
        int issue,
        int totalCount,
        int borrowDays);

    std::string getTypeName() const override { return "杂志"; }
    void   display()      const override;
    double finePerDay()   const override { return 0.20; }   // 期刊更贵，每天 0.2 元

    void writeExtra(std::ostream& os) const override;
    bool readExtra(const std::string* fields, int count) override;

    static bool isValidIssn(const std::string& issn);
    std::string getIssn()  const { return issn_; }
    int         getYear()  const { return year_; }
    int         getIssue() const { return issue_; }

private:
    std::string issn_;
    int         year_;
    int         issue_;
};

// ------------------------------------------------------------
// 电子资源：没有馆藏概念，不能外借，只能在线阅读
// ------------------------------------------------------------
class EResource : public Resource {
public:
    EResource();
    EResource(const std::string& id,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        const std::string& format,
        double sizeMb,
        int borrowDays);

    std::string getTypeName() const override { return "电子资源"; }
    void   display()      const override;
    // 电子资源不可外借：canBorrow 返回 false，takeOne 永远失败
    bool   canBorrow()    const override { return false; }
    double finePerDay()   const override { return 0.0; }
    int    totalCount()   const override { return 0; }
    int    lentCount()    const override { return 0; }

    bool takeOne()     override { return false; }
    bool giveBackOne() override { return false; }

    void writeExtra(std::ostream& os) const override;
    bool readExtra(const std::string* fields, int count) override;

    std::string getFormat() const { return format_; }
    double      getSizeMb() const { return sizeMb_; }

private:
    std::string format_;  // PDF / EPUB
    double      sizeMb_;
};

#endif // RESOURCE_H
