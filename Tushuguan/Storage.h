#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>

#include "BorrowRecord.h"
#include "Reader.h"
#include "Resource.h"

// ============================================================
// 文件存取类
//
// 【针对老师提的"FileManager 太多 get、ISBN 出版社怎么保存"】
// 原程序的问题：只能存 3 个字段，靠 getXxx() 一个个拼，加载时
//               new Book(id, title, "未知", "未知", "000", ...) 全部丢失。
// 现在的做法：
//   * 保存：每个对象自己把整行文本拼好（Resource::serialize /
//           Reader::serialize），Storage 只负责写文件，不碰任何 getter；
//   * 读取：按 '|' 切开字段，交给对应的派生类用 readExtra() 自己还原，
//           多态完成，以后新增资源类型不用改动 Storage。
// ============================================================
class Storage {
public:
    // 保存到文件，成功返回 true
    static bool saveResources(const std::vector<Resource*>& list, const std::string& filename);
    static bool saveReaders(const std::vector<Reader*>& list, const std::string& filename);
    static bool saveRecords(const std::vector<BorrowRecord>& list, const std::string& filename);

    // 从文件读取；文件不存在时返回空 vector
    static std::vector<Resource*>     loadResources(const std::string& filename);
    static std::vector<Reader*>       loadReaders(const std::string& filename);
    static std::vector<BorrowRecord>  loadRecords(const std::string& filename);

    // 数据文件默认放在程序运行目录
    static std::string resourceFile() { return "resources.txt"; }
    static std::string readerFile() { return "readers.txt"; }
    static std::string recordFile() { return "records.txt"; }
};

#endif // STORAGE_H
