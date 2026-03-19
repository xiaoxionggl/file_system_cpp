#include "FileToolkit.h"

#include <QByteArray>
#include <QColor>
#include <QCryptographicHash>
#include <QFile>
#include <QImage>
#include <QProcess>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif
#include <QTextDocument>
#include <QTextStream>

#include <QPrinter>

namespace
{
QString escapeForPowerShell(const QString &text)
{
    QString escaped = text;
    escaped.replace('\'', "''");
    return QStringLiteral("'%1'").arg(escaped);
}

QByteArray transformBytes(const QByteArray &input, const QString &password)
{
    QByteArray output = input;
    QByteArray keySeed = password.toUtf8();
    QByteArray keyStream;
    int blockIndex = 0;

    while (keyStream.size() < input.size()) {
        keyStream += QCryptographicHash::hash(keySeed + QByteArray::number(blockIndex), QCryptographicHash::Sha256);
        ++blockIndex;
    }

    for (int i = 0; i < input.size(); ++i) {
        output[i] = input[i] ^ keyStream[i];
    }
    return output;
}

QVector<int> bytesToBits(const QByteArray &data)
{
    QVector<int> bits;
    bits.reserve(data.size() * 8);
    for (unsigned char byte : data) {
        for (int bit = 7; bit >= 0; --bit) {
            bits.push_back((byte >> bit) & 1);
        }
    }
    return bits;
}

QByteArray bitsToBytes(const QVector<int> &bits)
{
    QByteArray result;
    for (int index = 0; index + 7 < bits.size(); index += 8) {
        unsigned char value = 0;
        for (int offset = 0; offset < 8; ++offset) {
            value = static_cast<unsigned char>((value << 1) | bits[index + offset]);
        }
        result.append(static_cast<char>(value));
    }
    return result;
}

QString csvLineToHtmlRow(const QString &line)
{
    const QStringList cells = line.split(',');
    QString row = QStringLiteral("<tr>");
    for (const auto &cell : cells) {
        row += QStringLiteral("<td>%1</td>").arg(cell.toHtmlEscaped());
    }
    row += QStringLiteral("</tr>");
    return row;
}

QStringList splitCsvLine(const QString &line)
{
    QStringList result;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line[i];
        if (ch == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == ',' && !inQuotes) {
            result << current;
            current.clear();
        } else {
            current += ch;
        }
    }

    result << current;
    return result;
}
} // namespace

bool FileToolkit::createZipArchive(const QStringList &inputPaths, const QString &outputZipPath, QString &message)
{
    if (inputPaths.isEmpty()) {
        message = QStringLiteral("请先选择要压缩的文件或文件夹。");
        return false;
    }
    if (outputZipPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先指定 ZIP 输出路径。");
        return false;
    }

    QStringList escapedInputs;
    for (const auto &path : inputPaths) {
        escapedInputs << escapeForPowerShell(path);
    }

    const QString output = escapeForPowerShell(outputZipPath);
    const QString command = QStringLiteral(
        "Compress-Archive -LiteralPath @(%1) -DestinationPath %2 -Force")
                                .arg(escapedInputs.join(QStringLiteral(", ")), output);

    QProcess process;
    process.start(QStringLiteral("powershell.exe"),
                  {QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"), QStringLiteral("-Command"), command});

    if (!process.waitForFinished(-1)) {
        message = QStringLiteral("压缩命令执行超时。");
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        message = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        if (message.isEmpty()) {
            message = QStringLiteral("创建 ZIP 压缩包失败。");
        }
        return false;
    }

    message = QStringLiteral("ZIP 压缩包创建成功：%1").arg(outputZipPath);
    return true;
}

bool FileToolkit::createRarArchive(const QStringList &inputPaths, const QString &outputRarPath, QString &message)
{
    if (inputPaths.isEmpty()) {
        message = QStringLiteral("请先选择要压缩的文件或文件夹。");
        return false;
    }
    if (outputRarPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先指定 RAR 输出路径。");
        return false;
    }

    QProcess probe;
    probe.start(QStringLiteral("where"), {QStringLiteral("rar")});
    probe.waitForFinished();
    if (probe.exitCode() != 0) {
        message = QStringLiteral("系统未找到 rar.exe，请先安装 WinRAR 或将 rar.exe 加入 PATH。");
        return false;
    }

    QStringList arguments;
    arguments << QStringLiteral("a") << QStringLiteral("-ep1") << outputRarPath;
    arguments << inputPaths;

    QProcess process;
    process.start(QStringLiteral("rar"), arguments);
    if (!process.waitForFinished(-1)) {
        message = QStringLiteral("RAR 压缩命令执行超时。");
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() > 1) {
        message = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        if (message.isEmpty()) {
            message = QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
        }
        if (message.isEmpty()) {
            message = QStringLiteral("创建 RAR 压缩包失败。");
        }
        return false;
    }

    message = QStringLiteral("RAR 压缩包创建成功：%1").arg(outputRarPath);
    return true;
}

bool FileToolkit::encryptFile(const QString &inputPath, const QString &outputPath, const QString &password, QString &message)
{
    if (inputPath.trimmed().isEmpty() || outputPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择输入文件和输出文件。");
        return false;
    }
    if (password.isEmpty()) {
        message = QStringLiteral("密码不能为空。");
        return false;
    }

    QFile inputFile(inputPath);
    if (!inputFile.open(QIODevice::ReadOnly)) {
        message = QStringLiteral("无法打开待加密文件。");
        return false;
    }

    QFile outputFile(outputPath);
    if (!outputFile.open(QIODevice::WriteOnly)) {
        message = QStringLiteral("无法创建输出文件。");
        return false;
    }

    const QByteArray encrypted = transformBytes(inputFile.readAll(), password);
    outputFile.write(encrypted);
    message = QStringLiteral("加密完成：%1").arg(outputPath);
    return true;
}

bool FileToolkit::decryptFile(const QString &inputPath, const QString &outputPath, const QString &password, QString &message)
{
    if (inputPath.trimmed().isEmpty() || outputPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择输入文件和输出文件。");
        return false;
    }
    if (password.isEmpty()) {
        message = QStringLiteral("密码不能为空。");
        return false;
    }

    QFile inputFile(inputPath);
    if (!inputFile.open(QIODevice::ReadOnly)) {
        message = QStringLiteral("无法打开待解密文件。");
        return false;
    }

    QFile outputFile(outputPath);
    if (!outputFile.open(QIODevice::WriteOnly)) {
        message = QStringLiteral("无法创建输出文件。");
        return false;
    }

    const QByteArray decrypted = transformBytes(inputFile.readAll(), password);
    outputFile.write(decrypted);
    message = QStringLiteral("解密完成：%1").arg(outputPath);
    return true;
}

bool FileToolkit::embedTextInImage(const QString &imagePath, const QString &secretText, const QString &outputImagePath, QString &message)
{
    if (imagePath.trimmed().isEmpty() || outputImagePath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择输入图片和输出图片路径。");
        return false;
    }
    QImage image(imagePath);
    if (image.isNull()) {
        message = QStringLiteral("载体图片打开失败，请选择 PNG 图片。");
        return false;
    }

    if (secretText.isEmpty()) {
        message = QStringLiteral("隐藏内容不能为空。");
        return false;
    }

    QImage converted = image.convertToFormat(QImage::Format_ARGB32);
    const QByteArray payload = secretText.toUtf8();
    const quint32 length = static_cast<quint32>(payload.size());

    QByteArray package;
    package.append(static_cast<char>((length >> 24) & 0xFF));
    package.append(static_cast<char>((length >> 16) & 0xFF));
    package.append(static_cast<char>((length >> 8) & 0xFF));
    package.append(static_cast<char>(length & 0xFF));
    package.append(payload);

    const QVector<int> bits = bytesToBits(package);
    const int capacity = converted.width() * converted.height() * 3;
    if (bits.size() > capacity) {
        message = QStringLiteral("图片容量不足，无法隐藏这么多文本。");
        return false;
    }

    int bitIndex = 0;
    for (int y = 0; y < converted.height() && bitIndex < bits.size(); ++y) {
        for (int x = 0; x < converted.width() && bitIndex < bits.size(); ++x) {
            QColor color = converted.pixelColor(x, y);
            int red = color.red();
            int green = color.green();
            int blue = color.blue();

            red = (red & ~1) | bits[bitIndex++];
            if (bitIndex < bits.size()) {
                green = (green & ~1) | bits[bitIndex++];
            }
            if (bitIndex < bits.size()) {
                blue = (blue & ~1) | bits[bitIndex++];
            }

            color.setRgb(red, green, blue, color.alpha());
            converted.setPixelColor(x, y, color);
        }
    }

    if (!converted.save(outputImagePath, "PNG")) {
        message = QStringLiteral("隐写图片保存失败。");
        return false;
    }

    message = QStringLiteral("文本已成功嵌入图片：%1").arg(outputImagePath);
    return true;
}

bool FileToolkit::extractTextFromImage(const QString &imagePath, QString &secretText, QString &message)
{
    if (imagePath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择图片。");
        return false;
    }
    QImage image(imagePath);
    if (image.isNull()) {
        message = QStringLiteral("图片打开失败。");
        return false;
    }

    QImage converted = image.convertToFormat(QImage::Format_ARGB32);
    QVector<int> bits;
    bits.reserve(converted.width() * converted.height() * 3);

    for (int y = 0; y < converted.height(); ++y) {
        for (int x = 0; x < converted.width(); ++x) {
            const QColor color = converted.pixelColor(x, y);
            bits.push_back(color.red() & 1);
            bits.push_back(color.green() & 1);
            bits.push_back(color.blue() & 1);
        }
    }

    if (bits.size() < 32) {
        message = QStringLiteral("图片中没有足够的数据。");
        return false;
    }

    quint32 length = 0;
    for (int index = 0; index < 32; ++index) {
        length = (length << 1) | static_cast<quint32>(bits[index]);
    }

    const int requiredBits = 32 + static_cast<int>(length) * 8;
    if (requiredBits > bits.size()) {
        message = QStringLiteral("图片中的隐藏数据不完整。");
        return false;
    }

    QVector<int> payloadBits;
    payloadBits.reserve(static_cast<int>(length) * 8);
    for (int index = 32; index < requiredBits; ++index) {
        payloadBits.push_back(bits[index]);
    }

    secretText = QString::fromUtf8(bitsToBytes(payloadBits));
    message = QStringLiteral("隐藏文本提取成功。");
    return true;
}

bool FileToolkit::convertTxtToPdf(const QString &inputPath, const QString &outputPath, QString &message)
{
    if (inputPath.trimmed().isEmpty() || outputPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择源文件和输出文件。");
        return false;
    }
    QFile inputFile(inputPath);
    if (!inputFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        message = QStringLiteral("无法打开 TXT 文件。");
        return false;
    }

    QTextStream stream(&inputFile);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif
    const QString content = stream.readAll();

    QTextDocument document;
    document.setPlainText(content);

    QPrinter printer(QPrinter::PrinterResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(outputPath);
    document.print(&printer);

    message = QStringLiteral("TXT 已转换为 PDF：%1").arg(outputPath);
    return true;
}

bool FileToolkit::convertCsvToHtml(const QString &inputPath, const QString &outputPath, QString &message)
{
    if (inputPath.trimmed().isEmpty() || outputPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择源文件和输出文件。");
        return false;
    }
    QFile inputFile(inputPath);
    if (!inputFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        message = QStringLiteral("无法打开 CSV 文件。");
        return false;
    }

    QTextStream stream(&inputFile);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif

    QString html = QStringLiteral(
        "<html><head><meta charset=\"utf-8\">"
        "<style>body{font-family:'Microsoft YaHei';}table{border-collapse:collapse;}td,th{border:1px solid #666;padding:6px 10px;}</style>"
        "</head><body><table>");

    bool firstLine = true;
    while (!stream.atEnd()) {
        const QString line = stream.readLine();
        if (line.trimmed().isEmpty()) {
            continue;
        }

        if (firstLine) {
            const QStringList headers = line.split(',');
            html += QStringLiteral("<tr>");
            for (const auto &header : headers) {
                html += QStringLiteral("<th>%1</th>").arg(header.toHtmlEscaped());
            }
            html += QStringLiteral("</tr>");
            firstLine = false;
            continue;
        }

        html += csvLineToHtmlRow(line);
    }
    html += QStringLiteral("</table></body></html>");

    QFile outputFile(outputPath);
    if (!outputFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        message = QStringLiteral("无法创建 HTML 输出文件。");
        return false;
    }

    QTextStream out(&outputFile);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif
    out << html;

    message = QStringLiteral("CSV 已转换为 HTML：%1").arg(outputPath);
    return true;
}

bool FileToolkit::convertCsvToExcelXml(const QString &inputPath, const QString &outputPath, QString &message)
{
    if (inputPath.trimmed().isEmpty() || outputPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择源文件和输出文件。");
        return false;
    }

    QFile inputFile(inputPath);
    if (!inputFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        message = QStringLiteral("无法打开 CSV 文件。");
        return false;
    }

    QTextStream stream(&inputFile);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif

    QString xml = QStringLiteral(
        "<?xml version=\"1.0\"?>"
        "<?mso-application progid=\"Excel.Sheet\"?>"
        "<Workbook xmlns=\"urn:schemas-microsoft-com:office:spreadsheet\" "
        "xmlns:ss=\"urn:schemas-microsoft-com:office:spreadsheet\">"
        "<Worksheet ss:Name=\"Sheet1\"><Table>");

    while (!stream.atEnd()) {
        const QString line = stream.readLine();
        if (line.trimmed().isEmpty()) {
            continue;
        }

        xml += QStringLiteral("<Row>");
        for (const auto &cell : splitCsvLine(line)) {
            xml += QStringLiteral("<Cell><Data ss:Type=\"String\">%1</Data></Cell>").arg(cell.toHtmlEscaped());
        }
        xml += QStringLiteral("</Row>");
    }

    xml += QStringLiteral("</Table></Worksheet></Workbook>");

    QFile outputFile(outputPath);
    if (!outputFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        message = QStringLiteral("无法创建 Excel XML 输出文件。");
        return false;
    }

    QTextStream out(&outputFile);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif
    out << xml;

    message = QStringLiteral("CSV 已转换为 Excel 可打开的 XML/XLS 文件：%1").arg(outputPath);
    return true;
}
