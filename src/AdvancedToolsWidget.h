#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QComboBox;

class AdvancedToolsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AdvancedToolsWidget(QWidget *parent = nullptr);

private slots:
    void addFilesToArchive();
    void addFolderToArchive();
    void clearArchiveInputs();
    void createZipArchive();

    void chooseEncryptionInput();
    void chooseEncryptionOutput();
    void encryptFile();
    void decryptFile();

    void chooseStegoInput();
    void chooseStegoOutput();
    void embedSecretText();
    void extractSecretText();

    void chooseConvertInput();
    void chooseConvertOutput();
    void convertFile();
    void refreshDerivedOutputNames();

private:
    void setupUi();
    QString defaultDemoDirectory() const;
    QString buildArchiveOutputPath() const;
    QString buildEncryptOutputPath(bool decryptMode) const;
    QString buildStegoOutputPath() const;
    QString buildConvertOutputPath() const;

    QListWidget *m_archiveList = nullptr;
    QComboBox *m_archiveTypeBox = nullptr;
    QLineEdit *m_archiveOutputEdit = nullptr;
    QLineEdit *m_packageKeyEdit = nullptr;

    QLineEdit *m_encryptInputEdit = nullptr;
    QLineEdit *m_encryptOutputEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;

    QLineEdit *m_stegoInputEdit = nullptr;
    QLineEdit *m_stegoOutputEdit = nullptr;
    QPlainTextEdit *m_secretEdit = nullptr;

    QComboBox *m_convertTypeBox = nullptr;
    QLineEdit *m_convertInputEdit = nullptr;
    QLineEdit *m_convertOutputEdit = nullptr;

    QLabel *m_statusLabel = nullptr;
};
