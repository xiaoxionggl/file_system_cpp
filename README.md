# 文件管理软件课程设计

本项目基于 `C++17 std::filesystem` 和 `Qt Widgets` 开发，用于演示文件管理、文本处理、文件安全保护以及骚扰电话识别等功能。

## 主要模块

1. 文件管理页面
   - 目录树浏览
   - 当前目录扫描与深度分析
   - 文件真实格式识别
   - 后缀一致性判断
   - 按大小、按时间排序
   - 隐藏文件筛选
   - 文件重命名、删除
   - 双击打开文件
   - 调用系统默认程序打开文件
   - ZIP/RAR/自定义打包文件解包

2. 高级处理页面
   - ZIP / RAR 压缩
   - 自定义 `.fpk` 打包与解包
   - 文件加密与解密
   - PNG 图片隐写
   - TXT 转 PDF
   - CSV 转 HTML
   - CSV 转 Excel XML

3. 文本过滤页面
   - 不良信息过滤
   - 敏感词屏蔽
   - 字符串匹配与规则判断
   - 文本分词与词频统计
   - 文本相似度计算

4. 骚扰电话识别页面
   - 基于默认通话记录进行规则分析
   - 结合归属地、第三方骚扰号码库、高频短时来电等因素打分
   - 给出提醒或拦截建议

## 命令行功能

程序除了图形界面以外，还支持简单的命令行驱动方式。

### 1. 启动图形界面

```bash
FileSystemCourseDesign.exe
FileSystemCourseDesign.exe --gui
FileSystemCourseDesign.exe --gui D:/000大学学习/大二下/刘慧勇 软件设计/filesystem/demo_showcase
```

说明：
- 不带参数时，默认启动图形界面
- `--gui [目录]` 可以通过命令行指定软件打开后的初始目录

### 2. 命令行重命名文件

```bash
FileSystemCourseDesign.exe --rename D:/demo/a.txt b.txt
```

作用：
- 将 `a.txt` 重命名为 `b.txt`
- 新文件仍然保存在原目录下

### 3. 命令行删除文件

```bash
FileSystemCourseDesign.exe --delete D:/demo/b.txt
```

作用：
- 直接删除指定文件

### 4. 查看帮助

```bash
FileSystemCourseDesign.exe --help
```

## 编译方式

### 使用 CMake

```bash
cmake -S . -B build
cmake --build build
```

### 使用 Qt Creator

可以直接打开以下任意一个工程文件：

- `FileSystemCourseDesign.pro`
- `CMakeLists.txt`

## 说明

1. 代码中加入了必要的中文注释，便于课程设计答辩讲解。
2. 默认演示目录为项目下的 `demo_showcase`。
3. 如果命令行中没有配置好 `MSVC` 或 `MinGW` 编译器，建议直接在 Qt Creator 中选择可用的 Kit 进行构建。
