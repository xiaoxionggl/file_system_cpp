#pragma once

#include <QDateTime>
#include <QString>
#include <QVector>

#include <cstdint>
#include <filesystem>

struct FileRecord
{
    // 文件名（不含路径）
    QString fileName;
    // 用户看到的后缀名，例如 txt / png
    QString extension;
    // 通过文件头魔数识别出的真实格式
    QString detectedType;
    // 后缀与真实格式是否一致
    QString status;
    // 文件完整路径
    QString absolutePath;
    // 文件大小，单位为字节
    std::uintmax_t size = 0;
    // 最后修改时间
    QDateTime lastModified;
    // 是否为隐藏文件
    bool hidden = false;
    // 是否为只读文件
    bool readOnly = false;
};

class FileAnalyzer
{
public:
    // 扫描指定目录中的文件，recursive=true 时递归扫描子目录
    QVector<FileRecord> scanDirectory(const std::filesystem::path &directory, bool recursive) const;
    // 对扫描结果做简单统计，返回展示给界面的摘要文字
    QString summarizeDirectory(const QVector<FileRecord> &records) const;

private:
    // 把单个目录项转换成界面展示用的文件记录
    FileRecord buildRecord(const std::filesystem::directory_entry &entry) const;
    // 根据文件头判断真实格式
    QString detectRealType(const std::filesystem::path &filePath) const;
    // 比较后缀与真实格式，生成说明文字
    QString judgeConsistency(const QString &extension, const QString &detectedType) const;
};
