#include "TextFilterEngine.h"

#include <QRegularExpression>

TextFilterEngine::TextFilterEngine()
    : m_badWords({
          QStringLiteral("赌博"),
          QStringLiteral("诈骗"),
          QStringLiteral("色情"),
          QStringLiteral("办证"),
          QStringLiteral("洗钱"),
          QStringLiteral("外挂"),
          QStringLiteral("代开发票"),
          QStringLiteral("低价出售考试答案")
      })
{
}

TextFilterResult TextFilterEngine::analyzeText(const QString &text, double threshold) const
{
    TextFilterResult result;
    result.originalText = text;
    result.normalizedText = normalizeLineEndings(text);

    // 简化版“标本库”匹配：遍历不良词词库，统计命中情况。
    for (const auto &word : m_badWords) {
        if (result.normalizedText.contains(word, Qt::CaseInsensitive)) {
            result.matchedWords.push_back(word);
        }
    }

    result.matchCount = result.matchedWords.size();
    // 这里把“命中词数量 / 词元总数”作为一个简单的概率指标。
    const int tokenCount = result.normalizedText.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts).size();
    const int denominator = qMax(tokenCount, 1);
    result.matchProbability = static_cast<double>(result.matchCount) / denominator;
    result.shouldFilter = result.matchProbability >= threshold || result.matchCount >= 2;
    result.maskedText = applyMask(result.normalizedText, result.matchedWords);
    return result;
}

QStringList TextFilterEngine::sampleLibrary() const
{
    return m_badWords;
}

QString TextFilterEngine::normalizeLineEndings(const QString &text) const
{
    QString normalized = text;
    // Windows 常见 \r\n，Linux/macOS 常见 \n，这里统一处理。
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');
    return normalized.trimmed();
}

QString TextFilterEngine::applyMask(const QString &text, const QStringList &matchedWords) const
{
    QString masked = text;
    // 把命中的敏感词替换成相同长度的星号。
    for (const auto &word : matchedWords) {
        masked.replace(word, QString(word.size(), '*'), Qt::CaseInsensitive);
    }
    return masked;
}
