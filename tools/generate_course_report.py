# -*- coding: utf-8 -*-
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.shared import Cm, Pt


def set_run_font(run, name="宋体", size=12, bold=False):
    run.font.name = name
    run._element.rPr.rFonts.set(qn("w:eastAsia"), name)
    run.font.size = Pt(size)
    run.bold = bold


def add_body_paragraph(doc, text, first_line=True, bold=False):
    p = doc.add_paragraph()
    if first_line:
        p.paragraph_format.first_line_indent = Cm(0.74)
    run = p.add_run(text)
    set_run_font(run, "宋体", 12, bold)
    return p


def add_code_line(doc, text):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.8)
    run = p.add_run(text)
    set_run_font(run, "Consolas", 10.5)
    return p


def main():
    base = Path(__file__).resolve().parents[1]
    out_path = base / "课程设计报告_生成版.docx"

    doc = Document()
    section = doc.sections[0]
    section.top_margin = Cm(2.54)
    section.bottom_margin = Cm(2.54)
    section.left_margin = Cm(3.0)
    section.right_margin = Cm(2.5)

    normal = doc.styles["Normal"]
    normal.font.name = "宋体"
    normal._element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
    normal.font.size = Pt(12)

    for style_name in ["Title", "Heading 1", "Heading 2", "Heading 3"]:
        style = doc.styles[style_name]
        style._element.rPr.rFonts.set(qn("w:eastAsia"), "黑体")

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run("北京信息科技大学 计算机学院")
    set_run_font(r, "黑体", 18, True)

    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run("《软件设计与方法》课程设计报告")
    set_run_font(r, "黑体", 22, True)

    cover_lines = [
        "",
        "题目：基于 C++17 std::filesystem 与 Qt 的文件管理软件设计与实现",
        "小组成员：________________",
        "学号：________________",
        "班级：________________",
        "指导教师：________________",
        "完成时间：2026 年 3 月",
    ]
    for line in cover_lines:
        p = doc.add_paragraph()
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        r = p.add_run(line)
        set_run_font(r, "宋体", 14)

    doc.add_page_break()

    doc.add_paragraph("一、组内实现的主要功能及简单说明", style="Heading 1")
    for text in [
        "本项目基于 C++17 std::filesystem 和 Qt Widgets 开发，实现了一个面向课程设计演示的文件管理软件。整个系统围绕文件属性处理、目录管理、文件内容处理和多文件批量操作展开，最终形成了文件管理、高级处理、文本过滤、骚扰电话识别四个主要模块。",
        "本组已完成的主要功能包括：文件真实格式识别、文件夹与路径管理、单文件与文件集合打包、ZIP/RAR 压缩与解压、自定义打包格式 .fpk、文件加密与解密、文件属性修改（隐藏/只读）、文件重命名与删除、双击打开与调用外部软件打开、文本分词、敏感词过滤、文本规范化、文本相似度比较、PNG 图片隐写、TXT 转 PDF、CSV 转 HTML、CSV 转 Excel XML，以及基于规则模型的骚扰电话识别与拦截模拟。",
        "为了便于演示，系统还专门准备了 demo_showcase 测试目录，程序启动后默认进入该目录，各个功能都可以直接找到对应演示文件。",
    ]:
        add_body_paragraph(doc, text)

    doc.add_paragraph("二、关键功能界面截图", style="Heading 1")
    for text in [
        "本节建议插入 5 到 8 张界面截图，按照主界面总览、文件管理、高级处理、文本过滤、骚扰电话识别的顺序排列。每张截图下方建议补一行功能说明。",
        "建议截图内容如下：",
        "1. 主界面总览图：展示四个标签页。",
        "2. 文件管理界面图：展示目录树、文件列表、真实格式识别结果和属性修改按钮。",
        "3. 高级处理界面图：展示 ZIP/RAR、自定义打包、加密、隐写和格式转换区域。",
        "4. 文本过滤界面图：展示敏感词样本库、过滤结果、分词与词频统计、相似度比较。",
        "5. 骚扰电话识别界面图：展示默认通话记录表和风险分析结果。",
        "6. 如果条件允许，建议再补充一张 .fpk 自定义打包后的文件截图和一张解包后的目录截图。",
    ]:
        add_body_paragraph(doc, text)

    doc.add_paragraph("三、项目设计", style="Heading 1")
    for text in [
        "本项目采用界面层与功能层分离的设计思路。界面层负责接收用户操作并展示结果，功能层负责算法实现和底层文件处理。这样做可以降低模块耦合度，便于组员分工合作，也便于后期维护和扩展。",
        "系统主要由以下模块构成：",
        "1. MainWindow：负责主窗口和四个标签页的组织。",
        "2. FileManagerWidget：负责文件浏览、路径切换、排序、属性修改、解压、重命名、删除、双击打开和外部打开。",
        "3. AdvancedToolsWidget：负责 ZIP/RAR、自定义打包、加密、隐写和格式转换。",
        "4. FileAnalyzer：负责文件扫描、真实格式识别、文本/二进制判断和属性整理。",
        "5. FileToolkit：负责压缩、解压、自定义打包、加密、隐写、格式转换和文件属性修改等底层工具函数。",
        "6. TextFilterWidget / TextFilterEngine：负责文本过滤、敏感词匹配、文本规范化、分词、词频统计和文本相似度分析。",
        "7. SpamCallWidget / SpamCallAnalyzer：负责骚扰电话默认记录加载与风险分析。",
        "项目开发中主要使用的技术包括：C++17 std::filesystem、Qt Widgets、QFileSystemModel、QProcess、QImage、QTextDocument、QPrinter、QCryptographicHash 等。",
    ]:
        add_body_paragraph(doc, text)

    doc.add_paragraph("四、重点、难点设计与实现（含有关键代码）", style="Heading 1")

    sections = [
        (
            "4.1 文件真实格式识别的设计与实现",
            [
                "这个功能最开始并不是现在这样完整。最初我曾想直接通过扩展名判断文件类型，但在测试时发现，只要把 PNG 图片改名成 .txt，系统就会把它当成 txt 显示，而文件真实内容并没有改变。也就是说，只看后缀名会被伪装文件骗过。",
                "因此后续我把思路改成“扩展名 + 文件头魔数 + 文本编码判断”的组合方案。程序会先在 FileAnalyzer::scanDirectory() 中扫描目录，然后在 buildRecord() 中整理文件信息，在 detectRealType() 中读取文件头前 512 个字节。对于 PNG、JPG、GIF、PDF、ZIP、RAR、MP3、MP4 等典型二进制文件，优先用文件头魔数判断；如果没有命中典型魔数，再继续调用 detectTextEncoding() 判断是否属于文本文件。",
                "开发过程中遇到的主要问题是：只根据 0 字节判断文本或二进制会产生误判。比如 UTF-16 文本中往往包含很多 0，而某些二进制文件前几个字节里又未必出现 0。为了解决这个问题，我增加了 BOM 判断、UTF-8 合法性校验、可打印字符比例和控制字符比例分析，从而提高识别稳定性。",
                "为了让结果便于演示，我还专门设计了 judgeConsistency()，把结果分成“后缀与真实格式一致”“后缀与真实格式不一致”“无法识别”等几类，这样老师在界面上能一眼看到伪装文件。",
            ],
            [
                "关键代码位置：src/FileAnalyzer.cpp:96  detectTextEncoding(...)",
                "关键代码位置：src/FileAnalyzer.cpp:151 scanDirectory(...)",
                "关键代码位置：src/FileAnalyzer.cpp:204 buildRecord(...)",
                "关键代码位置：src/FileAnalyzer.cpp:223 detectRealType(...)",
                "关键代码位置：src/FileAnalyzer.cpp:266 judgeConsistency(...)",
            ],
        ),
        (
            "4.2 文件夹与路径管理、基于目录信息的文件管理",
            [
                "文件管理页一开始的版本其实很简单：用户选中目录后，程序直接递归扫描所有文件。这个版本在小目录中可以运行，但一旦直接选择 D 盘，程序会明显卡住，不适合作为课程设计演示系统。",
                "后来我把界面重构成资源管理器式结构：左侧目录树使用 QFileSystemModel + QTreeView，右侧文件列表使用 QTableWidget。这样平时浏览目录时只加载当前层文件，不会一开始就递归全盘；只有用户主动点击“深度分析当前目录”时才递归扫描。这个改动既满足了“文件夹与路径管理”的要求，也解决了演示卡顿问题。",
                "在目录信息管理方面，我进一步加入了按大小排序、按时间排序、隐藏文件筛选、完整路径显示、只读属性显示，以及文件重命名、删除、双击打开、调用系统默认程序打开等功能。这里的难点是属性修改必须真实生效，不能只改表格显示。特别是在 Windows 下，隐藏属性和只读属性需要调用系统 API 修改，因此我在 FileToolkit 中封装了 setHiddenAttribute() 和 setReadOnlyAttribute()，通过 SetFileAttributesW 保证修改真正生效。",
            ],
            [
                "关键代码位置：src/FileManagerWidget.cpp:63  setupUi(...)",
                "关键代码位置：src/FileManagerWidget.cpp:215 sortBySizeDescending(...)",
                "关键代码位置：src/FileManagerWidget.cpp:224 sortByModifiedTimeDescending(...)",
                "关键代码位置：src/FileManagerWidget.cpp:233 openSelectedFile(...)",
                "关键代码位置：src/FileManagerWidget.cpp:249 openFileFromDoubleClick(...)",
                "关键代码位置：src/FileManagerWidget.cpp:262 extractSelectedArchive(...)",
                "关键代码位置：src/FileManagerWidget.cpp:299 toggleHiddenSelectedFile(...)",
                "关键代码位置：src/FileManagerWidget.cpp:317 toggleReadOnlySelectedFile(...)",
                "关键代码位置：src/FileManagerWidget.cpp:335 renameSelectedFile(...)",
                "关键代码位置：src/FileManagerWidget.cpp:364 deleteSelectedFile(...)",
                "关键代码位置：src/FileToolkit.cpp:820 setHiddenAttribute(...)",
                "关键代码位置：src/FileToolkit.cpp:855 setReadOnlyAttribute(...)",
                "关键代码位置：src/FileToolkit.cpp:898 openWithDefaultApplication(...)",
                "关键代码位置：src/FileToolkit.cpp:910 renameFile(...)",
                "关键代码位置：src/FileToolkit.cpp:934 deleteFile(...)",
            ],
        ),
        (
            "4.3 文件与文件集合的打包处理、文件压缩与归档、自定义打包格式",
            [
                "根据课程要求，“打包”和“压缩”不能完全等同，所以这一部分我设计成了三层：ZIP、RAR 和自定义打包格式 .fpk。ZIP 和 RAR 对应常见压缩归档功能，而 .fpk 对应课程提高要求中的“自定义文件群打包格式”。",
                "ZIP 和解压部分主要调用 Windows 自带的 Compress-Archive 和 Expand-Archive。RAR 则通过外部 rar.exe / unrar.exe 实现。开发中遇到的问题是：不同电脑上不一定安装 WinRAR，所以我增加了程序探测逻辑。如果找不到 rar.exe 或 unrar.exe，软件不会直接崩溃，而是提示用户缺少外部工具。",
                "真正的重点是 .fpk 自定义打包格式。我没有简单把多个文件拼接在一起，而是先把文件集合展开为具体文件列表，然后对文件内容做密钥保护，再按 2^i 的规律进行非等长切片，最后把切片顺序打乱，并把每个块的原始偏移量、块大小和打乱后的索引写进包头。解包时，程序会先验证密钥签名是否匹配，匹配后再按元数据重组文件。",
                "开发这个功能时最关键的问题有两个。第一，如果只是切片和打乱顺序，别人仍可能通过分析部分数据恢复内容，所以我增加了密钥保护，不仅处理文件内容，也处理相对路径。第二，如何判断密钥对不对？我的做法是保存一个密钥签名，而不是把密钥明文写进包。解包时如果签名不匹配，就直接提示密钥错误。默认密钥设置为 123，是为了现场演示方便，同时也保留了用户自定义密钥的能力。",
            ],
            [
                "关键代码位置：src/AdvancedToolsWidget.cpp:179 createZipArchive(...)",
                "关键代码位置：src/FileToolkit.cpp:126 expandInputFiles(...)",
                "关键代码位置：src/FileToolkit.cpp:148 createZipArchive(...)",
                "关键代码位置：src/FileToolkit.cpp:190 createRarArchive(...)",
                "关键代码位置：src/FileToolkit.cpp:235 createCustomPackage(...)",
                "关键代码位置：src/FileToolkit.cpp:331 extractArchive(...)",
                "关键代码位置：src/FileToolkit.cpp:58  passwordSignature(...)",
            ],
        ),
        (
            "4.4 文件加密与安全保护",
            [
                "文件加密部分采用“口令派生密钥流 + 异或”的方式。选择这种方案的原因是它实现清晰，便于解释，也很适合课程设计。用户输入口令后，程序会根据口令生成足够长的伪随机密钥流，然后对文件逐字节异或，生成加密文件；解密时再输入相同口令，执行同样的变换，就可以恢复原文件。",
                "开发时遇到的主要问题是：文件长度通常远大于用户口令长度，如果直接循环使用口令，会形成明显的重复规律，安全性较差。因此我没有直接重复口令，而是用“口令 + 递增编号”不断生成 SHA-256 哈希块，再把这些哈希块拼接成密钥流，从而覆盖整个文件长度。这既解决了密钥长度不足的问题，也让程序逻辑更完整。",
            ],
            [
                "关键代码位置：src/FileToolkit.cpp:40  transformBytes(...)",
                "关键代码位置：src/FileToolkit.cpp:489 encryptFile(...)",
                "关键代码位置：src/FileToolkit.cpp:518 decryptFile(...)",
            ],
        ),
        (
            "4.5 文件内容过滤、文本分词与相似度比较",
            [
                "文本处理模块是本项目中文件内容处理最集中的部分。我把它拆成了 TextFilterWidget 和 TextFilterEngine 两层：前者负责界面交互和结果展示，后者负责敏感词分析、分词和相似度计算。这样可以让界面逻辑和算法逻辑分开，代码更清晰。",
                "敏感词过滤部分采用的是“不良文本标本库 + 阈值判断”的思路。程序先建立一个敏感词样本库，再对输入文本进行规范化处理，例如统一换行符，然后统计命中的敏感词数量和匹配概率。如果命中较多或者匹配概率超过阈值，就给出“建议过滤/拦截”的结果，并把敏感词替换成同长度星号。",
                "文本分词是这一部分的难点。如果直接使用成熟中文分词库，虽然效果可能更强，但会增加额外依赖，不利于课程设计环境部署。因此我采用了“内置词典 + 最大正向匹配”的轻量实现。对英文和数字，按连续串切分；对中文，优先匹配词典中的较长词；匹配不到时就退化为单字切分。这样既能体现分词思想，也便于自己讲清楚实现过程。",
                "文本相似度部分采用 Jaccard 相似度，原理是词集合交集与并集之比。选择这种方法的原因是公式简单、实现直接、结果也直观，适合作为课程设计中的“文本比对与相似度判别”功能。",
            ],
            [
                "关键代码位置：src/TextFilterEngine.cpp:44  analyzeText(...)",
                "关键代码位置：src/TextFilterEngine.cpp:91  applyMask(...)",
                "关键代码位置：src/TextFilterEngine.cpp:101 tokenize(...)",
                "关键代码位置：src/TextFilterWidget.cpp:145 analyzeText()",
                "关键代码位置：src/TextFilterWidget.cpp:189 compareTexts()",
                "关键代码位置：src/TextFilterWidget.cpp:38  jaccardSimilarity(...)",
            ],
        ),
        (
            "4.6 数据隐藏、文件格式转换与映射",
            [
                "数据隐藏功能采用 PNG 图片最低有效位隐写。程序先把待隐藏文本转换成 UTF-8 字节流，再拆成二进制位，依次写入像素 RGB 通道的最低位。提取时再按反方向读取这些最低位，恢复原始文本。",
                "开发这个功能时遇到的核心问题是图片容量有限。如果文本太长，超过图片可承载的位数，写入后会出现数据不完整的问题。为了解决这个问题，我在嵌入前先计算图片容量，如果容量不足，就提前提示用户，这样不会出现“操作看似成功，提取却失败”的问题。",
                "文件格式转换部分选择了课程设计中比较典型且便于演示的三类：TXT 转 PDF、CSV 转 HTML、CSV 转 Excel XML。TXT 转 PDF 使用 QTextDocument 和 QPrinter 输出 PDF；CSV 转 HTML 是把表格数据转成 HTML 表格；CSV 转 Excel XML 则构造 Excel 可识别的 XML 文档。这样做既能体现“格式映射”思想，又不需要引入太复杂的第三方组件。",
            ],
            [
                "关键代码位置：src/FileToolkit.cpp:547 embedTextInImage(...)",
                "关键代码位置：src/FileToolkit.cpp:612 extractTextFromImage(...)",
                "关键代码位置：src/FileToolkit.cpp:664 convertTxtToPdf(...)",
                "关键代码位置：src/FileToolkit.cpp:696 convertCsvToHtml(...)",
                "关键代码位置：src/FileToolkit.cpp:760 convertCsvToExcelXml(...)",
            ],
        ),
        (
            "4.7 手机骚扰电话分析、识别与拦截功能模拟",
            [
                "骚扰电话识别模块的目标不是实现真实运营商系统，而是根据课程要求完成一个“规则模型驱动的模拟识别”。因此我先在 SpamCallAnalyzer 中构造了一批默认通话记录，记录内容包括电话号码、呼叫方、接收方、通话时间、通话时长、号码归属、是否命中骚扰电话库以及疑似营销类别等。",
                "分析时，程序先提取指定号码的一段时间内历史记录，再根据一组规则综合打分。例如：是否命中第三方骚扰库、短时间内来电次数是否过多、是否属于高频重复来电、是否是短通话、是否出现在异常时段、是否属于营销/广告/中介类别、归属地是否异常等。最后根据得分划分低风险、中风险和高风险，并给出“建议提醒”或“建议拦截”的结果。",
                "这里的难点在于规则数量和可解释性之间的平衡。如果规则太少，结果会显得不真实；如果规则太复杂，答辩时又不容易讲清楚。最后我采用的是中等复杂度规则模型，让每条规则都能在界面上找到对应依据，既有分析味道，也便于老师理解。",
            ],
            [
                "关键代码位置：src/SpamCallAnalyzer.cpp:5  sampleRecords()",
                "关键代码位置：src/SpamCallAnalyzer.cpp:32 analyze(...)",
                "关键代码位置：src/SpamCallWidget.cpp:69 loadSampleRecords()",
                "关键代码位置：src/SpamCallWidget.cpp:87 analyzeCurrentNumber()",
            ],
        ),
    ]

    for title, paragraphs, codes in sections:
        doc.add_paragraph(title, style="Heading 2")
        for text in paragraphs:
            add_body_paragraph(doc, text)
        add_body_paragraph(doc, "关键代码位置如下：", bold=True)
        for code in codes:
            add_code_line(doc, code)

    doc.add_paragraph("五、项目总结", style="Heading 1")
    for text in [
        "通过本次课程设计，我对文件管理软件从需求拆解、功能设计到底层实现和界面演示的完整开发过程有了更深入的认识。与单纯课堂实验相比，这次项目更接近一个小型软件系统：不仅要让功能跑起来，还要让界面操作顺手、代码结构清晰、讲解过程自然。",
        "整个开发过程中，我最大的收获主要有三点。第一，学会了把复杂需求拆解成多个子模块，再逐个实现并整合。第二，学会了在“功能实现”和“演示效果”之间做平衡，例如把最初容易卡顿的目录扫描方式重构成资源管理器式界面。第三，学会了在写代码的同时思考“老师会怎么问”，因此在很多地方我刻意选择了便于自己解释、也便于组员理解的实现方案。",
        "当然，本项目仍然有改进空间。例如：文件格式解析目前以基础识别为主，未来可以继续增加更多专业格式的深入解析；加密与自定义打包目前属于课程设计级方案，若面向真实应用还可以继续增强安全性；文本分词和骚扰电话识别当前采用的是轻量规则模型，后续也可以引入更复杂的算法。总体而言，本项目已经较完整地覆盖了课程设计要求，并且具有较好的演示效果。",
    ]:
        add_body_paragraph(doc, text)

    doc.add_paragraph("六、附件（PPT、完整源码、参考文献）", style="Heading 1")
    for text in [
        "1. PPT：课程设计答辩演示文稿。",
        "2. 完整源码：GitHub 仓库地址为 https://github.com/xiaoxionggl/file_system_cpp 。",
        "3. 参考文献：",
        "（1）C++17 std::filesystem 官方文档；",
        "（2）Qt 官方文档；",
        "（3）课程讲义《文件管理软件》；",
        "（4）Windows 文件属性、压缩命令与系统调用相关资料。",
    ]:
        add_body_paragraph(doc, text)

    doc.save(out_path)
    print(out_path)


if __name__ == "__main__":
    main()
