#pragma once

#include <QModelIndex>
#include <QWidget>
#include <QVector>

#include "FileAnalyzer.h"

class QCheckBox;
class QFileSystemModel;
class QLabel;
class QLineEdit;
class QTableWidget;
class QTreeView;

class FileManagerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FileManagerWidget(QWidget *parent = nullptr);
    ~FileManagerWidget() override;

private slots:
    // 通过对话框快速跳转到指定目录
    void chooseDirectory();
    // 当用户在左侧目录树中点击某个文件夹时，刷新右侧文件列表
    void handleDirectorySelected(const QModelIndex &index);
    // 只分析当前选中文件夹，不递归进入子目录
    void refreshCurrentDirectory();
    // 对当前目录执行递归分析，保留课程设计里的“扫描子文件夹”能力
    void deepAnalyzeCurrentDirectory();
    // 按文件大小从大到小排序
    void sortBySizeDescending();
    // 按最后修改时间从新到旧排序
    void sortByModifiedTimeDescending();
    // 只显示隐藏文件
    void showOnlyHiddenFiles();
    // 恢复到当前目录的原始浏览结果
    void resetView();

private:
    void setupUi();
    void setCurrentDirectory(const QString &path);
    void loadDirectoryRecords(const QString &path, bool recursive, const QString &summaryPrefix);
    void populateTable();

    QLineEdit *m_pathEdit = nullptr;
    QCheckBox *m_recursiveCheck = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QTreeView *m_treeView = nullptr;
    QTableWidget *m_table = nullptr;
    QFileSystemModel *m_dirModel = nullptr;
    FileAnalyzer *m_analyzer = nullptr;
    QString m_currentDirectory;
    QVector<FileRecord> m_allRecords;
    QVector<FileRecord> m_currentRecords;
};
