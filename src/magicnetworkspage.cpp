#include "magicnetworkspage.h"
#include "cfapi.h"
#include "meshmapwidget.h"
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QJsonArray>
#include <QDateTime>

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

class TunnelDialog : public QDialog
{
public:
    explicit TunnelDialog(bool ipsec, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(ipsec ? "新建 IPsec 隧道" : "新建 GRE 隧道");
        setMinimumWidth(460);
        auto *form = new QFormLayout;

        m_name = new QLineEdit(this);
        form->addRow("名称:", m_name);

        m_cfEndpoint = new QLineEdit(this);
        m_cfEndpoint->setPlaceholderText(ipsec ? "如 203.0.113.1" : "Cloudflare GRE 端点，如 203.0.113.1");
        form->addRow(ipsec ? "Cloudflare 端点:" : "Cloudflare GRE 端点:", m_cfEndpoint);

        m_custEndpoint = new QLineEdit(this);
        m_custEndpoint->setPlaceholderText(ipsec ? "可选，如 203.0.113.2" : "客户 GRE 端点，如 203.0.113.2");
        form->addRow(ipsec ? "客户端点 (可选):" : "客户 GRE 端点:", m_custEndpoint);

        m_interface = new QLineEdit(this);
        m_interface->setPlaceholderText("接口地址，如 192.0.2.0/31");
        form->addRow("接口地址:", m_interface);

        m_psk = new QLineEdit(this);
        m_psk->setPlaceholderText("可选，预共享密钥");
        m_psk->setEchoMode(QLineEdit::Password);
        if (ipsec)
            form->addRow("PSK (可选):", m_psk);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("创建");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QJsonObject tunnel() const
    {
        QJsonObject o;
        o.insert("name", m_name->text().trimmed());
        o.insert("interface_address", m_interface->text().trimmed());
        if (!m_cfEndpoint->text().trimmed().isEmpty())
            o.insert("cloudflare_endpoint", m_cfEndpoint->text().trimmed());
        if (!m_custEndpoint->text().trimmed().isEmpty())
            o.insert("customer_endpoint", m_custEndpoint->text().trimmed());
        if (!m_psk->text().isEmpty())
            o.insert("psk", m_psk->text());
        return o;
    }

private:
    QLineEdit *m_name;
    QLineEdit *m_cfEndpoint;
    QLineEdit *m_custEndpoint;
    QLineEdit *m_interface;
    QLineEdit *m_psk;
};

class FirewallRuleDialog : public QDialog
{
public:
    explicit FirewallRuleDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("新增 Magic Firewall 规则");
        setMinimumWidth(520);
        auto *form = new QFormLayout;

        m_name = new QLineEdit(this);
        form->addRow("名称:", m_name);

        m_action = new QComboBox(this);
        m_action->addItems({"block", "allow", "skip", "execute"});
        form->addRow("动作:", m_action);

        m_expression = new QLineEdit(this);
        m_expression->setPlaceholderText("如 tcp.dstport in { 8080 }");
        form->addRow("表达式:", m_expression);

        auto *hint = new QLabel("常用表达式示例：\n"
                                "tcp.dstport in { 22 }\n"
                                "ip.src in { 192.0.2.0/24 }\n"
                                "udp.dstport eq 53\n"
                                "cf.edge.colo.name in { \"HKG\" }", this);
        hint->setWordWrap(true);
        form->addRow(hint);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("添加");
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
        o.insert("action", m_action->currentText());
        o.insert("expression", m_expression->text().trimmed());
        if (!m_name->text().trimmed().isEmpty())
            o.insert("name", m_name->text().trimmed());
        o.insert("description", m_name->text().trimmed());
        return o;
    }

private:
    QLineEdit *m_name;
    QComboBox *m_action;
    QLineEdit *m_expression;
};

class MeshNodeDialog : public QDialog
{
public:
    explicit MeshNodeDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("新建 Mesh 节点");
        setMinimumWidth(420);
        auto *form = new QFormLayout;

        m_name = new QLineEdit(this);
        m_name->setPlaceholderText("节点名称");
        form->addRow("名称:", m_name);

        m_ha = new QCheckBox("高可用 (HA)", this);
        form->addRow(m_ha);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("创建");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QJsonObject body() const
    {
        QJsonObject o;
        o.insert("name", m_name->text().trimmed());
        o.insert("ha", m_ha->isChecked());
        return o;
    }

private:
    QLineEdit *m_name;
    QCheckBox *m_ha;
};

class RouteDialog : public QDialog
{
public:
    explicit RouteDialog(const QVector<QPair<QString, QString>> &tunnels, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("新建网络路由");
        setMinimumWidth(460);
        auto *form = new QFormLayout;

        m_network = new QLineEdit(this);
        m_network->setPlaceholderText("私有网段，如 172.16.0.0/16");
        form->addRow("网络 (CIDR):", m_network);

        m_tunnel = new QComboBox(this);
        for (const auto &t : tunnels)
            m_tunnel->addItem(QString("%1 (%2)").arg(t.second, t.first), t.first);
        form->addRow("隧道:", m_tunnel);

        m_comment = new QLineEdit(this);
        m_comment->setPlaceholderText("可选备注");
        form->addRow("备注:", m_comment);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setText("创建");
        buttons->button(QDialogButtonBox::Cancel)->setText("取消");
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

        auto *layout = new QVBoxLayout(this);
        layout->addLayout(form);
        layout->addWidget(buttons);
    }

    QJsonObject route() const
    {
        QJsonObject o;
        o.insert("network", m_network->text().trimmed());
        o.insert("tunnel_id", m_tunnel->currentData().toString());
        if (!m_comment->text().trimmed().isEmpty())
            o.insert("comment", m_comment->text().trimmed());
        return o;
    }

private:
    QLineEdit *m_network;
    QComboBox *m_tunnel;
    QLineEdit *m_comment;
};

} // namespace

MagicNetworksPage::MagicNetworksPage(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tabs = new QTabWidget(this);

    auto *btnGreRefresh = new QPushButton("刷新", this);
    auto *btnGreNew = new QPushButton("新建", this);
    auto *btnGreDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_greTable,
                           {"名称", "Cloudflare 端点", "客户端点", "接口地址"},
                           {btnGreRefresh, btnGreNew, btnGreDel}),
                   "GRE 隧道");
    connect(btnGreRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshGre);
    connect(btnGreNew, &QPushButton::clicked, this, &MagicNetworksPage::onNewGre);
    connect(btnGreDel, &QPushButton::clicked, this, &MagicNetworksPage::onDeleteGre);

    auto *btnIpsecRefresh = new QPushButton("刷新", this);
    auto *btnIpsecNew = new QPushButton("新建", this);
    auto *btnIpsecDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_ipsecTable,
                           {"名称", "Cloudflare 端点", "客户端点", "接口地址"},
                           {btnIpsecRefresh, btnIpsecNew, btnIpsecDel}),
                   "IPsec 隧道");
    connect(btnIpsecRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshIpsec);
    connect(btnIpsecNew, &QPushButton::clicked, this, &MagicNetworksPage::onNewIpsec);
    connect(btnIpsecDel, &QPushButton::clicked, this, &MagicNetworksPage::onDeleteIpsec);

    auto *btnPrefixRefresh = new QPushButton("刷新", this);
    m_tabs->addTab(makeTab(m_tabs, &m_prefixTable,
                           {"CIDR", "ASN", "描述", "已批准", "通告中", "按需启用"},
                           {btnPrefixRefresh}),
                   "IP 前缀 (BYOIP)");
    connect(btnPrefixRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshPrefixes);

    auto *btnFwRefresh = new QPushButton("刷新", this);
    auto *btnFwAdd = new QPushButton("新增规则", this);
    auto *btnFwDel = new QPushButton("删除规则", this);
    m_tabs->addTab(makeTab(m_tabs, &m_fwTable,
                           {"名称", "动作", "表达式", "启用"},
                           {btnFwRefresh, btnFwAdd, btnFwDel}),
                   "Magic Firewall");
    connect(btnFwRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshFirewall);
    connect(btnFwAdd, &QPushButton::clicked, this, &MagicNetworksPage::onAddFirewallRule);
    connect(btnFwDel, &QPushButton::clicked, this, &MagicNetworksPage::onDeleteFirewallRule);

    auto *monPage = new QWidget(m_tabs);
    auto *monLayout = new QVBoxLayout(monPage);
    auto *monBox = new QGroupBox("Magic Network Monitoring", monPage);
    auto *monForm = new QFormLayout(monBox);
    m_monName = new QLabel("-", monPage);
    m_monSampling = new QLabel("-", monPage);
    m_monRouters = new QLabel("-", monPage);
    m_monRouters->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_monRouters->setWordWrap(true);
    monForm->addRow("名称:", m_monName);
    monForm->addRow("默认采样:", m_monSampling);
    monForm->addRow("路由器 IP:", m_monRouters);
    monLayout->addWidget(monBox);
    auto *btnMonRefresh = new QPushButton("刷新", monPage);
    connect(btnMonRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshMonitoring);
    monLayout->addWidget(btnMonRefresh);
    monLayout->addStretch();
    m_tabs->addTab(monPage, "网络监控");

    auto *btnMeshRefresh = new QPushButton("刷新", this);
    auto *btnMeshNew = new QPushButton("新建节点", this);
    auto *btnMeshToken = new QPushButton("查看 Token", this);
    auto *btnMeshDel = new QPushButton("删除", this);
    auto *meshPage = new QWidget(m_tabs);
    auto *meshLayout = new QVBoxLayout(meshPage);
    m_meshMap = new MeshMapWidget(meshPage);
    meshLayout->addWidget(m_meshMap, 2);
    auto *meshBtns = new QHBoxLayout;
    meshBtns->addWidget(btnMeshRefresh);
    meshBtns->addWidget(btnMeshNew);
    meshBtns->addWidget(btnMeshToken);
    meshBtns->addWidget(btnMeshDel);
    meshBtns->addStretch();
    meshLayout->addLayout(meshBtns);
    m_meshTable = new QTableWidget(0, 5, meshPage);
    m_meshTable->setHorizontalHeaderLabels({"名称", "状态", "类型", "创建时间", "连接数"});
    m_meshTable->horizontalHeader()->setStretchLastSection(true);
    m_meshTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_meshTable->verticalHeader()->setVisible(false);
    m_meshTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_meshTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_meshTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    meshLayout->addWidget(m_meshTable, 3);
    m_tabs->addTab(meshPage, "Mesh (网格)");
    connect(btnMeshRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshMesh);
    connect(btnMeshNew, &QPushButton::clicked, this, &MagicNetworksPage::onNewMesh);
    connect(btnMeshToken, &QPushButton::clicked, this, &MagicNetworksPage::onMeshToken);
    connect(btnMeshDel, &QPushButton::clicked, this, &MagicNetworksPage::onDeleteMesh);

    auto *btnRouteRefresh = new QPushButton("刷新", this);
    auto *btnRouteNew = new QPushButton("新建路由", this);
    auto *btnRouteDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_routeTable,
                           {"网络 (CIDR)", "备注", "隧道", "类型", "虚拟网络"},
                           {btnRouteRefresh, btnRouteNew, btnRouteDel}),
                   "路由");
    connect(btnRouteRefresh, &QPushButton::clicked, this, &MagicNetworksPage::onRefreshRoutes);
    connect(btnRouteNew, &QPushButton::clicked, this, &MagicNetworksPage::onNewRoute);
    connect(btnRouteDel, &QPushButton::clicked, this, &MagicNetworksPage::onDeleteRoute);

    layout->addWidget(m_tabs);
}

void MagicNetworksPage::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_greTable->setRowCount(0);
        m_ipsecTable->setRowCount(0);
        m_prefixTable->setRowCount(0);
        m_fwTable->setRowCount(0);
        m_meshTable->setRowCount(0);
        m_routeTable->setRowCount(0);
        m_monName->setText("-");
        m_monSampling->setText("-");
        m_monRouters->setText("-");
        m_fwRulesetId.clear();
        m_tunnelOptions.clear();
        m_meshMap->setNodes({});
        m_meshMap->setDevices({});
        m_meshMap->setNote("");
    }
}

void MagicNetworksPage::setAccount(const QString &accountId, const QString &accountName)
{
    m_accountId = accountId;
    m_accountName = accountName;
}

void MagicNetworksPage::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        if (m_accountId.isEmpty()) {
            showError("未获取到账号 ID，无法加载联网数据");
            return;
        }
        loadGre();
        loadIpsec();
        loadPrefixes();
        loadFirewall();
        loadMonitoring();
        loadMesh();
        loadRoutes();
        loadTunnelOptions();
    }
}

void MagicNetworksPage::requireAccount()
{
    if (m_accountId.isEmpty())
        showError("未获取到账号 ID");
}

void MagicNetworksPage::loadGre()
{
    m_api->listGreTunnels(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 GRE 隧道失败: " + err);
            return;
        }
        const QJsonArray tunnels = root.value("result").toObject().value("gre_tunnels").toArray();
        m_greTable->setRowCount(tunnels.size());
        for (int i = 0; i < tunnels.size(); ++i) {
            const QJsonObject t = tunnels.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_greTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, t.value("name").toString());
            set(1, t.value("cloudflare_gre_endpoint").toString());
            set(2, t.value("customer_gre_endpoint").toString());
            set(3, t.value("interface_address").toString());
            m_greTable->item(i, 0)->setData(Qt::UserRole, t.value("id").toString());
        }
    });
}

void MagicNetworksPage::loadIpsec()
{
    m_api->listIpsecTunnels(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 IPsec 隧道失败: " + err);
            return;
        }
        const QJsonArray tunnels = root.value("result").toObject().value("ipsec_tunnels").toArray();
        m_ipsecTable->setRowCount(tunnels.size());
        for (int i = 0; i < tunnels.size(); ++i) {
            const QJsonObject t = tunnels.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_ipsecTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, t.value("name").toString());
            set(1, t.value("cloudflare_endpoint").toString());
            set(2, t.value("customer_endpoint").toString());
            set(3, t.value("interface_address").toString());
            m_ipsecTable->item(i, 0)->setData(Qt::UserRole, t.value("id").toString());
        }
    });
}

void MagicNetworksPage::loadPrefixes()
{
    m_api->listAddressingPrefixes(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 IP 前缀失败: " + err);
            return;
        }
        const QJsonArray prefixes = root.value("result").toArray();
        m_prefixTable->setRowCount(prefixes.size());
        for (int i = 0; i < prefixes.size(); ++i) {
            const QJsonObject p = prefixes.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_prefixTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, p.value("cidr").toString());
            set(1, QString::number(p.value("asn").toDouble()));
            set(2, p.value("description").toString());
            set(3, p.value("approved").toBool() ? "是" : "否");
            set(4, p.value("advertised").toBool() ? "是" : "否");
            set(5, p.value("on_demand_enabled").toBool() ? "是" : "否");
        }
    });
}

void MagicNetworksPage::loadFirewall()
{
    m_api->getMagicFirewallEntrypoint(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            if (err.contains("entrypoint")) {
                m_fwTable->setRowCount(0);
                m_fwRulesetId.clear();
                return;
            }
            showError("加载 Magic Firewall 失败: " + err);
            return;
        }
        const QJsonObject r = root.value("result").toObject();
        m_fwRulesetId = r.value("id").toString();
        const QJsonArray rules = r.value("rules").toArray();
        m_fwTable->setRowCount(rules.size());
        for (int i = 0; i < rules.size(); ++i) {
            const QJsonObject rule = rules.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_fwTable->setItem(i, col, new QTableWidgetItem(text));
            };
            QString name = rule.value("name").toString();
            if (name.isEmpty())
                name = rule.value("description").toString();
            set(0, name);
            set(1, rule.value("action").toString());
            set(2, rule.value("expression").toString());
            set(3, rule.value("enabled").toBool(false) ? "是" : "否");
            m_fwTable->item(i, 0)->setData(Qt::UserRole, rule.value("id").toString());
        }
    });
}

void MagicNetworksPage::loadMonitoring()
{
    m_api->getNetworkMonitoringConfig(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_monName->setText("获取失败");
            m_monSampling->setText(err);
            return;
        }
        const QJsonObject r = root.value("result").toObject();
        if (r.isEmpty()) {
            m_monName->setText("未配置");
            m_monSampling->setText("-");
            m_monRouters->setText("-");
            return;
        }
        m_monName->setText(r.value("name").toString());
        m_monSampling->setText(QString::number(r.value("default_sampling").toDouble()));
        const QJsonArray ips = r.value("router_ips").toArray();
        QStringList list;
        for (const QJsonValue &v : ips)
            list << v.toString();
        m_monRouters->setText(list.isEmpty() ? "(空)" : list.join(", "));
    });
}

void MagicNetworksPage::onRefreshGre()
{
    requireAccount();
    loadGre();
}

void MagicNetworksPage::onNewGre()
{
    requireAccount();
    TunnelDialog dlg(false, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    QJsonObject body = dlg.tunnel();
    body.insert("cloudflare_gre_endpoint", body.take("cloudflare_endpoint").toString());
    m_api->createGreTunnel(m_accountId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新建 GRE 隧道失败: " + err);
        else
            loadGre();
    });
}

void MagicNetworksPage::onDeleteGre()
{
    const int row = m_greTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_greTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_greTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 GRE 隧道 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteGreTunnel(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 GRE 隧道失败: " + err);
        else
            loadGre();
    });
}

void MagicNetworksPage::onRefreshIpsec()
{
    requireAccount();
    loadIpsec();
}

void MagicNetworksPage::onNewIpsec()
{
    requireAccount();
    TunnelDialog dlg(true, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->createIpsecTunnel(m_accountId, dlg.tunnel(), [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新建 IPsec 隧道失败: " + err);
        else
            loadIpsec();
    });
}

void MagicNetworksPage::onDeleteIpsec()
{
    const int row = m_ipsecTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_ipsecTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_ipsecTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 IPsec 隧道 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteIpsecTunnel(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 IPsec 隧道失败: " + err);
        else
            loadIpsec();
    });
}

void MagicNetworksPage::onRefreshPrefixes()
{
    requireAccount();
    loadPrefixes();
}

void MagicNetworksPage::onRefreshFirewall()
{
    requireAccount();
    loadFirewall();
}

void MagicNetworksPage::onAddFirewallRule()
{
    requireAccount();
    if (m_fwRulesetId.isEmpty()) {
        showError("请先刷新 Magic Firewall 以获取规则集 ID");
        return;
    }
    FirewallRuleDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->addMagicFirewallRule(m_accountId, m_fwRulesetId, dlg.rule(),
                                [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新增规则失败: " + err);
        else
            loadFirewall();
    });
}

void MagicNetworksPage::onDeleteFirewallRule()
{
    const int row = m_fwTable->currentRow();
    if (row < 0 || m_fwRulesetId.isEmpty())
        return;
    const QString id = m_fwTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_fwTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除规则 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteMagicFirewallRule(m_accountId, m_fwRulesetId, id,
                                   [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除规则失败: " + err);
        else
            loadFirewall();
    });
}

void MagicNetworksPage::onRefreshMonitoring()
{
    requireAccount();
    loadMonitoring();
}

void MagicNetworksPage::loadMesh()
{
    m_api->listMeshNodes(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 Mesh 节点失败: " + err);
            return;
        }
        const QJsonArray nodes = root.value("result").toArray();
        m_meshTable->setRowCount(nodes.size());
        QVector<MeshNodeInfo> mapNodes;
        for (int i = 0; i < nodes.size(); ++i) {
            const QJsonObject n = nodes.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_meshTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, n.value("name").toString());
            set(1, n.value("status").toString());
            set(2, n.value("tun_type").toString());
            set(3, n.value("created_at").toString().left(19));
            set(4, QString::number(n.value("connections").toArray().size()));
            m_meshTable->item(i, 0)->setData(Qt::UserRole, n.value("id").toString());
            mapNodes.append({n.value("name").toString(), n.value("status").toString(),
                             QString::number(n.value("connections").toArray().size())});
        }
        m_meshMap->setNodes(mapNodes);
        m_meshMap->setNote(QString("共 %1 个节点").arg(nodes.size()));
    });
    m_api->listDeviceRegistrations(m_accountId, [this](bool ok, const QJsonObject &root, const QString &) {
        QVector<MeshDeviceInfo> devices;
        if (ok) {
            const QJsonArray regs = root.value("result").toArray();
            for (const QJsonValue &v : regs) {
                const QJsonObject reg = v.toObject();
                const QString lastSeen = reg.value("last_seen_at").toString();
                const QDateTime t = QDateTime::fromString(lastSeen, Qt::ISODate);
                const bool online = t.isValid() && t.secsTo(QDateTime::currentDateTimeUtc()) < 86400;
                devices.append({reg.value("device").toObject().value("name").toString(),
                                reg.value("virtual_ipv4").toString(),
                                reg.value("virtual_ipv6").toString(),
                                lastSeen.left(19), online});
            }
        }
        m_meshMap->setDevices(devices);
    });
}

void MagicNetworksPage::loadRoutes()
{
    m_api->listTunnelRoutes(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载路由失败: " + err);
            return;
        }
        const QJsonArray routes = root.value("result").toArray();
        m_routeTable->setRowCount(routes.size());
        for (int i = 0; i < routes.size(); ++i) {
            const QJsonObject r = routes.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_routeTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, r.value("network").toString());
            set(1, r.value("comment").toString());
            set(2, r.value("tunnel_name").toString());
            set(3, r.value("tun_type").toString());
            set(4, r.value("virtual_network_name").toString());
            m_routeTable->item(i, 0)->setData(Qt::UserRole, r.value("id").toString());
        }
    });
}

void MagicNetworksPage::loadTunnelOptions()
{
    m_tunnelOptions.clear();
    m_api->listTunnels(m_accountId, [this](bool ok, const QJsonObject &root, const QString &) {
        if (!ok)
            return;
        const QJsonArray tunnels = root.value("result").toArray();
        for (const QJsonValue &v : tunnels)
            m_tunnelOptions.append({v.toObject().value("id").toString(), v.toObject().value("name").toString()});
    });
    m_api->listMeshNodes(m_accountId, [this](bool ok, const QJsonObject &root, const QString &) {
        if (!ok)
            return;
        const QJsonArray nodes = root.value("result").toArray();
        for (const QJsonValue &v : nodes)
            m_tunnelOptions.append({v.toObject().value("id").toString(), v.toObject().value("name").toString()});
    });
}

void MagicNetworksPage::onRefreshMesh()
{
    requireAccount();
    loadMesh();
}

void MagicNetworksPage::onNewMesh()
{
    requireAccount();
    MeshNodeDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->createMeshNode(m_accountId, dlg.body(), [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok)
            showError("新建 Mesh 节点失败: " + err);
        else {
            const QJsonObject r = root.value("result").toObject();
            auto *box = new QMessageBox(QMessageBox::Information, "Mesh 节点已创建",
                                        "节点 ID: " + r.value("id").toString() + "\n请在设备上用 Cloudflare One Client (warp-cli) 加入该节点。",
                                        QMessageBox::Ok, this);
            box->setAttribute(Qt::WA_DeleteOnClose);
            box->setTextInteractionFlags(Qt::TextSelectableByMouse);
            box->setWindowModality(Qt::WindowModal);
            box->show();
            loadMesh();
            loadTunnelOptions();
        }
    });
}

void MagicNetworksPage::onMeshToken()
{
    const int row = m_meshTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_meshTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_meshTable->item(row, 0)->text();
    m_api->getMeshNodeToken(m_accountId, id, [this, name](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("获取 Token 失败: " + err);
            return;
        }
        const QString token = root.value("result").toString();
        auto *box = new QMessageBox(QMessageBox::Information, "Mesh 节点 Token - " + name,
                                    token.isEmpty() ? "(空)" : token,
                                    QMessageBox::Ok, this);
        box->setAttribute(Qt::WA_DeleteOnClose);
        box->setTextInteractionFlags(Qt::TextSelectableByMouse);
        box->setWindowModality(Qt::WindowModal);
        box->show();
    });
}

void MagicNetworksPage::onDeleteMesh()
{
    const int row = m_meshTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_meshTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString name = m_meshTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 Mesh 节点 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteMeshNode(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 Mesh 节点失败: " + err);
        else {
            loadMesh();
            loadTunnelOptions();
        }
    });
}

void MagicNetworksPage::onRefreshRoutes()
{
    requireAccount();
    loadRoutes();
    loadTunnelOptions();
}

void MagicNetworksPage::onNewRoute()
{
    requireAccount();
    if (m_tunnelOptions.isEmpty())
        loadTunnelOptions();
    RouteDialog dlg(m_tunnelOptions, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    const QJsonObject body = dlg.route();
    if (body.value("network").toString().isEmpty() || body.value("tunnel_id").toString().isEmpty()) {
        showError("请填写网络 CIDR 并选择隧道");
        return;
    }
    m_api->createTunnelRoute(m_accountId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新建路由失败: " + err);
        else
            loadRoutes();
    });
}

void MagicNetworksPage::onDeleteRoute()
{
    const int row = m_routeTable->currentRow();
    if (row < 0)
        return;
    const QString id = m_routeTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString network = m_routeTable->item(row, 0)->text();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除路由 %1 ?").arg(network),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteTunnelRoute(m_accountId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除路由失败: " + err);
        else
            loadRoutes();
    });
}

void MagicNetworksPage::showError(const QString &msg)
{
    QMessageBox::warning(this, "联网 (Magic Networks)", msg);
}
