#include "TextFilterWidget.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSlider>
#include <QTextStream>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif
#include <QVBoxLayout>

#include <algorithm>
#include <set>
#include <vector>

#include "TextFilterEngine.h"

namespace
{
QString defaultDemoDirectory()
{
    const QString currentCandidate = QDir::current().filePath(QStringLiteral("demo_showcase"));
    if (QDir(currentCandidate).exists()) {
        return QDir(currentCandidate).absolutePath();
    }
    return QDir::currentPath();
}

// Jaccard 相似度：交集 / 并集，适合做一个简单的文本相似度演示。
double jaccardSimilarity(const QString &leftText, const QString &rightText)
{
    const auto splitText = [](const QString &text) {
        std::set<QString> tokens;
        for (const auto &token : text.split(QRegularExpression("\\W+"), Qt::SkipEmptyParts)) {
            tokens.insert(token.toLower());
        }
        return tokens;
    };

    const auto leftTokens = splitText(leftText);
    const auto rightTokens = splitText(rightText);
    if (leftTokens.empty() && rightTokens.empty()) {
        return 1.0;
    }

    std::vector<QString> intersection;
    std::set_intersection(leftTokens.begin(), leftTokens.end(),
                          rightTokens.begin(), rightTokens.end(),
                          std::back_inserter(intersection));

    std::vector<QString> unionSet;
    std::set_union(leftTokens.begin(), leftTokens.end(),
                   rightTokens.begin(), rightTokens.end(),
                   std::back_inserter(unionSet));

    return unionSet.empty() ? 0.0 : static_cast<double>(intersection.size()) / unionSet.size();
}
} // namespace

TextFilterWidget::TextFilterWidget(QWidget *parent)
    : QWidget(parent), m_engine(new TextFilterEngine())
{
    setupUi();
}

TextFilterWidget::~TextFilterWidget()
{
    delete m_engine;
}

void TextFilterWidget::setupUi()
{
    // 左侧输入原文，中间显示过滤结果，右侧展示敏感词样本库。
    auto *mainLayout = new QVBoxLayout(this);
    auto *topLayout = new QHBoxLayout();
    auto *compareLayout = new QHBoxLayout();
    auto *buttonLayout = new QHBoxLayout();

    m_inputEdit = new QPlainTextEdit(this);
    m_inputEdit->setPlaceholderText(QStringLiteral("请输入或导入待检测文本"));

    m_outputEdit = new QPlainTextEdit(this);
    m_outputEdit->setReadOnly(true);
    m_outputEdit->setPlaceholderText(QStringLiteral("这里显示过滤后的结果文本"));

    m_compareEdit = new QPlainTextEdit(this);
    m_compareEdit->setPlaceholderText(QStringLiteral("请输入第二段文本，用于相似度比对"));

    m_wordList = new QListWidget(this);
    m_wordList->addItems(m_engine->sampleLibrary());

    m_tokenList = new QListWidget(this);

    m_thresholdSlider = new QSlider(Qt::Horizontal, this);
    m_thresholdSlider->setRange(1, 50);
    m_thresholdSlider->setValue(15);

    auto *loadButton = new QPushButton(QStringLiteral("导入文本文件"), this);
    auto *analyzeButton = new QPushButton(QStringLiteral("执行过滤"), this);
    auto *compareButton = new QPushButton(QStringLiteral("计算相似度"), this);

    m_resultLabel = new QLabel(QStringLiteral("过滤结果将在这里显示。"), this);
    m_resultLabel->setWordWrap(true);

    m_similarityLabel = new QLabel(QStringLiteral("当前相似度：未计算"), this);

    auto *rightPanel = new QVBoxLayout();
    rightPanel->addWidget(new QLabel(QStringLiteral("敏感词样本库："), this));
    rightPanel->addWidget(m_wordList);
    rightPanel->addWidget(new QLabel(QStringLiteral("分词与词频结果："), this));
    rightPanel->addWidget(m_tokenList);

    topLayout->addWidget(m_inputEdit, 2);
    topLayout->addWidget(m_outputEdit, 2);
    topLayout->addLayout(rightPanel, 1);

    compareLayout->addWidget(new QLabel(QStringLiteral("相似文本比对："), this));
    compareLayout->addWidget(m_compareEdit);

    buttonLayout->addWidget(loadButton);
    buttonLayout->addWidget(analyzeButton);
    buttonLayout->addWidget(compareButton);
    buttonLayout->addWidget(new QLabel(QStringLiteral("过滤阈值(%):"), this));
    buttonLayout->addWidget(m_thresholdSlider);

    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(compareLayout);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_resultLabel);
    mainLayout->addWidget(m_similarityLabel);

    connect(loadButton, &QPushButton::clicked, this, &TextFilterWidget::loadTextFile);
    connect(analyzeButton, &QPushButton::clicked, this, &TextFilterWidget::analyzeText);
    connect(compareButton, &QPushButton::clicked, this, &TextFilterWidget::compareTexts);
}

void TextFilterWidget::analyzeText()
{
    const QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入待检测文本。"));
        return;
    }

    // 滑块值是百分比，这里转成 0~1 的阈值。
    const double threshold = m_thresholdSlider->value() / 100.0;
    const TextFilterResult result = m_engine->analyzeText(text, threshold);

    m_outputEdit->setPlainText(result.maskedText);
    m_tokenList->clear();
    m_tokenList->addItems(result.tokenFrequencies);
    m_resultLabel->setText(QStringLiteral("命中词数：%1；匹配词：%2；匹配概率：%3；处理建议：%4")
                               .arg(result.matchCount)
                               .arg(result.matchedWords.join(QStringLiteral("、")))
                               .arg(result.matchProbability, 0, 'f', 2)
                               .arg(result.shouldFilter ? QStringLiteral("建议过滤/拦截") : QStringLiteral("可正常通过")));
}

void TextFilterWidget::loadTextFile()
{
    const QString filePath = QFileDialog::getOpenFileName(this, QStringLiteral("选择文本文件"), defaultDemoDirectory(), QStringLiteral("文本文件 (*.txt *.log *.csv);;所有文件 (*)"));
    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("文件打开失败。"));
        return;
    }

    QTextStream input(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    input.setEncoding(QStringConverter::Utf8);
#else
    input.setCodec("UTF-8");
#endif
    m_inputEdit->setPlainText(input.readAll());
}

void TextFilterWidget::compareTexts()
{
    const QString leftText = m_inputEdit->toPlainText().trimmed();
    const QString rightText = m_compareEdit->toPlainText().trimmed();
    // 用输入框文本和对比框文本计算相似度。
    const double similarity = jaccardSimilarity(leftText, rightText);
    m_similarityLabel->setText(QStringLiteral("当前相似度：%1%").arg(similarity * 100.0, 0, 'f', 2));
}
