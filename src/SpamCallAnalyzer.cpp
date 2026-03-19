#include "SpamCallAnalyzer.h"

#include <algorithm>

QVector<CallRecord> SpamCallAnalyzer::sampleRecords() const
{
    return {
        {QStringLiteral("13800138000"), QStringLiteral("13800138000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-14 08:11:00", "yyyy-MM-dd HH:mm:ss"), 18, true, QStringLiteral("上海"), true, QStringLiteral("贷款营销")},
        {QStringLiteral("13800138000"), QStringLiteral("13800138000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-14 12:40:00", "yyyy-MM-dd HH:mm:ss"), 12, true, QStringLiteral("上海"), true, QStringLiteral("理财推广")},
        {QStringLiteral("13800138000"), QStringLiteral("13800138000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-15 09:03:00", "yyyy-MM-dd HH:mm:ss"), 9, true, QStringLiteral("上海"), true, QStringLiteral("保险推销")},
        {QStringLiteral("13800138000"), QStringLiteral("13800138000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-15 09:19:00", "yyyy-MM-dd HH:mm:ss"), 11, true, QStringLiteral("上海"), true, QStringLiteral("营销回拨")},

        {QStringLiteral("17688889999"), QStringLiteral("17688889999"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-17 21:46:00", "yyyy-MM-dd HH:mm:ss"), 33, true, QStringLiteral("未知"), false, QStringLiteral("未知营销")},
        {QStringLiteral("17688889999"), QStringLiteral("17688889999"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 07:12:00", "yyyy-MM-dd HH:mm:ss"), 26, true, QStringLiteral("未知"), false, QStringLiteral("广告推销")},
        {QStringLiteral("17688889999"), QStringLiteral("17688889999"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 07:28:00", "yyyy-MM-dd HH:mm:ss"), 8, true, QStringLiteral("未知"), false, QStringLiteral("课程销售")},

        {QStringLiteral("02112345678"), QStringLiteral("02112345678"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 11:15:00", "yyyy-MM-dd HH:mm:ss"), 6, true, QStringLiteral("上海"), false, QStringLiteral("房产中介")},
        {QStringLiteral("02112345678"), QStringLiteral("02112345678"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 11:32:00", "yyyy-MM-dd HH:mm:ss"), 5, true, QStringLiteral("上海"), false, QStringLiteral("房产中介")},
        {QStringLiteral("02112345678"), QStringLiteral("02112345678"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 11:41:00", "yyyy-MM-dd HH:mm:ss"), 7, true, QStringLiteral("上海"), false, QStringLiteral("房产中介")},

        {QStringLiteral("10086"), QStringLiteral("10086"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 10:00:00", "yyyy-MM-dd HH:mm:ss"), 95, true, QStringLiteral("中国移动"), false, QStringLiteral("运营商客服")},
        {QStringLiteral("95588"), QStringLiteral("95588"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-18 15:12:00", "yyyy-MM-dd HH:mm:ss"), 123, true, QStringLiteral("工商银行"), false, QStringLiteral("银行客服")},
        {QStringLiteral("18166667777"), QStringLiteral("13911112222"), QStringLiteral("18166667777"), QDateTime::fromString("2026-03-18 16:15:00", "yyyy-MM-dd HH:mm:ss"), 180, false, QStringLiteral("杭州"), false, QStringLiteral("快递回拨")},

        {QStringLiteral("4008899000"), QStringLiteral("4008899000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-16 13:05:00", "yyyy-MM-dd HH:mm:ss"), 14, true, QStringLiteral("北京"), false, QStringLiteral("信用卡分期")},
        {QStringLiteral("4008899000"), QStringLiteral("4008899000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-16 13:26:00", "yyyy-MM-dd HH:mm:ss"), 13, true, QStringLiteral("北京"), false, QStringLiteral("信用卡分期")},
        {QStringLiteral("4008899000"), QStringLiteral("4008899000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-16 13:43:00", "yyyy-MM-dd HH:mm:ss"), 15, true, QStringLiteral("北京"), false, QStringLiteral("信用卡分期")},
        {QStringLiteral("4008899000"), QStringLiteral("4008899000"), QStringLiteral("13911112222"), QDateTime::fromString("2026-03-16 14:05:00", "yyyy-MM-dd HH:mm:ss"), 12, true, QStringLiteral("北京"), false, QStringLiteral("信用卡分期")}
    };
}

SpamAnalysisResult SpamCallAnalyzer::analyze(const QString &phoneNumber, const QVector<CallRecord> &records) const
{
    SpamAnalysisResult result;
    result.phoneNumber = phoneNumber;

    QVector<CallRecord> targetRecords;
    for (const auto &record : records) {
        if (record.phoneNumber == phoneNumber) {
            targetRecords.push_back(record);
        }
    }

    if (targetRecords.isEmpty()) {
        result.riskLevel = QStringLiteral("低风险");
        result.reasons << QStringLiteral("暂无历史记录，默认按低风险处理");
        return result;
    }

    std::sort(targetRecords.begin(), targetRecords.end(), [](const CallRecord &left, const CallRecord &right) {
        return left.callTime < right.callTime;
    });

    int shortCallCount = 0;
    int denseCallCount = 0;
    int nightCallCount = 0;
    int incomingCount = 0;
    bool knownSpam = false;
    bool unknownLocation = false;
    bool marketingCategory = false;

    for (const auto &record : targetRecords) {
        if (record.durationSeconds <= 20) {
            ++shortCallCount;
        }
        if (record.incoming) {
            ++incomingCount;
        }
        if (record.inKnownSpamDatabase) {
            knownSpam = true;
        }
        if (record.location == QStringLiteral("未知")) {
            unknownLocation = true;
        }
        if (record.callTime.time().hour() < 8 || record.callTime.time().hour() >= 22) {
            ++nightCallCount;
        }
        if (record.suspectedCategory.contains(QStringLiteral("营销")) ||
            record.suspectedCategory.contains(QStringLiteral("推广")) ||
            record.suspectedCategory.contains(QStringLiteral("分期")) ||
            record.suspectedCategory.contains(QStringLiteral("中介"))) {
            marketingCategory = true;
        }
    }

    for (int i = 1; i < targetRecords.size(); ++i) {
        if (targetRecords[i - 1].callTime.secsTo(targetRecords[i].callTime) <= 1800) {
            ++denseCallCount;
        }
    }

    // 规则策略模型：结合骚扰库、频次、时段、时长和疑似类别综合评分。
    if (knownSpam) {
        result.score += 55;
        result.reasons << QStringLiteral("号码命中第三方骚扰电话库");
    }
    if (targetRecords.size() >= 4) {
        result.score += 15;
        result.reasons << QStringLiteral("短期内来电次数较多，存在批量营销特征");
    }
    if (shortCallCount >= 3) {
        result.score += 15;
        result.reasons << QStringLiteral("短时通话次数多，符合骚扰电话常见行为");
    }
    if (denseCallCount >= 2) {
        result.score += 15;
        result.reasons << QStringLiteral("半小时内多次重复来电，属于高频呼叫");
    }
    if (nightCallCount >= 1) {
        result.score += 10;
        result.reasons << QStringLiteral("存在异常时段来电，需重点提醒");
    }
    if (incomingCount == targetRecords.size() && targetRecords.size() >= 2) {
        result.score += 8;
        result.reasons << QStringLiteral("该号码以主动呼入为主，存在陌生营销倾向");
    }
    if (marketingCategory) {
        result.score += 12;
        result.reasons << QStringLiteral("疑似类别接近营销、广告或中介电话");
    }
    if (unknownLocation) {
        result.score += 8;
        result.reasons << QStringLiteral("号码归属地信息不明确");
    }

    if (result.score >= 70) {
        result.riskLevel = QStringLiteral("高风险");
        result.shouldWarn = true;
        result.shouldBlock = true;
    } else if (result.score >= 40) {
        result.riskLevel = QStringLiteral("中风险");
        result.shouldWarn = true;
    } else {
        result.riskLevel = QStringLiteral("低风险");
    }

    if (result.reasons.isEmpty()) {
        result.reasons << QStringLiteral("通话行为较正常，暂未发现明显骚扰特征");
    }

    return result;
}
