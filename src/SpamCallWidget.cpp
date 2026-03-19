#include "SpamCallWidget.h"

#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

SpamCallWidget::SpamCallWidget(QWidget *parent)
    : QWidget(parent), m_analyzer(new SpamCallAnalyzer())
{
    setupUi();
    loadSampleRecords();
}

SpamCallWidget::~SpamCallWidget()
{
    delete m_analyzer;
}

void SpamCallWidget::setupUi()
{
    // 上方输入号码，中间展示识别策略，底部表格展示样例通话记录。
    auto *mainLayout = new QVBoxLayout(this);
    auto *inputLayout = new QHBoxLayout();

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setPlaceholderText(QStringLiteral("输入电话号码，例如 13800138000 或 4008899000"));
    auto *analyzeButton = new QPushButton(QStringLiteral("分析号码"), this);

    auto *strategyLabel = new QLabel(
        QStringLiteral("识别策略模型：结合第三方骚扰库、短时间高频来电、短通话时长、异常时段、归属地异常、疑似营销类别等因素进行综合评分。高风险建议拦截，中风险建议提醒。"),
        this);
    strategyLabel->setWordWrap(true);

    m_resultLabel = new QLabel(QStringLiteral("默认已载入多组通话记录，可直接输入号码进行骚扰电话分析、识别与拦截模拟。"), this);
    m_resultLabel->setWordWrap(true);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({
        QStringLiteral("分析号码"),
        QStringLiteral("呼叫方"),
        QStringLiteral("接收方"),
        QStringLiteral("通话时间"),
        QStringLiteral("时长(秒)"),
        QStringLiteral("方向"),
        QStringLiteral("归属信息"),
        QStringLiteral("疑似类别")
    });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    inputLayout->addWidget(new QLabel(QStringLiteral("待分析号码："), this));
    inputLayout->addWidget(m_phoneEdit);
    inputLayout->addWidget(analyzeButton);

    mainLayout->addLayout(inputLayout);
    mainLayout->addWidget(strategyLabel);
    mainLayout->addWidget(m_resultLabel);
    mainLayout->addWidget(m_table);

    connect(analyzeButton, &QPushButton::clicked, this, &SpamCallWidget::analyzeCurrentNumber);
}

void SpamCallWidget::loadSampleRecords()
{
    m_records = m_analyzer->sampleRecords();
    m_table->setRowCount(m_records.size());

    for (int row = 0; row < m_records.size(); ++row) {
        const auto &record = m_records[row];
        m_table->setItem(row, 0, new QTableWidgetItem(record.phoneNumber));
        m_table->setItem(row, 1, new QTableWidgetItem(record.callerNumber));
        m_table->setItem(row, 2, new QTableWidgetItem(record.receiverNumber));
        m_table->setItem(row, 3, new QTableWidgetItem(record.callTime.toString("yyyy-MM-dd HH:mm:ss")));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(record.durationSeconds)));
        m_table->setItem(row, 5, new QTableWidgetItem(record.incoming ? QStringLiteral("呼入") : QStringLiteral("呼出")));
        m_table->setItem(row, 6, new QTableWidgetItem(record.location + (record.inKnownSpamDatabase ? QStringLiteral(" / 命中骚扰库") : QStringLiteral(" / 正常来源"))));
        m_table->setItem(row, 7, new QTableWidgetItem(record.suspectedCategory));
    }
}

void SpamCallWidget::analyzeCurrentNumber()
{
    const QString phoneNumber = m_phoneEdit->text().trimmed();
    if (phoneNumber.isEmpty()) {
        m_resultLabel->setText(QStringLiteral("请输入电话号码后再分析。"));
        return;
    }

    const SpamAnalysisResult result = m_analyzer->analyze(phoneNumber, m_records);
    const QString actionText = result.shouldBlock
        ? QStringLiteral("建议拦截")
        : (result.shouldWarn ? QStringLiteral("建议提醒") : QStringLiteral("可正常接听"));

    m_resultLabel->setText(QStringLiteral("号码：%1；风险得分：%2；风险等级：%3；识别结论：%4；判定依据：%5")
                               .arg(result.phoneNumber)
                               .arg(result.score)
                               .arg(result.riskLevel)
                               .arg(actionText)
                               .arg(result.reasons.join(QStringLiteral("；"))));
}
