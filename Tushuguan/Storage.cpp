#include "Storage.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

    // 按分隔符切分一行文本
    std::vector<std::string> split(const std::string& line, char sep) {
        std::vector<std::string> parts;
        std::string item;
        std::istringstream is(line);
        while (std::getline(is, item, sep)) {
            parts.push_back(item);
        }
        return parts;
    }

    double toDouble(const std::string& s) {
        if (s.empty()) return 0.0;
        return std::atof(s.c_str());
    }

    int toInt(const std::string& s, int fallback = 0) {
        if (s.empty()) return fallback;
        return std::atoi(s.c_str());
    }

} // namespace

// ============================================================
// 保存
// ============================================================
bool Storage::saveResources(const std::vector<Resource*>& list, const std::string& filename) {
    std::ofstream fout(filename.c_str());
    if (!fout.is_open()) return false;

    for (std::size_t i = 0; i < list.size(); ++i) {
        // 一行 = serialize() 的结果，内部已含全部字段（含 ISBN、出版社、馆藏等）
        fout << list[i]->serialize() << std::endl;
    }
    fout.close();
    return true;
}

bool Storage::saveReaders(const std::vector<Reader*>& list, const std::string& filename) {
    std::ofstream fout(filename.c_str());
    if (!fout.is_open()) return false;

    for (std::size_t i = 0; i < list.size(); ++i) {
        fout << list[i]->serialize() << std::endl;
    }
    fout.close();
    return true;
}

bool Storage::saveRecords(const std::vector<BorrowRecord>& list, const std::string& filename) {
    std::ofstream fout(filename.c_str());
    if (!fout.is_open()) return false;

    for (std::size_t i = 0; i < list.size(); ++i) {
        fout << list[i].serialize() << std::endl;
    }
    fout.close();
    return true;
}

// ============================================================
// 读取
// ============================================================
std::vector<Resource*> Storage::loadResources(const std::string& filename) {
    std::vector<Resource*> result;

    std::ifstream fin(filename.c_str());
    if (!fin.is_open()) return result;      // 首次运行没有文件，正常

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;

        std::vector<std::string> f = split(line, '|');
        // 公共字段：类型|编号|标题|作者|出版社|借期 => 至少 6 个
        if (f.size() < 6) continue;

        // 根据类型字段创建对应的派生类对象（多态的起点）
        Resource* res = nullptr;
        if (f[0] == "图书") {
            res = new Book();
        }
        else if (f[0] == "杂志") {
            res = new Magazine();
        }
        else if (f[0] == "电子资源") {
            res = new EResource();
        }
        else {
            continue;                        // 未知类型，跳过
        }

        // 还原公共字段
        res->resId_ = f[1];          // Storage 是 Resource 的友元，可直接访问受保护成员
        res->setTitle(f[2]);
        res->setAuthor(f[3]);
        res->setPublisher(f[4]);
        res->setBorrowDays(toInt(f[5], 30));

        // 还原派生字段：由子类自己解析（虚函数）
        if (!res->readExtra(&f[0], static_cast<int>(f.size()))) {
            delete res;
            continue;
        }

        result.push_back(res);
    }
    fin.close();
    return result;
}

std::vector<Reader*> Storage::loadReaders(const std::string& filename) {
    std::vector<Reader*> result;

    std::ifstream fin(filename.c_str());
    if (!fin.is_open()) return result;

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;

        // 类型|编号|姓名|密码|院系|已借|罚款|附加字段
        std::vector<std::string> f = split(line, '|');
        if (f.size() < 7) continue;

        std::string type = f[0];
        std::string id = f[1];
        std::string name = f[2];
        std::string pwd = f[3];
        std::string dept = f[4];
        int borrowed = toInt(f[5], 0);
        double fine = toDouble(f[6]);
        std::string extra = (f.size() > 7 ? f[7] : std::string());

        Reader* rd = nullptr;
        if (type == "本科生") {
            rd = new Student(id, name, pwd, dept, extra, borrowed, fine);
        }
        else if (type == "研究生") {
            // 研究生附加字段是 "专业|导师"，需要再切一次
            std::vector<std::string> ex = split(extra, '|');
            std::string major = (ex.size() > 0 ? ex[0] : std::string("未填写"));
            std::string tutor = (ex.size() > 1 ? ex[1] : std::string("未填写"));
            rd = new Postgraduate(id, name, pwd, dept, major, tutor, borrowed, fine);
        }
        else if (type == "教师") {
            rd = new Teacher(id, name, pwd, dept, extra, borrowed, fine);
        }
        else {
            continue;
        }

        result.push_back(rd);
    }
    fin.close();
    return result;
}

std::vector<BorrowRecord> Storage::loadRecords(const std::string& filename) {
    std::vector<BorrowRecord> result;

    std::ifstream fin(filename.c_str());
    if (!fin.is_open()) return result;

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        BorrowRecord rec = BorrowRecord::fromLine(line);
        if (!rec.getReaderId().empty()) {
            result.push_back(rec);
        }
    }
    fin.close();
    return result;
}
