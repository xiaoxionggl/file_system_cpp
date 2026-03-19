#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QSlider;

class TextFilterWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TextFilterWidget(QWidget *parent = nullptr);
    ~TextFilterWidget() override;

private slots:
    // 执行文本过滤分析
    void analyzeText();
    // 从本地加载文本文件
    void loadTextFile();
    // 对两段文本做相似度比较
    void compareTexts();

private:
    void setupUi();

    class TextFilterEngine *m_engine = nullptr;
    QPlainTextEdit *m_inputEdit = nullptr;
    QPlainTextEdit *m_outputEdit = nullptr;
    QPlainTextEdit *m_compareEdit = nullptr;
    QLabel *m_resultLabel = nullptr;
    QLabel *m_similarityLabel = nullptr;
    QListWidget *m_wordList = nullptr;
    QListWidget *m_tokenList = nullptr;
    QSlider *m_thresholdSlider = nullptr;
};
