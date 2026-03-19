#pragma once

#include <QWidget>

#include "SpamCallAnalyzer.h"

class QLabel;
class QLineEdit;
class QTableWidget;

class SpamCallWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SpamCallWidget(QWidget *parent = nullptr);
    ~SpamCallWidget() override;

private slots:
    // 分析当前输入的号码
    void analyzeCurrentNumber();

private:
    void setupUi();
    // 加载样例通话记录到表格中
    void loadSampleRecords();

    SpamCallAnalyzer *m_analyzer = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QLabel *m_resultLabel = nullptr;
    QTableWidget *m_table = nullptr;
    QVector<CallRecord> m_records;
};
