#include "TextFilterEngine.h"

#include <QMap>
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
      }),
      m_dictionary({
          QStringLiteral("文件管理"),
          QStringLiteral("软件设计"),
          QStringLiteral("文本过滤"),
          QStringLiteral("骚扰电话"),
          QStringLiteral("文件夹"),
          QStringLiteral("子文件夹"),
          QStringLiteral("敏感信息"),
          QStringLiteral("内容过滤"),
          QStringLiteral("文件压缩"),
          QStringLiteral("格式转换"),
          QStringLiteral("数据隐藏"),
          QStringLiteral("广告电话"),
          QStringLiteral("营销电话"),
          QStringLiteral("电话识别"),
          QStringLiteral("目录排序"),
          QStringLiteral("字符串匹配"),
          QStringLiteral("正则表达式"),
          QStringLiteral("文本比对"),
          QStringLiteral("相似度"),
          QStringLiteral("加密"),
          QStringLiteral("解密")
      })
{
    m_dictionary.append(m_badWords);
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

    result.tokens = tokenize(result.normalizedText);

    QMap<QString, int> frequency;
    for (const auto &token : result.tokens) {
        ++frequency[token];
    }
    for (auto it = frequency.cbegin(); it != frequency.cend(); ++it) {
        result.tokenFrequencies << QStringLiteral("%1(%2)").arg(it.key()).arg(it.value());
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

QStringList TextFilterEngine::tokenize(const QString &text) const
{
    QStringList tokens;
    const QString normalized = text.simplified();
    int index = 0;

    while (index < normalized.size()) {
        const QChar current = normalized[index];

        if (current.isSpace()) {
            ++index;
            continue;
        }

        if (current.isLetterOrNumber() && current.unicode() < 128) {
            int start = index;
            while (index < normalized.size() && normalized[index].isLetterOrNumber() && normalized[index].unicode() < 128) {
                ++index;
            }
            tokens << normalized.mid(start, index - start).toLower();
            continue;
        }

        if (QStringLiteral("，。！？；：、“”‘’（）()【】[],.!?;:\"'").contains(current)) {
            ++index;
            continue;
        }

        QString bestMatch;
        const int maxLength = qMin(6, normalized.size() - index);
        for (int length = maxLength; length >= 2; --length) {
            const QString candidate = normalized.mid(index, length);
            if (m_dictionary.contains(candidate)) {
                bestMatch = candidate;
                break;
            }
        }

        if (!bestMatch.isEmpty()) {
            tokens << bestMatch;
            index += bestMatch.size();
        } else {
            tokens << normalized.mid(index, 1);
            ++index;
        }
    }

    return tokens;
}
