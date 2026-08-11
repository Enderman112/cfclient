#include "dnsrecorddialog.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QDialogButtonBox>

DnsRecordDialog::DnsRecordDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("DNS 记录");
    setMinimumWidth(420);

    auto *form = new QFormLayout;

    m_type = new QComboBox(this);
    const QStringList types = {"A", "AAAA", "CNAME", "MX", "TXT", "NS", "CAA", "PTR", "HTTPS"};
    m_type->addItems(types);
    form->addRow("类型:", m_type);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText("如 www 或 example.com");
    form->addRow("名称:", m_name);

    m_content = new QLineEdit(this);
    m_content->setPlaceholderText("如 1.2.3.4");
    form->addRow("内容:", m_content);

    m_ttl = new QSpinBox(this);
    m_ttl->setRange(1, 2147483647);
    m_ttl->setValue(1);
    m_ttl->setToolTip("1 表示自动");
    form->addRow("TTL (秒):", m_ttl);

    m_priority = new QSpinBox(this);
    m_priority->setRange(0, 65535);
    m_priority->setEnabled(false);
    form->addRow("优先级 (MX):", m_priority);

    m_proxied = new QCheckBox("通过 Cloudflare 代理 (橙色云)", this);
    form->addRow(m_proxied);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText("保存");
    buttons->button(QDialogButtonBox::Cancel)->setText("取消");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(m_type, &QComboBox::currentTextChanged, this, [this](const QString &type) {
        m_priority->setEnabled(type == "MX");
        m_proxied->setEnabled(type == "A" || type == "AAAA" || type == "CNAME");
    });
}

void DnsRecordDialog::setRecord(const QJsonObject &rec)
{
    const QString type = rec.value("type").toString();
    m_type->setCurrentText(type);
    m_name->setText(rec.value("name").toString());
    m_content->setText(rec.value("content").toString());
    const int ttl = rec.value("ttl").toInt();
    m_ttl->setValue(ttl == 0 ? 1 : ttl);
    m_priority->setValue(rec.value("priority").toInt());
    m_proxied->setChecked(rec.value("proxied").toBool());
    m_priority->setEnabled(type == "MX");
    m_proxied->setEnabled(type == "A" || type == "AAAA" || type == "CNAME");
}

QJsonObject DnsRecordDialog::record() const
{
    QJsonObject o;
    const QString type = m_type->currentText();
    o.insert("type", type);
    o.insert("name", m_name->text().trimmed());
    o.insert("content", m_content->text().trimmed());
    o.insert("ttl", m_ttl->value());
    if (type == "MX")
        o.insert("priority", m_priority->value());
    if (type == "A" || type == "AAAA" || type == "CNAME") {
        const bool proxied = m_proxied->isChecked();
        o.insert("proxied", proxied);
        if (proxied)
            o.insert("ttl", 1);
    }
    return o;
}
