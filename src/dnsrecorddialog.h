#pragma once

#include <QDialog>
#include <QJsonObject>

class QComboBox;
class QLineEdit;
class QSpinBox;
class QCheckBox;

class DnsRecordDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DnsRecordDialog(QWidget *parent = nullptr);

    void setRecord(const QJsonObject &rec);
    QJsonObject record() const;

private:
    QComboBox *m_type;
    QLineEdit *m_name;
    QLineEdit *m_content;
    QSpinBox *m_ttl;
    QSpinBox *m_priority;
    QCheckBox *m_proxied;
};
