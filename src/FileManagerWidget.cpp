#include "FileManagerWidget.h"

#include <QCheckBox>
#include <QFileDialog>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTreeView>
#include <QVBoxLayout>

#include <QDir>
#include <QFileInfo>

#include <algorithm>
#include <filesystem>

FileManagerWidget::FileManagerWidget(QWidget *parent)
    : QWidget(parent), m_dirModel(new QFileSystemModel(this)), m_analyzer(new FileAnalyzer())
{
    setupUi();
    setCurrentDirectory(QDir::homePath());
}

FileManagerWidget::~FileManagerWidget()
{
    delete m_analyzer;
}

void FileManagerWidget::setupUi()
{
    // 整体结构模仿 Windows 资源管理器：上方工具栏，中间左右分栏。
    auto *mainLayout = new QVBoxLayout(this);
    auto *pathLayout = new QHBoxLayout();
    auto *buttonLayout = new QHBoxLayout();
    auto *splitter = new QSplitter(Qt::Horizontal, this);

    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setPlaceholderText(QStringLiteral("当前文件夹路径"));
    m_pathEdit->setReadOnly(true);

    auto *browseButton = new QPushButton(QStringLiteral("跳转文件夹"), this);
    auto *refreshButton = new QPushButton(QStringLiteral("刷新当前目录"), this);
    auto *deepAnalyzeButton = new QPushButton(QStringLiteral("深度分析当前目录"), this);
    auto *sortButton = new QPushButton(QStringLiteral("按大小降序"), this);
    auto *sortTimeButton = new QPushButton(QStringLiteral("按时间降序"), this);
    auto *hiddenButton = new QPushButton(QStringLiteral("仅显示隐藏文件"), this);
    auto *resetButton = new QPushButton(QStringLiteral("恢复当前目录"), this);

    m_recursiveCheck = new QCheckBox(QStringLiteral("深度分析时递归子文件夹"), this);
    m_recursiveCheck->setChecked(true);

    m_summaryLabel = new QLabel(QStringLiteral("左侧选择文件夹后，右侧仅加载当前层文件，避免直接扫描整个磁盘。"), this);
    m_summaryLabel->setWordWrap(true);

    // 传入空路径可以让模型按系统根显示，Windows 下能看到各个盘符。
    m_dirModel->setRootPath(QString());
    m_dirModel->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::Drives);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_dirModel);
    m_treeView->setRootIndex(m_dirModel->index(QString()));
    m_treeView->setHeaderHidden(false);
    m_treeView->setColumnHidden(1, true);
    m_treeView->setColumnHidden(2, true);
    m_treeView->setColumnHidden(3, true);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("文件名"),
        QStringLiteral("后缀"),
        QStringLiteral("真实格式"),
        QStringLiteral("一致性"),
        QStringLiteral("大小(字节)"),
        QStringLiteral("最后修改时间"),
        QStringLiteral("隐藏"),
        QStringLiteral("完整路径")
    });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);

    splitter->addWidget(m_treeView);
    splitter->addWidget(m_table);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);

    pathLayout->addWidget(new QLabel(QStringLiteral("当前位置："), this));
    pathLayout->addWidget(m_pathEdit);
    pathLayout->addWidget(browseButton);

    buttonLayout->addWidget(refreshButton);
    buttonLayout->addWidget(deepAnalyzeButton);
    buttonLayout->addWidget(sortButton);
    buttonLayout->addWidget(sortTimeButton);
    buttonLayout->addWidget(hiddenButton);
    buttonLayout->addWidget(resetButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_recursiveCheck);

    mainLayout->addLayout(pathLayout);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_summaryLabel);
    mainLayout->addWidget(splitter);

    connect(browseButton, &QPushButton::clicked, this, &FileManagerWidget::chooseDirectory);
    connect(refreshButton, &QPushButton::clicked, this, &FileManagerWidget::refreshCurrentDirectory);
    connect(deepAnalyzeButton, &QPushButton::clicked, this, &FileManagerWidget::deepAnalyzeCurrentDirectory);
    connect(sortButton, &QPushButton::clicked, this, &FileManagerWidget::sortBySizeDescending);
    connect(sortTimeButton, &QPushButton::clicked, this, &FileManagerWidget::sortByModifiedTimeDescending);
    connect(hiddenButton, &QPushButton::clicked, this, &FileManagerWidget::showOnlyHiddenFiles);
    connect(resetButton, &QPushButton::clicked, this, &FileManagerWidget::resetView);
    connect(m_treeView, &QTreeView::clicked, this, &FileManagerWidget::handleDirectorySelected);
}

void FileManagerWidget::chooseDirectory()
{
    const QString path = QFileDialog::getExistingDirectory(this, QStringLiteral("选择文件夹"), m_currentDirectory);
    if (!path.isEmpty()) {
        setCurrentDirectory(path);
    }
}

void FileManagerWidget::handleDirectorySelected(const QModelIndex &index)
{
    const QString path = m_dirModel->filePath(index);
    if (!path.isEmpty()) {
        setCurrentDirectory(path);
    }
}

void FileManagerWidget::refreshCurrentDirectory()
{
    if (m_currentDirectory.isEmpty()) {
        return;
    }
    loadDirectoryRecords(m_currentDirectory, false, QStringLiteral("当前目录浏览"));
}

void FileManagerWidget::deepAnalyzeCurrentDirectory()
{
    if (m_currentDirectory.isEmpty()) {
        return;
    }

    if (m_recursiveCheck->isChecked() && QDir(m_currentDirectory).isRoot()) {
        const auto answer = QMessageBox::question(
            this,
            QStringLiteral("提示"),
            QStringLiteral("当前选中的是磁盘根目录，递归分析可能耗时较长。是否继续？"));
        if (answer != QMessageBox::Yes) {
            return;
        }
    }

    loadDirectoryRecords(m_currentDirectory, m_recursiveCheck->isChecked(), QStringLiteral("深度分析结果"));
}

void FileManagerWidget::sortBySizeDescending()
{
    // 只对当前表格中的记录排序，不重新扫描目录。
    std::sort(m_currentRecords.begin(), m_currentRecords.end(), [](const FileRecord &left, const FileRecord &right) {
        return left.size > right.size;
    });
    populateTable();
}

void FileManagerWidget::sortByModifiedTimeDescending()
{
    // 按最后修改时间排序，便于快速找到最新文件。
    std::sort(m_currentRecords.begin(), m_currentRecords.end(), [](const FileRecord &left, const FileRecord &right) {
        return left.lastModified > right.lastModified;
    });
    populateTable();
}

void FileManagerWidget::showOnlyHiddenFiles()
{
    QVector<FileRecord> filtered;
    for (const auto &record : m_allRecords) {
        if (record.hidden) {
            filtered.push_back(record);
        }
    }

    m_currentRecords = filtered;
    populateTable();
    m_summaryLabel->setText(QStringLiteral("当前目录中共找到隐藏文件 %1 个。").arg(m_currentRecords.size()));
}

void FileManagerWidget::resetView()
{
    m_currentRecords = m_allRecords;
    populateTable();
    m_summaryLabel->setText(m_analyzer->summarizeDirectory(m_currentRecords));
}

void FileManagerWidget::setCurrentDirectory(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isDir()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("所选路径不是有效文件夹。"));
        return;
    }

    m_currentDirectory = info.absoluteFilePath();
    m_pathEdit->setText(m_currentDirectory);

    const QModelIndex treeIndex = m_dirModel->index(m_currentDirectory);
    if (treeIndex.isValid()) {
        m_treeView->setCurrentIndex(treeIndex);
        m_treeView->scrollTo(treeIndex);
    }

    // 默认行为只加载当前层文件，避免用户直接选中 D 盘时卡住。
    loadDirectoryRecords(m_currentDirectory, false, QStringLiteral("当前目录浏览"));
}

void FileManagerWidget::loadDirectoryRecords(const QString &path, bool recursive, const QString &summaryPrefix)
{
    const std::filesystem::path directory = path.toStdWString();
    if (!std::filesystem::exists(directory)) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("目录不存在，请重新选择。"));
        return;
    }

    m_allRecords = m_analyzer->scanDirectory(directory, recursive);
    m_currentRecords = m_allRecords;
    populateTable();

    const QString detail = m_analyzer->summarizeDirectory(m_currentRecords);
    m_summaryLabel->setText(QStringLiteral("%1：%2").arg(summaryPrefix, detail));
}

void FileManagerWidget::populateTable()
{
    m_table->setRowCount(m_currentRecords.size());
    for (int row = 0; row < m_currentRecords.size(); ++row) {
        const auto &record = m_currentRecords[row];
        m_table->setItem(row, 0, new QTableWidgetItem(record.fileName));
        m_table->setItem(row, 1, new QTableWidgetItem(record.extension));
        m_table->setItem(row, 2, new QTableWidgetItem(record.detectedType));
        m_table->setItem(row, 3, new QTableWidgetItem(record.status));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(static_cast<qulonglong>(record.size))));
        m_table->setItem(row, 5, new QTableWidgetItem(record.lastModified.toString("yyyy-MM-dd HH:mm:ss")));
        m_table->setItem(row, 6, new QTableWidgetItem(record.hidden ? QStringLiteral("是") : QStringLiteral("否")));
        m_table->setItem(row, 7, new QTableWidgetItem(record.absolutePath));
    }
}
