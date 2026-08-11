#include "workerspage.h"
#include "cfapi.h"

#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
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

} // namespace

WorkersPage::WorkersPage(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tabs = new QTabWidget(this);

    auto *btnWRefresh = new QPushButton("刷新", this);
    auto *btnWDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_workersTable, {"名称", "创建时间", "修改时间"},
                           {btnWRefresh, btnWDel}),
                   "Workers 脚本");
    connect(btnWRefresh, &QPushButton::clicked, this, &WorkersPage::onRefreshWorkers);
    connect(btnWDel, &QPushButton::clicked, this, &WorkersPage::onDeleteWorker);

    auto *btnPRefresh = new QPushButton("刷新", this);
    auto *btnPDel = new QPushButton("删除", this);
    m_tabs->addTab(makeTab(m_tabs, &m_pagesTable, {"名称", "子域", "域名", "状态", "创建时间"},
                           {btnPRefresh, btnPDel}),
                   "Pages 项目");
    connect(btnPRefresh, &QPushButton::clicked, this, &WorkersPage::onRefreshPages);
    connect(btnPDel, &QPushButton::clicked, this, &WorkersPage::onDeletePages);

    layout->addWidget(m_tabs);
}

void WorkersPage::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_workersTable->setRowCount(0);
        m_pagesTable->setRowCount(0);
    }
}

void WorkersPage::setAccount(const QString &accountId, const QString &accountName)
{
    m_accountId = accountId;
    m_accountName = accountName;
}

void WorkersPage::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        if (m_accountId.isEmpty()) {
            showError("未获取到账号 ID，无法加载 Workers / Pages");
            return;
        }
        loadWorkers();
        loadPages();
    }
}

void WorkersPage::requireAccount()
{
    if (m_accountId.isEmpty())
        showError("未获取到账号 ID");
}

void WorkersPage::loadWorkers()
{
    m_api->listWorkers(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 Workers 失败: " + err);
            return;
        }
        const QJsonArray scripts = root.value("result").toArray();
        m_workersTable->setRowCount(scripts.size());
        for (int i = 0; i < scripts.size(); ++i) {
            const QJsonObject s = scripts.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_workersTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, s.value("id").toString());
            set(1, s.value("created_on").toString().left(19));
            set(2, s.value("modified_on").toString().left(19));
            m_workersTable->item(i, 0)->setData(Qt::UserRole, s.value("id").toString());
        }
    });
}

void WorkersPage::loadPages()
{
    m_api->listPagesProjects(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 Pages 项目失败: " + err);
            return;
        }
        const QJsonArray projects = root.value("result").toArray();
        m_pagesTable->setRowCount(projects.size());
        for (int i = 0; i < projects.size(); ++i) {
            const QJsonObject p = projects.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_pagesTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, p.value("name").toString());
            set(1, p.value("subdomain").toString());
            const QJsonArray domains = p.value("domains").toArray();
            QStringList list;
            for (const QJsonValue &v : domains)
                list << v.toString();
            set(2, list.join(", "));
            set(3, p.value("production_deployment").toObject().value("status").toString());
            set(4, p.value("created_on").toString().left(19));
            m_pagesTable->item(i, 0)->setData(Qt::UserRole, p.value("name").toString());
        }
    });
}

void WorkersPage::onRefreshWorkers()
{
    requireAccount();
    loadWorkers();
}

void WorkersPage::onDeleteWorker()
{
    const int row = m_workersTable->currentRow();
    if (row < 0)
        return;
    const QString name = m_workersTable->item(row, 0)->data(Qt::UserRole).toString();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 Worker 脚本 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteWorker(m_accountId, name, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 Worker 失败: " + err);
        else
            loadWorkers();
    });
}

void WorkersPage::onRefreshPages()
{
    requireAccount();
    loadPages();
}

void WorkersPage::onDeletePages()
{
    const int row = m_pagesTable->currentRow();
    if (row < 0)
        return;
    const QString name = m_pagesTable->item(row, 0)->data(Qt::UserRole).toString();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除 Pages 项目 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deletePagesProject(m_accountId, name, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除 Pages 项目失败: " + err);
        else
            loadPages();
    });
}

void WorkersPage::showError(const QString &msg)
{
    QMessageBox::warning(this, "Workers / Pages", msg);
}
