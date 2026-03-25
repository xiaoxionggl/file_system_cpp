#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QTextStream>

#include "FileToolkit.h"
#include "MainWindow.h"

namespace
{
QStringList buildArguments(int argc, char *argv[])
{
    QStringList arguments;
    for (int i = 0; i < argc; ++i) {
        arguments.push_back(QString::fromLocal8Bit(argv[i]));
    }
    return arguments;
}

void printUsage()
{
    QTextStream out(stdout);
    out << "文件管理软件命令行模式用法:\n";
    out << "  FileSystemCourseDesign.exe\n";
    out << "  FileSystemCourseDesign.exe --gui [启动目录]\n";
    out << "  FileSystemCourseDesign.exe --rename <文件路径> <新文件名>\n";
    out << "  FileSystemCourseDesign.exe --delete <文件路径>\n";
    out << "  FileSystemCourseDesign.exe --help\n";
    out << "不带参数时默认启动图形界面。\n";
}

bool handleCommandLine(const QStringList &arguments, QString &startupDirectory)
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    if (arguments.size() <= 1) {
        return false;
    }

    const QString command = arguments[1].trimmed();
    QString message;

    if (command == QStringLiteral("--help") || command == QStringLiteral("-h")) {
        printUsage();
        return true;
    }

    if (command == QStringLiteral("--gui") || command == QStringLiteral("--open-gui")) {
        if (arguments.size() >= 3) {
            startupDirectory = arguments[2].trimmed();
        }
        return false;
    }

    if (command == QStringLiteral("--rename")) {
        if (arguments.size() < 4) {
            err << "参数不足：重命名操作需要提供原文件路径和新文件名。\n";
            printUsage();
            return true;
        }

        const QString sourcePath = arguments[2].trimmed();
        const QString newFileName = arguments[3].trimmed();
        if (FileToolkit::renameFile(sourcePath, newFileName, message)) {
            out << "重命名成功：" << QFileInfo(sourcePath).fileName() << " -> " << newFileName << "\n";
        } else {
            err << "重命名失败：" << message << "\n";
        }
        return true;
    }

    if (command == QStringLiteral("--delete")) {
        if (arguments.size() < 3) {
            err << "参数不足：删除操作需要提供文件路径。\n";
            printUsage();
            return true;
        }

        const QString sourcePath = arguments[2].trimmed();
        if (FileToolkit::deleteFile(sourcePath, message)) {
            out << "删除成功：" << sourcePath << "\n";
        } else {
            err << "删除失败：" << message << "\n";
        }
        return true;
    }

    err << "无法识别的命令：" << command << "\n";
    printUsage();
    return true;
}
} // namespace

int main(int argc, char *argv[])
{
    const QStringList arguments = buildArguments(argc, argv);
    QString startupDirectory;

    if (arguments.size() > 1) {
        const QString command = arguments[1].trimmed();
        if (command != QStringLiteral("--gui") && command != QStringLiteral("--open-gui")) {
            QCoreApplication cliApp(argc, argv);
            if (handleCommandLine(arguments, startupDirectory)) {
                return 0;
            }
        }
    }

    QApplication app(argc, argv);
    if (!startupDirectory.isEmpty()) {
        app.setProperty("startupDirectory", startupDirectory);
    }

    MainWindow window;
    window.show();
    return app.exec();
}
