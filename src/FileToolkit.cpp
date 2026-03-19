#include "FileToolkit.h"

#include <algorithm>
#include <QByteArray>
#include <QColor>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QProcess>
#include <QRandomGenerator>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif
#include <QTextDocument>
#include <QTextStream>
#include <QUrl>

#include <QPrinter>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace
{
constexpr quint32 kCustomPackageMagic = 0x46504B31; // FPK1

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

QByteArray passwordSignature(const QString &password)
{
    return QCryptographicHash::hash(QStringLiteral("fpk::") .toUtf8() + password.toUtf8(), QCryptographicHash::Sha256);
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

QStringList expandInputFiles(const QStringList &inputPaths)
{
    QStringList files;
    for (const auto &path : inputPaths) {
        const QFileInfo info(path);
        if (info.isFile()) {
            files << info.absoluteFilePath();
            continue;
        }

        if (info.isDir()) {
            QDirIterator iterator(info.absoluteFilePath(), QDir::Files, QDirIterator::Subdirectories);
            while (iterator.hasNext()) {
                files << iterator.next();
            }
        }
    }
    files.removeDuplicates();
    return files;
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

bool FileToolkit::createCustomPackage(const QStringList &inputPaths, const QString &outputPackagePath, const QString &password, QString &message)
{
    if (inputPaths.isEmpty()) {
        message = QStringLiteral("请先选择要打包的文件或文件夹。");
        return false;
    }
    if (outputPackagePath.trimmed().isEmpty()) {
        message = QStringLiteral("请先指定自定义打包文件输出路径。");
        return false;
    }
    if (password.trimmed().isEmpty()) {
        message = QStringLiteral("自定义打包密钥不能为空。");
        return false;
    }

    const QStringList files = expandInputFiles(inputPaths);
    if (files.isEmpty()) {
        message = QStringLiteral("没有可打包的文件。");
        return false;
    }

    const QDir baseDir = QFileInfo(inputPaths.first()).isDir()
        ? QDir(inputPaths.first())
        : QFileInfo(inputPaths.first()).dir();

    QFile outputFile(outputPackagePath);
    if (!outputFile.open(QIODevice::WriteOnly)) {
        message = QStringLiteral("无法创建自定义打包文件。");
        return false;
    }

    QDataStream out(&outputFile);
    out.setVersion(QDataStream::Qt_5_15);
    out << kCustomPackageMagic;
    out << passwordSignature(password);
    out << static_cast<quint32>(files.size());

    for (const auto &filePath : files) {
        QFile inputFile(filePath);
        if (!inputFile.open(QIODevice::ReadOnly)) {
            message = QStringLiteral("读取文件失败：%1").arg(filePath);
            return false;
        }

        const QByteArray data = inputFile.readAll();
        const QByteArray encryptedData = transformBytes(data, password + QStringLiteral("#payload"));
        QVector<QByteArray> chunks;
        QVector<quint64> offsets;
        quint64 offset = 0;
        int power = 0;

        // 采用 2^i 非等长切割，超过阈值后循环到较小块，避免尾部过大。
        while (offset < static_cast<quint64>(encryptedData.size())) {
            quint32 chunkSize = static_cast<quint32>(1u << qMin(power, 12));
            if (chunkSize > 4096) {
                chunkSize = 4096;
            }
            if (offset + chunkSize > static_cast<quint64>(encryptedData.size())) {
                chunkSize = static_cast<quint32>(encryptedData.size() - static_cast<int>(offset));
            }

            offsets.push_back(offset);
            chunks.push_back(encryptedData.mid(static_cast<int>(offset), static_cast<int>(chunkSize)));
            offset += chunkSize;
            power = (power + 1) % 10;
        }

        QVector<int> order;
        order.reserve(chunks.size());
        for (int i = 0; i < chunks.size(); ++i) {
            order.push_back(i);
        }
        std::shuffle(order.begin(), order.end(), *QRandomGenerator::global());

        const QString relativePath = baseDir.relativeFilePath(filePath);
        const QByteArray encryptedPath = transformBytes(relativePath.toUtf8(), password + QStringLiteral("#path"));
        out << encryptedPath;
        out << static_cast<quint64>(data.size());
        out << static_cast<quint32>(chunks.size());

        for (int storedIndex = 0; storedIndex < order.size(); ++storedIndex) {
            const int originalIndex = order[storedIndex];
            out << static_cast<quint64>(offsets[originalIndex]);
            out << static_cast<quint32>(chunks[originalIndex].size());
            out << static_cast<quint32>(storedIndex);
        }

        for (int storedIndex = 0; storedIndex < order.size(); ++storedIndex) {
            out << chunks[order[storedIndex]];
        }
    }

    message = QStringLiteral("自定义打包文件创建成功：%1").arg(outputPackagePath);
    return true;
}

bool FileToolkit::extractArchive(const QString &archivePath, const QString &outputDirPath, const QString &password, QString &message)
{
    if (archivePath.trimmed().isEmpty() || outputDirPath.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择压缩文件和解压输出目录。");
        return false;
    }

    const QFileInfo info(archivePath);
    const QString suffix = info.suffix().toLower();
    QDir().mkpath(outputDirPath);

    if (suffix == QStringLiteral("fpk")) {
        if (password.trimmed().isEmpty()) {
            message = QStringLiteral("解包自定义打包文件时必须输入密钥。");
            return false;
        }

        QFile inputFile(archivePath);
        if (!inputFile.open(QIODevice::ReadOnly)) {
            message = QStringLiteral("无法打开自定义打包文件。");
            return false;
        }

        QDataStream in(&inputFile);
        in.setVersion(QDataStream::Qt_5_15);

        quint32 magic = 0;
        QByteArray storedSignature;
        quint32 fileCount = 0;
        in >> magic;
        in >> storedSignature;
        in >> fileCount;
        if (magic != kCustomPackageMagic) {
            message = QStringLiteral("自定义打包文件格式无效。");
            return false;
        }
        if (storedSignature != passwordSignature(password)) {
            message = QStringLiteral("密钥错误，无法解包该自定义打包文件。");
            return false;
        }

        for (quint32 fileIndex = 0; fileIndex < fileCount; ++fileIndex) {
            QByteArray encryptedPath;
            quint64 originalSize = 0;
            quint32 chunkCount = 0;
            in >> encryptedPath;
            in >> originalSize;
            in >> chunkCount;

            QVector<quint64> offsets(chunkCount);
            QVector<quint32> sizes(chunkCount);
            QVector<quint32> storedIndexes(chunkCount);
            for (quint32 i = 0; i < chunkCount; ++i) {
                in >> offsets[i];
                in >> sizes[i];
                in >> storedIndexes[i];
            }

            QVector<QByteArray> storedChunks(chunkCount);
            for (quint32 i = 0; i < chunkCount; ++i) {
                in >> storedChunks[i];
            }

            QByteArray reconstructed(static_cast<int>(originalSize), 0);
            for (quint32 i = 0; i < chunkCount; ++i) {
                const quint32 storedIndex = storedIndexes[i];
                if (storedIndex >= static_cast<quint32>(storedChunks.size())) {
                    message = QStringLiteral("自定义打包文件损坏。");
                    return false;
                }
                const QByteArray &chunk = storedChunks[storedIndex];
                std::copy(chunk.begin(), chunk.end(), reconstructed.begin() + static_cast<int>(offsets[i]));
            }

            const QByteArray decryptedData = transformBytes(reconstructed, password + QStringLiteral("#payload"));
            const QString relativePath = QString::fromUtf8(transformBytes(encryptedPath, password + QStringLiteral("#path")));
            const QString targetPath = QDir(outputDirPath).filePath(relativePath);
            QDir().mkpath(QFileInfo(targetPath).dir().absolutePath());
            QFile output(targetPath);
            if (!output.open(QIODevice::WriteOnly)) {
                message = QStringLiteral("解包输出文件失败：%1").arg(targetPath);
                return false;
            }
            output.write(decryptedData);
        }

        message = QStringLiteral("自定义打包文件解包完成：%1").arg(outputDirPath);
        return true;
    }

    if (suffix == QStringLiteral("zip")) {
        const QString command = QStringLiteral(
            "Expand-Archive -LiteralPath %1 -DestinationPath %2 -Force")
                                    .arg(escapeForPowerShell(archivePath), escapeForPowerShell(outputDirPath));

        QProcess process;
        process.start(QStringLiteral("powershell.exe"),
                      {QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"), QStringLiteral("-Command"), command});
        if (!process.waitForFinished(-1)) {
            message = QStringLiteral("ZIP 解压命令执行超时。");
            return false;
        }
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            message = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            if (message.isEmpty()) {
                message = QStringLiteral("ZIP 解压失败。");
            }
            return false;
        }
        message = QStringLiteral("ZIP 解压完成：%1").arg(outputDirPath);
        return true;
    }

    if (suffix == QStringLiteral("rar")) {
        QProcess probe;
        probe.start(QStringLiteral("where"), {QStringLiteral("unrar")});
        probe.waitForFinished();
        const bool hasUnrar = probe.exitCode() == 0;

        QProcess probeRar;
        probeRar.start(QStringLiteral("where"), {QStringLiteral("rar")});
        probeRar.waitForFinished();
        const bool hasRar = probeRar.exitCode() == 0;

        QString program;
        if (hasUnrar) {
            program = QStringLiteral("unrar");
        } else if (hasRar) {
            program = QStringLiteral("rar");
        } else {
            message = QStringLiteral("系统未找到 unrar.exe 或 rar.exe，无法解压 RAR。");
            return false;
        }

        QProcess process;
        process.start(program, {QStringLiteral("x"), QStringLiteral("-o+"), archivePath, outputDirPath});
        if (!process.waitForFinished(-1)) {
            message = QStringLiteral("RAR 解压命令执行超时。");
            return false;
        }
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() > 1) {
            message = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            if (message.isEmpty()) {
                message = QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
            }
            if (message.isEmpty()) {
                message = QStringLiteral("RAR 解压失败。");
            }
            return false;
        }
        message = QStringLiteral("RAR 解压完成：%1").arg(outputDirPath);
        return true;
    }

    message = QStringLiteral("当前仅支持解压 ZIP 和 RAR 文件。");
    return false;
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

bool FileToolkit::setHiddenAttribute(const QString &path, bool hidden, QString &message)
{
    if (path.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择文件。");
        return false;
    }

#ifdef Q_OS_WIN
    const std::wstring nativePath = QDir::toNativeSeparators(path).toStdWString();
    DWORD attrs = GetFileAttributesW(nativePath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        message = QStringLiteral("读取文件属性失败。");
        return false;
    }

    if (hidden) {
        attrs |= FILE_ATTRIBUTE_HIDDEN;
    } else {
        attrs &= ~FILE_ATTRIBUTE_HIDDEN;
    }

    if (!SetFileAttributesW(nativePath.c_str(), attrs)) {
        message = QStringLiteral("修改隐藏属性失败。");
        return false;
    }
#else
    Q_UNUSED(hidden);
    message = QStringLiteral("当前平台未实现隐藏属性修改。");
    return false;
#endif

    message = hidden ? QStringLiteral("已设置为隐藏文件。") : QStringLiteral("已取消隐藏属性。");
    return true;
}

bool FileToolkit::setReadOnlyAttribute(const QString &path, bool readOnly, QString &message)
{
    if (path.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择文件。");
        return false;
    }

#ifdef Q_OS_WIN
    const std::wstring nativePath = QDir::toNativeSeparators(path).toStdWString();
    DWORD attrs = GetFileAttributesW(nativePath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        message = QStringLiteral("读取文件属性失败。");
        return false;
    }

    if (readOnly) {
        attrs |= FILE_ATTRIBUTE_READONLY;
    } else {
        attrs &= ~FILE_ATTRIBUTE_READONLY;
    }

    if (!SetFileAttributesW(nativePath.c_str(), attrs)) {
        message = QStringLiteral("修改只读属性失败。");
        return false;
    }
#else
    QFile file(path);
    auto permissions = file.permissions();
    if (readOnly) {
        permissions &= ~(QFileDevice::WriteOwner | QFileDevice::WriteUser | QFileDevice::WriteGroup | QFileDevice::WriteOther);
    } else {
        permissions |= QFileDevice::WriteOwner;
    }
    if (!file.setPermissions(permissions)) {
        message = QStringLiteral("修改只读属性失败。");
        return false;
    }
#endif

    message = readOnly ? QStringLiteral("已设置为只读文件。") : QStringLiteral("已取消只读属性。");
    return true;
}

bool FileToolkit::openWithDefaultApplication(const QString &path, QString &message)
{
    if (path.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择文件。");
        return false;
    }

    const bool ok = QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    message = ok ? QStringLiteral("已调用系统默认程序打开文件。") : QStringLiteral("调用系统默认程序打开失败。");
    return ok;
}

bool FileToolkit::renameFile(const QString &path, const QString &newName, QString &message)
{
    if (path.trimmed().isEmpty() || newName.trimmed().isEmpty()) {
        message = QStringLiteral("文件路径或新名称不能为空。");
        return false;
    }

    const QFileInfo info(path);
    const QString targetPath = info.dir().filePath(newName);
    if (QFile::exists(targetPath)) {
        message = QStringLiteral("目标名称已存在，请换一个名称。");
        return false;
    }

    QFile file(path);
    if (!file.rename(targetPath)) {
        message = QStringLiteral("重命名失败。");
        return false;
    }

    message = QStringLiteral("文件已重命名为：%1").arg(newName);
    return true;
}

bool FileToolkit::deleteFile(const QString &path, QString &message)
{
    if (path.trimmed().isEmpty()) {
        message = QStringLiteral("请先选择文件。");
        return false;
    }

    QFile file(path);
    if (!file.remove()) {
        message = QStringLiteral("删除文件失败。");
        return false;
    }

    message = QStringLiteral("文件已删除。");
    return true;
}
