#include "AdvancedToolsWidget.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <QDir>
#include <QFileInfo>

#include "FileToolkit.h"

AdvancedToolsWidget::AdvancedToolsWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void AdvancedToolsWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);

    auto *archiveGroup = new QGroupBox(QStringLiteral("文件打包、压缩与归档"), this);
    auto *archiveLayout = new QVBoxLayout(archiveGroup);
    auto *archiveButtonLayout = new QHBoxLayout();
    m_archiveTypeBox = new QComboBox(this);
    m_archiveTypeBox->addItem(QStringLiteral("ZIP 压缩包"));
    m_archiveTypeBox->addItem(QStringLiteral("RAR 压缩包（需 WinRAR）"));
    m_archiveTypeBox->addItem(QStringLiteral("自定义打包(.fpk)"));
    m_packageKeyEdit = new QLineEdit(QStringLiteral("123"), this);
    m_archiveList = new QListWidget(this);
    m_archiveOutputEdit = new QLineEdit(this);
    m_archiveOutputEdit->setPlaceholderText(QStringLiteral("输出压缩包路径，例如 D:/demo/archive.zip 或 archive.rar"));

    auto *addFilesButton = new QPushButton(QStringLiteral("添加文件"), this);
    auto *addFolderButton = new QPushButton(QStringLiteral("添加文件夹"), this);
    auto *clearArchiveButton = new QPushButton(QStringLiteral("清空列表"), this);
    auto *zipButton = new QPushButton(QStringLiteral("执行打包/压缩"), this);

    archiveButtonLayout->addWidget(addFilesButton);
    archiveButtonLayout->addWidget(addFolderButton);
    archiveButtonLayout->addWidget(clearArchiveButton);
    archiveButtonLayout->addWidget(zipButton);

    archiveLayout->addWidget(new QLabel(QStringLiteral("支持 ZIP、RAR 和自定义打包。自定义打包采用非等长切片并打乱顺序，并结合密钥保护文件内容。默认密钥为 123，可自行修改。"), this));
    archiveLayout->addWidget(m_archiveTypeBox);
    archiveLayout->addWidget(new QLabel(QStringLiteral("自定义打包密钥："), this));
    archiveLayout->addWidget(m_packageKeyEdit);
    archiveLayout->addWidget(m_archiveList);
    archiveLayout->addWidget(m_archiveOutputEdit);
    archiveLayout->addLayout(archiveButtonLayout);

    auto *encryptGroup = new QGroupBox(QStringLiteral("文件加密与安全保护"), this);
    auto *encryptLayout = new QFormLayout(encryptGroup);
    auto *encryptInputButton = new QPushButton(QStringLiteral("选择输入文件"), this);
    auto *encryptOutputButton = new QPushButton(QStringLiteral("选择输出文件"), this);
    auto *encryptButton = new QPushButton(QStringLiteral("执行加密"), this);
    auto *decryptButton = new QPushButton(QStringLiteral("执行解密"), this);
    auto *encryptActionLayout = new QHBoxLayout();

    m_encryptInputEdit = new QLineEdit(this);
    m_encryptOutputEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    encryptActionLayout->addWidget(encryptButton);
    encryptActionLayout->addWidget(decryptButton);

    encryptLayout->addRow(encryptInputButton, m_encryptInputEdit);
    encryptLayout->addRow(encryptOutputButton, m_encryptOutputEdit);
    encryptLayout->addRow(QStringLiteral("口令："), m_passwordEdit);
    encryptLayout->addRow(encryptActionLayout);

    auto *stegoGroup = new QGroupBox(QStringLiteral("数据隐藏（图片隐写）"), this);
    auto *stegoLayout = new QFormLayout(stegoGroup);
    auto *stegoInputButton = new QPushButton(QStringLiteral("选择 PNG 图片"), this);
    auto *stegoOutputButton = new QPushButton(QStringLiteral("选择输出图片"), this);
    auto *embedButton = new QPushButton(QStringLiteral("嵌入文本"), this);
    auto *extractButton = new QPushButton(QStringLiteral("提取文本"), this);
    auto *stegoActionLayout = new QHBoxLayout();

    m_stegoInputEdit = new QLineEdit(this);
    m_stegoOutputEdit = new QLineEdit(this);
    m_secretEdit = new QPlainTextEdit(this);
    m_secretEdit->setPlaceholderText(QStringLiteral("输入要隐藏的文本，或点击“提取文本”后在这里查看结果"));

    stegoActionLayout->addWidget(embedButton);
    stegoActionLayout->addWidget(extractButton);

    stegoLayout->addRow(stegoInputButton, m_stegoInputEdit);
    stegoLayout->addRow(stegoOutputButton, m_stegoOutputEdit);
    stegoLayout->addRow(QStringLiteral("隐藏文本："), m_secretEdit);
    stegoLayout->addRow(stegoActionLayout);

    auto *convertGroup = new QGroupBox(QStringLiteral("文件格式转换与映射"), this);
    auto *convertLayout = new QFormLayout(convertGroup);
    auto *convertInputButton = new QPushButton(QStringLiteral("选择源文件"), this);
    auto *convertOutputButton = new QPushButton(QStringLiteral("选择输出文件"), this);
    auto *convertButton = new QPushButton(QStringLiteral("执行转换"), this);

    m_convertTypeBox = new QComboBox(this);
    m_convertTypeBox->addItem(QStringLiteral("TXT 转 PDF"));
    m_convertTypeBox->addItem(QStringLiteral("CSV 转 HTML 表格"));
    m_convertTypeBox->addItem(QStringLiteral("CSV 转 Excel XML(.xls)"));
    m_convertInputEdit = new QLineEdit(this);
    m_convertOutputEdit = new QLineEdit(this);

    convertLayout->addRow(QStringLiteral("转换类型："), m_convertTypeBox);
    convertLayout->addRow(convertInputButton, m_convertInputEdit);
    convertLayout->addRow(convertOutputButton, m_convertOutputEdit);
    convertLayout->addRow(convertButton);

    m_statusLabel = new QLabel(QStringLiteral("高级处理页支持 ZIP 打包、文件加密、图片隐写、TXT 转 PDF、CSV 转 HTML。"), this);
    m_statusLabel->setWordWrap(true);

    mainLayout->addWidget(archiveGroup);
    mainLayout->addWidget(encryptGroup);
    mainLayout->addWidget(stegoGroup);
    mainLayout->addWidget(convertGroup);
    mainLayout->addWidget(m_statusLabel);

    connect(addFilesButton, &QPushButton::clicked, this, &AdvancedToolsWidget::addFilesToArchive);
    connect(addFolderButton, &QPushButton::clicked, this, &AdvancedToolsWidget::addFolderToArchive);
    connect(clearArchiveButton, &QPushButton::clicked, this, &AdvancedToolsWidget::clearArchiveInputs);
    connect(zipButton, &QPushButton::clicked, this, &AdvancedToolsWidget::createZipArchive);

    connect(encryptInputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseEncryptionInput);
    connect(encryptOutputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseEncryptionOutput);
    connect(encryptButton, &QPushButton::clicked, this, &AdvancedToolsWidget::encryptFile);
    connect(decryptButton, &QPushButton::clicked, this, &AdvancedToolsWidget::decryptFile);

    connect(stegoInputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseStegoInput);
    connect(stegoOutputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseStegoOutput);
    connect(embedButton, &QPushButton::clicked, this, &AdvancedToolsWidget::embedSecretText);
    connect(extractButton, &QPushButton::clicked, this, &AdvancedToolsWidget::extractSecretText);

    connect(convertInputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseConvertInput);
    connect(convertOutputButton, &QPushButton::clicked, this, &AdvancedToolsWidget::chooseConvertOutput);
    connect(convertButton, &QPushButton::clicked, this, &AdvancedToolsWidget::convertFile);
    connect(m_archiveTypeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AdvancedToolsWidget::refreshDerivedOutputNames);
    connect(m_convertTypeBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AdvancedToolsWidget::refreshDerivedOutputNames);
}

void AdvancedToolsWidget::addFilesToArchive()
{
    const QStringList files = QFileDialog::getOpenFileNames(this, QStringLiteral("选择要打包的文件"), defaultDemoDirectory());
    for (const auto &file : files) {
        m_archiveList->addItem(file);
    }
    if (!files.isEmpty()) {
        m_archiveOutputEdit->setText(buildArchiveOutputPath());
    }
}

void AdvancedToolsWidget::addFolderToArchive()
{
    const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("选择要打包的文件夹"), defaultDemoDirectory());
    if (!folder.isEmpty()) {
        m_archiveList->addItem(folder);
        m_archiveOutputEdit->setText(buildArchiveOutputPath());
    }
}

void AdvancedToolsWidget::clearArchiveInputs()
{
    m_archiveList->clear();
    m_archiveOutputEdit->clear();
}

void AdvancedToolsWidget::createZipArchive()
{
    QStringList inputs;
    for (int row = 0; row < m_archiveList->count(); ++row) {
        inputs << m_archiveList->item(row)->text();
    }

    QString message;
    const QString outputPath = m_archiveOutputEdit->text().trimmed();
    bool ok = false;
    if (m_archiveTypeBox->currentIndex() == 0) {
        ok = FileToolkit::createZipArchive(inputs, outputPath, message);
    } else if (m_archiveTypeBox->currentIndex() == 1) {
        ok = FileToolkit::createRarArchive(inputs, outputPath, message);
    } else {
        ok = FileToolkit::createCustomPackage(inputs, outputPath, m_packageKeyEdit->text().trimmed().isEmpty() ? QStringLiteral("123") : m_packageKeyEdit->text().trimmed(), message);
    }

    if (ok) {
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::chooseEncryptionInput()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择输入文件"), defaultDemoDirectory());
    if (!path.isEmpty()) {
        m_encryptInputEdit->setText(path);
        m_encryptOutputEdit->setText(buildEncryptOutputPath(false));
    }
}

void AdvancedToolsWidget::chooseEncryptionOutput()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("选择输出文件"), m_encryptOutputEdit->text().trimmed().isEmpty() ? defaultDemoDirectory() : m_encryptOutputEdit->text().trimmed());
    if (!path.isEmpty()) {
        m_encryptOutputEdit->setText(path);
    }
}

void AdvancedToolsWidget::encryptFile()
{
    QString message;
    if (FileToolkit::encryptFile(m_encryptInputEdit->text().trimmed(), m_encryptOutputEdit->text().trimmed(), m_passwordEdit->text(), message)) {
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::decryptFile()
{
    const QString defaultEncryptPath = buildEncryptOutputPath(false);
    if (m_encryptOutputEdit->text().trimmed().isEmpty() || m_encryptOutputEdit->text().trimmed() == defaultEncryptPath) {
        m_encryptOutputEdit->setText(buildEncryptOutputPath(true));
    }

    QString message;
    if (FileToolkit::decryptFile(m_encryptInputEdit->text().trimmed(), m_encryptOutputEdit->text().trimmed(), m_passwordEdit->text(), message)) {
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::chooseStegoInput()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择 PNG 图片"), defaultDemoDirectory(), QStringLiteral("PNG 图片 (*.png)"));
    if (!path.isEmpty()) {
        m_stegoInputEdit->setText(path);
        m_stegoOutputEdit->setText(buildStegoOutputPath());
    }
}

void AdvancedToolsWidget::chooseStegoOutput()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("选择输出 PNG"), m_stegoOutputEdit->text().trimmed().isEmpty() ? defaultDemoDirectory() : m_stegoOutputEdit->text().trimmed(), QStringLiteral("PNG 图片 (*.png)"));
    if (!path.isEmpty()) {
        m_stegoOutputEdit->setText(path);
    }
}

void AdvancedToolsWidget::embedSecretText()
{
    QString message;
    if (FileToolkit::embedTextInImage(m_stegoInputEdit->text().trimmed(), m_secretEdit->toPlainText(), m_stegoOutputEdit->text().trimmed(), message)) {
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::extractSecretText()
{
    QString message;
    QString secretText;
    if (FileToolkit::extractTextFromImage(m_stegoInputEdit->text().trimmed(), secretText, message)) {
        m_secretEdit->setPlainText(secretText);
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::chooseConvertInput()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择源文件"), defaultDemoDirectory());
    if (!path.isEmpty()) {
        m_convertInputEdit->setText(path);
        m_convertOutputEdit->setText(buildConvertOutputPath());
    }
}

void AdvancedToolsWidget::chooseConvertOutput()
{
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("选择输出文件"), m_convertOutputEdit->text().trimmed().isEmpty() ? defaultDemoDirectory() : m_convertOutputEdit->text().trimmed());
    if (!path.isEmpty()) {
        m_convertOutputEdit->setText(path);
    }
}

void AdvancedToolsWidget::convertFile()
{
    QString message;
    bool ok = false;

    if (m_convertTypeBox->currentIndex() == 0) {
        ok = FileToolkit::convertTxtToPdf(m_convertInputEdit->text().trimmed(), m_convertOutputEdit->text().trimmed(), message);
    } else if (m_convertTypeBox->currentIndex() == 1) {
        ok = FileToolkit::convertCsvToHtml(m_convertInputEdit->text().trimmed(), m_convertOutputEdit->text().trimmed(), message);
    } else {
        ok = FileToolkit::convertCsvToExcelXml(m_convertInputEdit->text().trimmed(), m_convertOutputEdit->text().trimmed(), message);
    }

    if (ok) {
        m_statusLabel->setText(message);
    } else {
        QMessageBox::warning(this, QStringLiteral("提示"), message);
    }
}

void AdvancedToolsWidget::refreshDerivedOutputNames()
{
    if (m_archiveList->count() > 0) {
        m_archiveOutputEdit->setText(buildArchiveOutputPath());
    }
    if (!m_encryptInputEdit->text().trimmed().isEmpty()) {
        m_encryptOutputEdit->setText(buildEncryptOutputPath(false));
    }
    if (!m_stegoInputEdit->text().trimmed().isEmpty()) {
        m_stegoOutputEdit->setText(buildStegoOutputPath());
    }
    if (!m_convertInputEdit->text().trimmed().isEmpty()) {
        m_convertOutputEdit->setText(buildConvertOutputPath());
    }
}

QString AdvancedToolsWidget::defaultDemoDirectory() const
{
    const QString currentCandidate = QDir::current().filePath(QStringLiteral("demo_showcase"));
    if (QDir(currentCandidate).exists()) {
        return QDir(currentCandidate).absolutePath();
    }

    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 4; ++i) {
        const QString candidate = dir.filePath(QStringLiteral("demo_showcase"));
        if (QDir(candidate).exists()) {
            return QDir(candidate).absolutePath();
        }
        dir.cdUp();
    }

    return QStringLiteral("D:/000大学学习/大二下/刘慧勇 软件设计/filesystem/demo_showcase");
}

QString AdvancedToolsWidget::buildArchiveOutputPath() const
{
    if (m_archiveList->count() == 0) {
        return QString();
    }

    const QFileInfo info(m_archiveList->item(0)->text());
    QString suffix = QStringLiteral(".zip");
    QString postfix = QStringLiteral("-压缩包");
    if (m_archiveTypeBox->currentIndex() == 1) {
        suffix = QStringLiteral(".rar");
    } else if (m_archiveTypeBox->currentIndex() == 2) {
        suffix = QStringLiteral(".fpk");
        postfix = QStringLiteral("-自定义打包");
    }
    return info.dir().filePath(info.completeBaseName() + postfix + suffix);
}

QString AdvancedToolsWidget::buildEncryptOutputPath(bool decryptMode) const
{
    const QFileInfo info(m_encryptInputEdit->text().trimmed());
    if (!info.exists()) {
        return QString();
    }

    QString suffix = info.suffix();
    if (!suffix.isEmpty()) {
        suffix.prepend('.');
    }

    QString baseName = info.completeBaseName();
    if (decryptMode && baseName.endsWith(QStringLiteral("-加密"))) {
        baseName.chop(QStringLiteral("-加密").size());
    }

    const QString marker = decryptMode ? QStringLiteral("-解密") : QStringLiteral("-加密");
    return info.dir().filePath(baseName + marker + suffix);
}

QString AdvancedToolsWidget::buildStegoOutputPath() const
{
    const QFileInfo info(m_stegoInputEdit->text().trimmed());
    if (!info.exists()) {
        return QString();
    }
    return info.dir().filePath(info.completeBaseName() + QStringLiteral("-隐写.png"));
}

QString AdvancedToolsWidget::buildConvertOutputPath() const
{
    const QFileInfo info(m_convertInputEdit->text().trimmed());
    if (!info.exists()) {
        return QString();
    }

    if (m_convertTypeBox->currentIndex() == 0) {
        return info.dir().filePath(info.completeBaseName() + QStringLiteral("-转换.pdf"));
    }
    if (m_convertTypeBox->currentIndex() == 1) {
        return info.dir().filePath(info.completeBaseName() + QStringLiteral("-转换.html"));
    }
    return info.dir().filePath(info.completeBaseName() + QStringLiteral("-转换.xls"));
}
