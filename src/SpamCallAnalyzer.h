#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

struct CallRecord
{
    // 本次分析中关注的外部号码
    QString phoneNumber;
    // 呼叫方号码
    QString callerNumber;
    // 接收方号码
    QString receiverNumber;
    // 通话发生时间
    QDateTime callTime;
    // 通话时长，单位秒
    int durationSeconds = 0;
    // true 表示该号码呼入用户，false 表示用户呼出
    bool incoming = true;
    // 号码归属地或来源说明
    QString location;
    // 是否命中第三方骚扰电话库
    bool inKnownSpamDatabase = false;
    // 根据通话内容或业务类型给出的疑似类别
    QString suspectedCategory;
};

struct SpamAnalysisResult
{
    // 被分析号码
    QString phoneNumber;
    // 风险得分
    int score = 0;
    // 风险等级
    QString riskLevel;
    // 评分理由
    QStringList reasons;
    // 是否建议拦截
    bool shouldBlock = false;
    // 是否建议至少弹出提醒
    bool shouldWarn = false;
};

class SpamCallAnalyzer
{
public:
    // 返回默认样例通话记录，便于演示规则分析。
    QVector<CallRecord> sampleRecords() const;
    // 对某个号码在一段时间内的通话行为进行风险分析。
    SpamAnalysisResult analyze(const QString &phoneNumber, const QVector<CallRecord> &records) const;
};
