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
    // 调用系统默认软件打开选中文件
    void openSelectedFile();
    // 双击表格行时直接打开文件
    void openFileFromDoubleClick(int row, int column);
    // 解压选中的 ZIP/RAR 文件
    void extractSelectedArchive();
    // 修改选中文件的隐藏属性
    void toggleHiddenSelectedFile();
    // 修改选中文件的只读属性
    void toggleReadOnlySelectedFile();
    // 重命名选中文件
    void renameSelectedFile();
    // 删除选中文件
    void deleteSelectedFile();
    // 只显示隐藏文件
    void showOnlyHiddenFiles();
    // 恢复到当前目录的原始浏览结果
    void resetView();

private:
    void setupUi();
    void setCurrentDirectory(const QString &path);
    void loadDirectoryRecords(const QString &path, bool recursive, const QString &summaryPrefix);
    void populateTable();
    int currentSelectedRow() const;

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
