#include "FileAnalyzer.h"

#include <QFileInfo>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <initializer_list>
#include <vector>

namespace
{
// std::filesystem 的时间类型和 Qt 的时间类型不同，这里做一次转换。
QDateTime toDateTime(const std::filesystem::file_time_type &fileTime)
{
    using namespace std::chrono;
    const auto systemNow = system_clock::now();
    const auto fileNow = std::filesystem::file_time_type::clock::now();
    const auto translated = systemNow + duration_cast<system_clock::duration>(fileTime - fileNow);
    return QDateTime::fromSecsSinceEpoch(duration_cast<seconds>(translated.time_since_epoch()).count());
}

// 读取文件头前若干个字节，用于做魔数识别。
std::vector<unsigned char> readHeaderBytes(const std::filesystem::path &filePath, std::size_t count)
{
    std::vector<unsigned char> buffer(count, 0);
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        return {};
    }
    input.read(reinterpret_cast<char *>(buffer.data()), static_cast<std::streamsize>(count));
    buffer.resize(static_cast<std::size_t>(input.gcount()));
    return buffer;
}

// 判断某个字节数组是否以给定魔数开头。
bool startsWith(const std::vector<unsigned char> &data, const std::initializer_list<unsigned char> &magic)
{
    if (data.size() < magic.size()) {
        return false;
    }
    return std::equal(magic.begin(), magic.end(), data.begin());
}

// 判断字节是否属于常见可打印文本字符。
bool isPrintableTextByte(unsigned char byte)
{
    return byte == '\n' || byte == '\r' || byte == '\t' || (byte >= 0x20 && byte <= 0x7E);
}

// 简单校验一段字节流是否符合 UTF-8 编码规则。
bool isValidUtf8(const std::vector<unsigned char> &data)
{
    std::size_t index = 0;
    while (index < data.size()) {
        const unsigned char byte = data[index];
        if (byte <= 0x7F) {
            ++index;
            continue;
        }

        int continuationCount = 0;
        if ((byte & 0xE0) == 0xC0) {
            continuationCount = 1;
            if (byte < 0xC2) {
                return false;
            }
        } else if ((byte & 0xF0) == 0xE0) {
            continuationCount = 2;
        } else if ((byte & 0xF8) == 0xF0) {
            continuationCount = 3;
            if (byte > 0xF4) {
                return false;
            }
        } else {
            return false;
        }

        if (index + continuationCount >= data.size()) {
            return false;
        }

        for (int offset = 1; offset <= continuationCount; ++offset) {
            if ((data[index + offset] & 0xC0) != 0x80) {
                return false;
            }
        }

        index += static_cast<std::size_t>(continuationCount + 1);
    }

    return true;
}

// 综合 BOM、UTF-8 合法性和可打印字符比例，判断文件是否更像文本。
QString detectTextEncoding(const std::vector<unsigned char> &header)
{
    if (header.empty()) {
        return QString();
    }

    if (startsWith(header, {0xEF, 0xBB, 0xBF})) {
        return QStringLiteral("txt(UTF-8 BOM)");
    }
    if (startsWith(header, {0xFF, 0xFE, 0x00, 0x00})) {
        return QStringLiteral("txt(UTF-32 LE)");
    }
    if (startsWith(header, {0x00, 0x00, 0xFE, 0xFF})) {
        return QStringLiteral("txt(UTF-32 BE)");
    }
    if (startsWith(header, {0xFF, 0xFE})) {
        return QStringLiteral("txt(UTF-16 LE)");
    }
    if (startsWith(header, {0xFE, 0xFF})) {
        return QStringLiteral("txt(UTF-16 BE)");
    }

    int printableCount = 0;
    int suspiciousControlCount = 0;
    int zeroByteCount = 0;

    for (unsigned char byte : header) {
        if (byte == 0x00) {
            ++zeroByteCount;
        }
        if (isPrintableTextByte(byte)) {
            ++printableCount;
        } else if (byte < 0x20 || byte == 0x7F) {
            ++suspiciousControlCount;
        }
    }

    const double printableRatio = static_cast<double>(printableCount) / header.size();
    const double controlRatio = static_cast<double>(suspiciousControlCount) / header.size();
    const double zeroRatio = static_cast<double>(zeroByteCount) / header.size();

    if (zeroRatio > 0.1) {
        return QString();
    }
    if (isValidUtf8(header) && printableRatio >= 0.6 && controlRatio <= 0.1) {
        return QStringLiteral("txt(UTF-8)");
    }
    if (printableRatio >= 0.85 && controlRatio <= 0.05) {
        return QStringLiteral("txt(ASCII/ANSI)");
    }

    return QString();
}
} // namespace

QVector<FileRecord> FileAnalyzer::scanDirectory(const std::filesystem::path &directory, bool recursive) const
{
    QVector<FileRecord> records;
    if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
        return records;
    }

    try {
        if (recursive) {
            // 递归扫描：会进入所有子文件夹
            for (const auto &entry : std::filesystem::recursive_directory_iterator(directory)) {
                if (entry.is_regular_file()) {
                    records.push_back(buildRecord(entry));
                }
            }
        } else {
            // 非递归扫描：只处理当前目录
            for (const auto &entry : std::filesystem::directory_iterator(directory)) {
                if (entry.is_regular_file()) {
                    records.push_back(buildRecord(entry));
                }
            }
        }
    } catch (const std::exception &) {
        // 某些目录可能没有访问权限，这里直接跳过。
    }

    return records;
}

QString FileAnalyzer::summarizeDirectory(const QVector<FileRecord> &records) const
{
    std::uintmax_t totalSize = 0;
    int matchedCount = 0;
    int mismatchedCount = 0;

    // 统计总大小、格式一致数量和格式异常数量。
    for (const auto &record : records) {
        totalSize += record.size;
        if (record.status == QStringLiteral("后缀与真实格式一致")) {
            ++matchedCount;
        } else if (record.status == QStringLiteral("后缀与真实格式不一致")) {
            ++mismatchedCount;
        }
    }

    return QStringLiteral("共扫描 %1 个文件，总大小 %2 KB；格式一致 %3 个，疑似伪装/异常 %4 个。")
        .arg(records.size())
        .arg(totalSize / 1024.0, 0, 'f', 2)
        .arg(matchedCount)
        .arg(mismatchedCount);
}

FileRecord FileAnalyzer::buildRecord(const std::filesystem::directory_entry &entry) const
{
    FileRecord record;
    const auto path = entry.path();
    const QFileInfo fileInfo(QString::fromStdWString(path.wstring()));

    // 同时保留“后缀类型”和“真实格式”，便于展示文件伪装检测结果。
    record.fileName = fileInfo.fileName();
    record.extension = fileInfo.suffix().toLower();
    record.detectedType = detectRealType(path);
    record.status = judgeConsistency(record.extension, record.detectedType);
    record.absolutePath = fileInfo.absoluteFilePath();
    record.size = entry.file_size();
    record.lastModified = toDateTime(entry.last_write_time());
    record.hidden = fileInfo.isHidden();
    record.readOnly = !fileInfo.isWritable();
    return record;
}

QString FileAnalyzer::detectRealType(const std::filesystem::path &filePath) const
{
    // 读取文件头字节，通过魔数判断真实格式。
    const auto header = readHeaderBytes(filePath, 512);
    if (header.empty()) {
        return QStringLiteral("未知");
    }

    // 常见二进制文件都带有比较固定的文件头标识。
    if (startsWith(header, {0x89, 0x50, 0x4E, 0x47})) {
        return QStringLiteral("png");
    }
    if (startsWith(header, {0xFF, 0xD8, 0xFF})) {
        return QStringLiteral("jpg");
    }
    if (startsWith(header, {0x47, 0x49, 0x46, 0x38})) {
        return QStringLiteral("gif");
    }
    if (startsWith(header, {0x25, 0x50, 0x44, 0x46})) {
        return QStringLiteral("pdf");
    }
    if (startsWith(header, {0x50, 0x4B, 0x03, 0x04})) {
        return QStringLiteral("zip");
    }
    if (startsWith(header, {0x52, 0x61, 0x72, 0x21})) {
        return QStringLiteral("rar");
    }
    if (startsWith(header, {0x49, 0x44, 0x33})) {
        return QStringLiteral("mp3");
    }
    if (header.size() >= 12 && header[4] == 0x66 && header[5] == 0x74 && header[6] == 0x79 && header[7] == 0x70) {
        return QStringLiteral("mp4");
    }

    // 如果没有命中常见二进制魔数，再进一步判断它是否属于文本类文件。
    const QString textType = detectTextEncoding(header);
    if (!textType.isEmpty()) {
        return textType;
    }

    return QStringLiteral("未知");
}

QString FileAnalyzer::judgeConsistency(const QString &extension, const QString &detectedType) const
{
    // 这一层逻辑主要用于课程设计展示“后缀伪装检测”。
    if (detectedType == QStringLiteral("未知")) {
        return QStringLiteral("无法识别");
    }
    if (extension.isEmpty()) {
        return QStringLiteral("无后缀，真实格式为 %1").arg(detectedType);
    }
    if (extension == detectedType) {
        return QStringLiteral("后缀与真实格式一致");
    }
    return QStringLiteral("后缀与真实格式不一致");
}
