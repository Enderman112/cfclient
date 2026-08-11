#include "emailroutingpage.h"
#include "cfapi.h"

#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QJsonArray>

namespace {

QWidget *makeTab(QTabWidget *tabs, QTableWidget **table, const QStringList &headers,
                 const QList<QPushButton *> &buttons)
{
    auto *page = new QWidget(tabs);
    auto *layout = new QVBoxLayout(page);
    auto *btnRow = new QHBoxLayout;
    for (QPushButton *b : buttons)
        btnRow->addWidget(b);
    btnRow->addStretch();
    layout->addLayout(btnRow);
    *table = new QTableWidget(0, headers.size(), page);
    (*table)->setHorizontalHeaderLabels(headers);
    (*table)->horizontalHeader()->setStretchLastSection(true);
    (*table)->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    (*table)->verticalHeader()->setVisible(false);
    (*table)->setSelectionBehavior(QAbstractItemView::SelectRows);
    (*table)->setSelectionMode(QAbstractItemView::SingleSelection);
    (*table)->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(*table, 1);
    return page;
}

class RuleDialog : public QDialog
{
public:
    explicit RuleDialog(const QStringList &addresses, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("新建路由规则");
        setMinimumWidth(440);
        auto *form = new QFormLayout;

        m_matcher = new QComboBox(this);
        m_matcher->addItem("全部邮件 (all)");
        form->addRow("匹配:", m_matcher);

        m_dest = new QComboBox(this);
        m_dest->setEditable(true);
        if (addresses.isEmpty())
            m_dest->addItem("");
        else
            m_dest->addItems(addresses);
        m_dest->setCurrentIndex(-1);
        m_dest->setCurrentText(QString());
        form->addRow("转发到:", m_dest);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("创建");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QJsonObject rule() const
    {
        QJsonObject o;
        QJsonArray matchers;
        QJsonObject m;
        m.insert("type", "all");
        matchers.append(m);
        o.insert("matchers", matchers);
        QJsonArray actions;
        QJsonObject a;
        a.insert("type", "forward");
        QJsonArray value;
        value.append(m_dest->currentText().trimmed());
        a.insert("value", value);
        actions.append(a);
        o.insert("actions", actions);
        o.insert("enabled", true);
        return o;
    }

private:
    QComboBox *m_matcher;
    QComboBox *m_dest;
};

} // namespace

EmailRoutingPage::EmailRoutingPage(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *statusBox = new QGroupBox("Email Routing 状态", this);
    auto *statusForm = new QFormLayout(statusBox);
    m_zoneCombo = new QComboBox(this);
    statusForm->addRow("域名:", m_zoneCombo);
    m_enabledLabel = new QLabel("-", this);
    m_enableToggle = new QCheckBox("已启用", this);
    connect(m_enableToggle, &QCheckBox::toggled, this, &EmailRoutingPage::onToggleEnable);
    statusForm->addRow("状态:", m_enabledLabel);
    statusForm->addRow(m_enableToggle);
    auto *btnStatusRefresh = new QPushButton("刷新状态", this);
    connect(btnStatusRefresh, &QPushButton::clicked, this, &EmailRoutingPage::onRefreshStatus);
    statusForm->addRow(btnStatusRefresh);
    connect(m_zoneCombo, &QComboBox::currentIndexChanged, this, [this](int) { onZoneChanged(); });
    layout->addWidget(statusBox);

    m_tabs = new QTabWidget(this);

    auto *btnRuleRefresh = new QPushButton("刷新", this);
    auto *btnRuleNew = new QPushButton("新建", this);
    auto *btnRuleDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_rulesTable, {"名称", "动作", "启用"},
                           {btnRuleRefresh, btnRuleNew, btnRuleDel}),
                   "规则");
    connect(btnRuleRefresh, &QPushButton::clicked, this, &EmailRoutingPage::onRefreshRules);
    connect(btnRuleNew, &QPushButton::clicked, this, &EmailRoutingPage::onNewRule);
    connect(btnRuleDel, &QPushButton::clicked, this, &EmailRoutingPage::onDeleteRule);

    auto *btnAddrRefresh = new QPushButton("刷新", this);
    auto *btnAddrNew = new QPushButton("新建", this);
    auto *btnAddrDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_addressTable, {"地址", "已验证", "创建时间"},
                           {btnAddrRefresh, btnAddrNew, btnAddrDel}),
                   "地址");
    connect(btnAddrRefresh, &QPushButton::clicked, this, &EmailRoutingPage::onRefreshAddresses);
    connect(btnAddrNew, &QPushButton::clicked, this, &EmailRoutingPage::onNewAddress);
    connect(btnAddrDel, &QPushButton::clicked, this, &EmailRoutingPage::onDeleteAddress);

    layout->addWidget(m_tabs, 1);
}

void EmailRoutingPage::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_rulesTable->setRowCount(0);
        m_addressTable->setRowCount(0);
        m_enabledLabel->setText("-");
        m_enableToggle->blockSignals(true);
        m_enableToggle->setChecked(false);
        m_enableToggle->blockSignals(false);
    }
}

void EmailRoutingPage::setAccount(const QString &accountId, const QString &accountName)
{
    m_accountId = accountId;
    m_accountName = accountName;
}

void EmailRoutingPage::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        if (m_accountId.isEmpty()) {
            showError("未获取到账号 ID，无法加载 Email Routing");
            return;
        }
        loadZones();
        loadAddresses();
    }
}

void EmailRoutingPage::requireZone()
{
    if (m_currentZoneId.isEmpty())
        showError("请先在顶部选择域名");
}

void EmailRoutingPage::loadZones()
{
    m_api->listZones([this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载域名失败: " + err);
            return;
        }
        m_zoneCombo->blockSignals(true);
        m_zoneCombo->clear();
        const QJsonArray zones = root.value("result").toArray();
        for (const QJsonValue &v : zones)
            m_zoneCombo->addItem(v.toObject().value("name").toString(), v.toObject().value("id").toString());
        m_zoneCombo->blockSignals(false);
        if (m_zoneCombo->count() > 0)
            onZoneChanged();
        else
            m_enabledLabel->setText("无可用域名");
    });
}

void EmailRoutingPage::onZoneChanged()
{
    m_currentZoneId = m_zoneCombo->currentData().toString();
    loadStatus();
    loadRules();
}

void EmailRoutingPage::loadStatus()
{
    if (m_currentZoneId.isEmpty())
        return;
    m_api->getEmailRouting(m_currentZoneId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_enabledLabel->setText("获取失败: " + err);
            return;
        }
        const QJsonObject r = root.value("result").toObject();
        const bool enabled = r.value("enabled").toBool();
        m_enabledLabel->setText(enabled ? "已启用" : "未启用");
        m_enableToggle->blockSignals(true);
        m_enableToggle->setChecked(enabled);
        m_enableToggle->blockSignals(false);
    });
}

void EmailRoutingPage::loadRules()
{
    if (m_currentZoneId.isEmpty())
        return;
    m_api->listEmailRoutingRules(m_currentZoneId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载规则失败: " + err);
            return;
        }
        const QJsonArray rules = root.value("result").toArray();
        m_rulesTable->setRowCount(rules.size());
        for (int i = 0; i < rules.size(); ++i) {
            const QJsonObject r = rules.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_rulesTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, r.value("name").toString());
            const QJsonArray actions = r.value("actions").toArray();
            QStringList actionDesc;
            for (const QJsonValue &a : actions)
                actionDesc << a.toObject().value("type").toString();
            set(1, actionDesc.join(", "));
            set(2, r.value("enabled").toBool() ? "是" : "否");
            m_rulesTable->item(i, 0)->setData(Qt::UserRole, r.value("id").toString());
        }
    });
}

void EmailRoutingPage::loadAddresses()
{
    m_api->listEmailRoutingAddresses(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载地址失败: " + err);
            return;
        }
        const QJsonArray addrs = root.value("result").toArray();
        m_addressTable->setRowCount(addrs.size());
        for (int i = 0; i < addrs.size(); ++i) {
            const QJsonObject a = addrs.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_addressTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, a.value("email").toString());
            set(1, a.value("verified").toBool() ? "是" : "否");
            set(2, a.value("created").toString().left(19));
            m_addressTable->item(i, 0)->setData(Qt::UserRole, a.value("id").toString());
        }
    });
}

void EmailRoutingPage::onRefreshStatus()
{
    requireZone();
    loadStatus();
}

void EmailRoutingPage::onToggleEnable(bool on)
{
    requireZone();
    m_enableToggle->setEnabled(false);
    auto cb = [this](bool ok, const QJsonObject &, const QString &err) {
        m_enableToggle->setEnabled(true);
        if (!ok)
            showError("切换状态失败: " + err);
        loadStatus();
    };
    if (on)
        m_api->enableEmailRouting(m_currentZoneId, cb);
    else
        m_api->disableEmailRouting(m_currentZoneId, cb);
}

void EmailRoutingPage::onRefreshRules()
{
    requireZone();
    loadRules();
}

void EmailRoutingPage::onNewRule()
{
    requireZone();
    QStringList addresses;
    for (int i = 0; i < m_addressTable->rowCount(); ++i)
        addresses << m_addressTable->item(i, 0)->text();
    RuleDialog dlg(addresses, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    const QJsonObject body = dlg.rule();
    if (body.value("actions").toArray().first().toObject().value("value").toArray().first().toString().isEmpty()) {
        showError("请填写转发的目标地址");
        return;
    }
    m_api->createEmailRoutingRule(m_currentZoneId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新建规则失败: " + err);
        else
            loadRules();
    });
}

void EmailRoutingPage::onDeleteRule()
{
    const int row = m_rulesTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_rulesTable->item(row, 0)->data(Qt::UserRole).toString();
    const auto ret = QMessageBox::question(this, "确认删除", "确定删除这条路由规则?", QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteEmailRoutingRule(m_currentZoneId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除规则失败: " + err);
        else
            loadRules();
    });
}

void EmailRoutingPage::onRefreshAddresses()
{
    if (m_accountId.isEmpty())
        showError("未获取到账号 ID");
    loadAddresses();
}

void EmailRoutingPage::onNewAddress()
{
    if (m_accountId.isEmpty()) {
        showError("未获取到账号 ID");
        return;
    }
    bool ok = false;
    const QString email = QInputDialog::getText(this, "新建地址", "目标邮箱地址:", QLineEdit::Normal, QString(), &ok);
    if (!ok || email.trimmed().isEmpty())
        return;
    m_api->createEmailRoutingAddress(m_accountId, email.trimmed(), [this](bool ok2, const QJsonObject &, const QString &err) {
        if (!ok2)
            showError("新建地址失败: " + err);
        else
            loadAddresses();
    });
}

void EmailRoutingPage::onDeleteAddress()
{
    const int row = m_addressTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_addressTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString email = m_addressTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除地址 %1 ?").arg(email),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteEmailRoutingAddress(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除地址失败: " + err);
        else
            loadAddresses();
    });
}

void EmailRoutingPage::showError(const QString &msg)
{
    QMessageBox::warning(this, "Email Routing", msg);
}
