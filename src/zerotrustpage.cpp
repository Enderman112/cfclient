#include "zerotrustpage.h"
#include "cfapi.h"

#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFormLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QJsonArray>

namespace {

class AppDialog : public QDialog
{
public:
    explicit AppDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("新建 Access 应用");
        setMinimumWidth(420);
        auto *form = new QFormLayout;

        m_name = new QLineEdit(this);
        m_name->setPlaceholderText("应用名称");
        form->addRow("名称:", m_name);

        m_type = new QComboBox(this);
        m_type->addItems({"self_hosted", "saas", "ssh", "vnc", "bookmark", "warp", "infrastructure"});
        form->addRow("类型:", m_type);

        m_domain = new QLineEdit(this);
        m_domain->setPlaceholderText("如 app.example.com");
        form->addRow("域名:", m_domain);

        m_session = new QLineEdit(this);
        m_session->setText("24h");
        m_session->setPlaceholderText("如 24h");
        form->addRow("会话时长:", m_session);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("创建");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);

        connect(m_type, &QComboBox::currentTextChanged, this, [this](const QString &t) {
            m_domain->setEnabled(t == "self_hosted" || t == "saas" || t == "ssh" || t == "vnc");
        });
    }

    QJsonObject app() const
    {
        QJsonObject o;
        o.insert("name", m_name->text().trimmed());
        o.insert("type", m_type->currentText());
        if (!m_domain->text().trimmed().isEmpty())
            o.insert("domain", m_domain->text().trimmed());
        if (!m_session->text().trimmed().isEmpty())
            o.insert("session_duration", m_session->text().trimmed());
        return o;
    }

private:
    QLineEdit *m_name;
    QComboBox *m_type;
    QLineEdit *m_domain;
    QLineEdit *m_session;
};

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

} // namespace

ZeroTrustPage::ZeroTrustPage(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tabs = new QTabWidget(this);

    auto *btnAppsRefresh = new QPushButton("刷新", this);
    auto *btnAppsNew = new QPushButton("新建", this);
    auto *btnAppsPolicies = new QPushButton("查看策略", this);
    auto *btnAppsDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_appsTable, {"名称", "类型", "域名", "会话时长"},
                           {btnAppsRefresh, btnAppsNew, btnAppsPolicies, btnAppsDel}),
                   "Access 应用");
    connect(btnAppsRefresh, &QPushButton::clicked, this, &ZeroTrustPage::onRefreshApps);
    connect(btnAppsNew, &QPushButton::clicked, this, &ZeroTrustPage::onNewApp);
    connect(btnAppsPolicies, &QPushButton::clicked, this, &ZeroTrustPage::onViewPolicies);
    connect(btnAppsDel, &QPushButton::clicked, this, &ZeroTrustPage::onDeleteApp);

    auto *btnTokRefresh = new QPushButton("刷新", this);
    auto *btnTokNew = new QPushButton("新建", this);
    auto *btnTokRotate = new QPushButton("轮换", this);
    auto *btnTokDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_tokensTable, {"名称", "Client ID", "创建时间", "过期时间", "最近使用"},
                           {btnTokRefresh, btnTokNew, btnTokRotate, btnTokDel}),
                   "服务令牌");
    connect(btnTokRefresh, &QPushButton::clicked, this, &ZeroTrustPage::onRefreshTokens);
    connect(btnTokNew, &QPushButton::clicked, this, &ZeroTrustPage::onNewToken);
    connect(btnTokRotate, &QPushButton::clicked, this, &ZeroTrustPage::onRotateToken);
    connect(btnTokDel, &QPushButton::clicked, this, &ZeroTrustPage::onDeleteToken);

    auto *btnTunRefresh = new QPushButton("刷新", this);
    auto *btnTunNew = new QPushButton("新建", this);
    auto *btnTunDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_tunnelsTable, {"名称", "状态", "创建时间", "连接数"},
                           {btnTunRefresh, btnTunNew, btnTunDel}),
                   "Tunnels");
    connect(btnTunRefresh, &QPushButton::clicked, this, &ZeroTrustPage::onRefreshTunnels);
    connect(btnTunNew, &QPushButton::clicked, this, &ZeroTrustPage::onNewTunnel);
    connect(btnTunDel, &QPushButton::clicked, this, &ZeroTrustPage::onDeleteTunnel);

    auto *btnDevRefresh = new QPushButton("刷新", this);
    auto *btnDevRevoke = new QPushButton("撤销连接", this);
    auto *btnDevDel = new QPushButton("删除设备", this);
    m_tabs->addTab(makeTab(m_tabs, &m_devicesTable, {"设备", "用户", "IPv4", "IPv6", "类型", "最后在线"},
                           {btnDevRefresh, btnDevRevoke, btnDevDel}),
                   "WARP 连接");
    connect(btnDevRefresh, &QPushButton::clicked, this, &ZeroTrustPage::onRefreshDevices);
    connect(btnDevRevoke, &QPushButton::clicked, this, &ZeroTrustPage::onRevokeDevice);
    connect(btnDevDel, &QPushButton::clicked, this, &ZeroTrustPage::onDeleteDevice);

    auto *btnUserRefresh = new QPushButton("刷新", this);
    auto *btnUserSessions = new QPushButton("查看会话", this);
    auto *btnUserDel = new QPushButton("删除用户", this);
    m_tabs->addTab(makeTab(m_tabs, &m_usersTable, {"名称", "邮箱", "接入座席", "网关座席", "活跃设备数", "最后登录"},
                           {btnUserRefresh, btnUserSessions, btnUserDel}),
                   "用户");
    connect(btnUserRefresh, &QPushButton::clicked, this, &ZeroTrustPage::onRefreshUsers);
    connect(btnUserSessions, &QPushButton::clicked, this, &ZeroTrustPage::onViewUserSessions);
    connect(btnUserDel, &QPushButton::clicked, this, &ZeroTrustPage::onDeleteUser);

    layout->addWidget(m_tabs);
}

void ZeroTrustPage::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_appsTable->setRowCount(0);
        m_tokensTable->setRowCount(0);
        m_tunnelsTable->setRowCount(0);
        m_devicesTable->setRowCount(0);
        m_usersTable->setRowCount(0);
    }
}

void ZeroTrustPage::setAccount(const QString &accountId, const QString &accountName)
{
    m_accountId = accountId;
    m_accountName = accountName;
}

void ZeroTrustPage::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        if (m_accountId.isEmpty()) {
            showError("未获取到账号 ID，无法加载 Zero Trust 数据");
            return;
        }
        loadApps();
        loadTokens();
        loadTunnels();
        loadDevices();
        loadUsers();
    }
}

void ZeroTrustPage::requireAccount()
{
    if (m_accountId.isEmpty())
        showError("未获取到账号 ID");
}

void ZeroTrustPage::loadApps()
{
    m_api->listAccessApps(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 Access 应用失败: " + err);
            return;
        }
        const QJsonArray apps = root.value("result").toArray();
        m_appsTable->setRowCount(apps.size());
        for (int i = 0; i < apps.size(); ++i) {
            const QJsonObject a = apps.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_appsTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, a.value("name").toString());
            set(1, a.value("type").toString());
            const QJsonArray dests = a.value("destinations").toArray();
            QString domain;
            if (!dests.isEmpty()) {
                const QJsonObject d = dests.first().toObject();
                domain = d.value("hostname").toString();
            }
            if (domain.isEmpty())
                domain = a.value("domain").toString();
            set(2, domain);
            set(3, a.value("session_duration").toString());
            m_appsTable->item(i, 0)->setData(Qt::UserRole, a.value("id").toString());
        }
    });
}

void ZeroTrustPage::loadTokens()
{
    m_api->listServiceTokens(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载服务令牌失败: " + err);
            return;
        }
        const QJsonArray tokens = root.value("result").toArray();
        m_tokensTable->setRowCount(tokens.size());
        for (int i = 0; i < tokens.size(); ++i) {
            const QJsonObject t = tokens.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_tokensTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, t.value("name").toString());
            set(1, t.value("client_id").toString());
            set(2, t.value("created_at").toString().left(19));
            set(3, t.value("expires_at").toString().left(19));
            set(4, t.value("last_seen_at").toString().left(19));
            m_tokensTable->item(i, 0)->setData(Qt::UserRole, t.value("id").toString());
        }
    });
}

void ZeroTrustPage::loadTunnels()
{
    m_api->listTunnels(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 Tunnels 失败: " + err);
            return;
        }
        const QJsonArray tunnels = root.value("result").toArray();
        m_tunnelsTable->setRowCount(tunnels.size());
        for (int i = 0; i < tunnels.size(); ++i) {
            const QJsonObject t = tunnels.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_tunnelsTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, t.value("name").toString());
            set(1, t.value("status").toString());
            set(2, t.value("created_at").toString().left(19));
            const QJsonArray conns = t.value("connections").toArray();
            set(3, QString::number(conns.size()));
            m_tunnelsTable->item(i, 0)->setData(Qt::UserRole, t.value("id").toString());
        }
    });
}

void ZeroTrustPage::onRefreshApps()
{
    requireAccount();
    loadApps();
}

void ZeroTrustPage::onNewApp()
{
    requireAccount();
    AppDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->createAccessApp(m_accountId, dlg.app(), [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新建应用失败: " + err);
        else
            loadApps();
    });
}

void ZeroTrustPage::onDeleteApp()
{
    const int row = m_appsTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_appsTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_appsTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除应用 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteAccessApp(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除应用失败: " + err);
        else
            loadApps();
    });
}

void ZeroTrustPage::onViewPolicies()
{
    const int row = m_appsTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_appsTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_appsTable->item(row, 0)->text();
    m_api->listAppPolicies(m_accountId, id, [this, name](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("获取策略失败: " + err);
            return;
        }
        const QJsonArray policies = root.value("result").toArray();
        auto *dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle("策略 - " + name);
        dialog->resize(640, 360);
        auto *layout = new QVBoxLayout(dialog);
        auto *table = new QTableWidget(policies.size(), 3, dialog);
        table->setHorizontalHeaderLabels({"名称", "决策", "优先级"});
        table->horizontalHeader()->setStretchLastSection(true);
        table->verticalHeader()->setVisible(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (int i = 0; i < policies.size(); ++i) {
            const QJsonObject p = policies.at(i).toObject();
            table->setItem(i, 0, new QTableWidgetItem(p.value("name").toString()));
            table->setItem(i, 1, new QTableWidgetItem(p.value("decision").toString()));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(p.value("precedence").toInt())));
        }
        layout->addWidget(table);
        dialog->show();
    });
}

void ZeroTrustPage::onRefreshTokens()
{
    requireAccount();
    loadTokens();
}

void ZeroTrustPage::onNewToken()
{
    requireAccount();
    bool ok = false;
    const QString name = QInputDialog::getText(this, "新建服务令牌", "令牌名称:", QLineEdit::Normal, QString(), &ok);
    if (!ok || name.isEmpty())
        return;
    m_api->createServiceToken(m_accountId, name.trimmed(), [this](bool ok2, const QJsonObject &root, const QString &err) {
        if (!ok2)
            showError("新建服务令牌失败: " + err);
        else {
            showSecret("服务令牌已创建", root.value("result").toObject());
            loadTokens();
        }
    });
}

void ZeroTrustPage::onRotateToken()
{
    const int row = m_tokensTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_tokensTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_tokensTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认轮换", QString("确定轮换服务令牌 %1 ?\n旧密钥将失效。").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->rotateServiceToken(m_accountId, id, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok)
            showError("轮换服务令牌失败: " + err);
        else {
            showSecret("服务令牌已轮换", root.value("result").toObject());
            loadTokens();
        }
    });
}

void ZeroTrustPage::onDeleteToken()
{
    const int row = m_tokensTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_tokensTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_tokensTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除服务令牌 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteServiceToken(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除服务令牌失败: " + err);
        else
            loadTokens();
    });
}

void ZeroTrustPage::onRefreshTunnels()
{
    requireAccount();
    loadTunnels();
}

void ZeroTrustPage::loadDevices()
{
    m_api->listDeviceRegistrations(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 WARP 连接失败: " + err);
            return;
        }
        const QJsonArray regs = root.value("result").toArray();
        m_devicesTable->setRowCount(regs.size());
        for (int i = 0; i < regs.size(); ++i) {
            const QJsonObject r = regs.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_devicesTable->setItem(i, col, new QTableWidgetItem(text));
            };
            const QJsonObject device = r.value("device").toObject();
            const QJsonObject user = r.value("user").toObject();
            set(0, device.value("name").toString());
            set(1, user.value("email").toString());
            set(2, r.value("virtual_ipv4").toString());
            set(3, r.value("virtual_ipv6").toString());
            set(4, r.value("tunnel_type").toString());
            set(5, r.value("last_seen_at").toString().left(19));
            m_devicesTable->item(i, 0)->setData(Qt::UserRole, r.value("id").toString());
        }
    });
}

void ZeroTrustPage::loadUsers()
{
    m_api->listAccessUsers(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载用户失败: " + err);
            return;
        }
        const QJsonArray users = root.value("result").toArray();
        m_usersTable->setRowCount(users.size());
        for (int i = 0; i < users.size(); ++i) {
            const QJsonObject u = users.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_usersTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, u.value("name").toString());
            set(1, u.value("email").toString());
            set(2, u.value("access_seat").toBool() ? "是" : "否");
            set(3, u.value("gateway_seat").toBool() ? "是" : "否");
            set(4, QString::number(u.value("active_device_count").toInt()));
            set(5, u.value("last_successful_login").toString().left(19));
            m_usersTable->item(i, 0)->setData(Qt::UserRole, u.value("id").toString());
        }
    });
}

void ZeroTrustPage::onRefreshDevices()
{
    requireAccount();
    loadDevices();
}

void ZeroTrustPage::onRevokeDevice()
{
    const int row = m_devicesTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_devicesTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_devicesTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认撤销", QString("确定撤销 %1 的 WARP 连接?\n设备将断开 Zero Trust 连接。").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->revokeRegistration(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("撤销连接失败: " + err);
        else
            loadDevices();
    });
}

void ZeroTrustPage::onDeleteDevice()
{
    const int row = m_devicesTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_devicesTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_devicesTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除设备 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteDevice(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除设备失败: " + err);
        else
            loadDevices();
    });
}

void ZeroTrustPage::onRefreshUsers()
{
    requireAccount();
    loadUsers();
}

void ZeroTrustPage::onViewUserSessions()
{
    const int row = m_usersTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_usersTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_usersTable->item(row, 0)->text();
    m_api->listUserActiveSessions(m_accountId, id, [this, name](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("获取会话失败: " + err);
            return;
        }
        const QJsonArray sessions = root.value("result").toArray();
        auto *dialog = new QDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle("活跃会话 - " + name);
        dialog->resize(640, 360);
        auto *layout = new QVBoxLayout(dialog);
        auto *table = new QTableWidget(sessions.size(), 3, dialog);
        table->setHorizontalHeaderLabels({"应用", "过期时间", "类型"});
        table->horizontalHeader()->setStretchLastSection(true);
        table->verticalHeader()->setVisible(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (int i = 0; i < sessions.size(); ++i) {
            const QJsonObject s = sessions.at(i).toObject();
            const QJsonObject meta = s.value("metadata").toObject();
            const QJsonArray apps = meta.value("apps").toArray();
            QStringList appNames;
            for (const QJsonValue &a : apps)
                appNames << a.toObject().value("hostname").toString();
            table->setItem(i, 0, new QTableWidgetItem(appNames.join(", ")));
            table->setItem(i, 1, new QTableWidgetItem(meta.value("expires").toString().left(19)));
            table->setItem(i, 2, new QTableWidgetItem(s.value("name").toString()));
        }
        if (sessions.isEmpty()) {
            auto *empty = new QLabel("该用户没有活跃会话", dialog);
            layout->addWidget(empty);
        } else {
            layout->addWidget(table);
        }
        dialog->show();
    });
}

void ZeroTrustPage::onDeleteUser()
{
    const int row = m_usersTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_usersTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_usersTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除用户 %1 ?\n这将同时撤销其所有活跃座席和令牌。").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteAccessUser(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除用户失败: " + err);
        else
            loadUsers();
    });
}

void ZeroTrustPage::onNewTunnel()
{
    requireAccount();
    bool ok = false;
    const QString name = QInputDialog::getText(this, "新建 Tunnel", "隧道名称:", QLineEdit::Normal, QString(), &ok);
    if (!ok || name.isEmpty())
        return;
    m_api->createTunnel(m_accountId, name.trimmed(), [this](bool ok2, const QJsonObject &root, const QString &err) {
        if (!ok2)
            showError("新建 Tunnel 失败: " + err);
        else {
            const QJsonObject r = root.value("result").toObject();
            showSecret("Tunnel 已创建", r);
            loadTunnels();
        }
    });
}

void ZeroTrustPage::onDeleteTunnel()
{
    const int row = m_tunnelsTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_tunnelsTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_tunnelsTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 Tunnel %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteTunnel(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 Tunnel 失败: " + err);
        else
            loadTunnels();
    });
}

void ZeroTrustPage::showSecret(const QString &title, const QJsonObject &result)
{
    QString text;
    auto add = [&text](const QString &k, const QString &v) {
        if (!v.isEmpty())
            text += k + ": " + v + "\n";
    };
    add("ID", result.value("id").toString());
    add("Client ID", result.value("client_id").toString());
    add("Client Secret", result.value("client_secret").toString());
    add("Tunnel Token", result.value("token").toString());
    add("过期时间", result.value("expires_at").toString());
    if (text.isEmpty())
        text = "(无密钥信息)";
    auto *box = new QMessageBox(QMessageBox::Information, title, text, QMessageBox::Ok, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setTextInteractionFlags(Qt::TextSelectableByMouse);
    box->setWindowModality(Qt::WindowModal);
    box->show();
}

void ZeroTrustPage::showError(const QString &msg)
{
    QMessageBox::warning(this, "Zero Trust", msg);
}
