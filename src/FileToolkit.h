#pragma once

#include <QString>
#include <QStringList>

class FileToolkit
{
public:
    // 使用 Windows 自带的 Compress-Archive 创建 ZIP 压缩包。
    static bool createZipArchive(const QStringList &inputPaths, const QString &outputZipPath, QString &message);
    // 如果系统安装了 WinRAR/rar.exe，则可以创建 RAR 压缩包。
    static bool createRarArchive(const QStringList &inputPaths, const QString &outputRarPath, QString &message);

    // 使用口令派生的伪随机密钥流对文件做异或加密/解密。
    static bool encryptFile(const QString &inputPath, const QString &outputPath, const QString &password, QString &message);
    static bool decryptFile(const QString &inputPath, const QString &outputPath, const QString &password, QString &message);

    // 将文本信息嵌入 PNG 图片的最低有效位中。
    static bool embedTextInImage(const QString &imagePath, const QString &secretText, const QString &outputImagePath, QString &message);
    static bool extractTextFromImage(const QString &imagePath, QString &secretText, QString &message);

    // 文件格式转换示例。
    static bool convertTxtToPdf(const QString &inputPath, const QString &outputPath, QString &message);
    static bool convertCsvToHtml(const QString &inputPath, const QString &outputPath, QString &message);
    static bool convertCsvToExcelXml(const QString &inputPath, const QString &outputPath, QString &message);
};
