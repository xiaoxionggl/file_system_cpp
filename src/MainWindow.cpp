#include "MainWindow.h"

#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "AdvancedToolsWidget.h"
#include "FileManagerWidget.h"
#include "SpamCallWidget.h"
#include "TextFilterWidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("基于 C++17 filesystem 与 Qt 的文件管理软件"));
    resize(1280, 840);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *titleLabel = new QLabel(QStringLiteral("课程设计演示系统：文件管理 + 文本过滤 + 骚扰电话识别模拟"), this);
    auto *tabs = new QTabWidget(this);

    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; padding: 8px;");
    tabs->addTab(new FileManagerWidget(this), QStringLiteral("文件管理"));
    tabs->addTab(new AdvancedToolsWidget(this), QStringLiteral("高级处理"));
    tabs->addTab(new TextFilterWidget(this), QStringLiteral("文本过滤"));
    tabs->addTab(new SpamCallWidget(this), QStringLiteral("骚扰电话识别"));

    layout->addWidget(titleLabel);
    layout->addWidget(tabs);
    setCentralWidget(central);
}
