#pragma once

#include <QString>
#include <QStringList>

struct TextFilterResult
{
    // 原始文本
    QString originalText;
    // 规范化后的文本，例如统一换行符
    QString normalizedText;
    // 屏蔽敏感词后的文本
    QString maskedText;
    // 命中的敏感词列表
    QStringList matchedWords;
    // 分词结果
    QStringList tokens;
    // 词频统计摘要
    QStringList tokenFrequencies;
    // 命中数量
    int matchCount = 0;
    // 粗略匹配概率，用于是否过滤的判断
    double matchProbability = 0.0;
    // 是否建议过滤
    bool shouldFilter = false;
};

class TextFilterEngine
{
public:
    TextFilterEngine();

    // 对输入文本做敏感词分析
    TextFilterResult analyzeText(const QString &text, double threshold) const;
    // 返回内置的不良词样例库
    QStringList sampleLibrary() const;

private:
    // 统一文本格式，便于后续匹配
    QString normalizeLineEndings(const QString &text) const;
    // 把命中的词替换成 *
    QString applyMask(const QString &text, const QStringList &matchedWords) const;
    // 对文本执行一个简单的最大正向匹配分词
    QStringList tokenize(const QString &text) const;

    QStringList m_badWords;
    QStringList m_dictionary;
};
