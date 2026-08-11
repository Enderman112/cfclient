#include "mainwindow.h"
#include "cfapi.h"
#include "logindialog.h"
#include "domainpage.h"
#include "r2page.h"
#include "zerotrustpage.h"
#include "magicnetworkspage.h"
#include "workerspage.h"
#include "emailroutingpage.h"
#include "keychainstore.h"

#include <QListWidget>
#include <QStackedWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QSettings>
#include <QJsonArray>
#include <QAction>
#include <QActionGroup>
#include <QStyleHints>
#include <QGuiApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_api(new CFApi(this))
    , m_menu(new QListWidget(this))
{
    setWindowTitle("Cloudflare 客户端");
    resize(1100, 700);

    auto *fileMenu = menuBar()->addMenu("账号");
    auto *loginAct = fileMenu->addAction("添加账号...");
    connect(loginAct, &QAction::triggered, this, &MainWindow::onLoginAction);
    auto *logoutAct = fileMenu->addAction("退出登录");
    connect(logoutAct, &QAction::triggered, this, &MainWindow::onLogoutAction);

    auto *sidebar = new QWidget(this);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(4, 4, 4, 4);
    auto *title = new QLabel("Cloudflare", sidebar);
    title->setObjectName("SidebarTitle");
    sideLayout->addWidget(title);
    m_accountCombo = new QComboBox(sidebar);
    sideLayout->addWidget(m_accountCombo);
    auto *btnAddAccount = new QPushButton("添加账号", sidebar);
    connect(btnAddAccount, &QPushButton::clicked, this, &MainWindow::onAddAccount);
    sideLayout->addWidget(btnAddAccount);
    m_menu->setObjectName("Sidebar");
    m_menu->setMinimumWidth(150);
    m_menu->setMaximumWidth(180);
    m_menu->addItems({"域名", "R2 存储桶", "Zero Trust", "联网 (Magic Networks)", "Workers / Pages", "Email 路由"});
    sideLayout->addWidget(m_menu, 1);

    m_stack = new QStackedWidget(this);
    m_domainPage = new DomainPage(m_api, m_stack);
    m_r2Page = new R2Page(m_api, m_stack);
    m_ztPage = new ZeroTrustPage(m_api, m_stack);
    m_magicPage = new MagicNetworksPage(m_api, m_stack);
    m_workersPage = new WorkersPage(m_api, m_stack);
    m_emailPage = new EmailRoutingPage(m_api, m_stack);
    m_stack->addWidget(m_domainPage);
    m_stack->addWidget(m_r2Page);
    m_stack->addWidget(m_ztPage);
    m_stack->addWidget(m_magicPage);
    m_stack->addWidget(m_workersPage);
    m_stack->addWidget(m_emailPage);

    setupThemeMenu();

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(sidebar);
    splitter->addWidget(m_stack);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    setCentralWidget(splitter);

    connect(m_menu, &QListWidget::currentRowChanged, this, &MainWindow::onMenuChanged);
    connect(m_accountCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onAccountChanged);
    m_menu->setCurrentRow(0);

    setStatus("就绪");

    QSettings s;
    const QStringList accounts = s.value("accounts").toStringList();
    m_accountCombo->blockSignals(true);
    for (const QString &name : accounts) {
        bool ok = false;
        const QString token = KeychainStore::load("cfclient", name, &ok);
        if (ok && !token.isEmpty())
            m_accountCombo->addItem(name, token);
    }
    m_accountCombo->blockSignals(false);
    if (m_accountCombo->count() > 0)
        login(m_accountCombo->itemData(0).toString());
    else
        onLoginAction();
}

void MainWindow::setupThemeMenu()
{
    auto *themeMenu = menuBar()->addMenu("外观");
    auto *group = new QActionGroup(this);
    m_darkAct = themeMenu->addAction("深色");
    m_lightAct = themeMenu->addAction("浅色");
    m_systemAct = themeMenu->addAction("跟随系统");
    for (QAction *a : {m_darkAct, m_lightAct, m_systemAct}) {
        a->setCheckable(true);
        group->addAction(a);
    }
    connect(group, &QActionGroup::triggered, this, &MainWindow::onThemeTriggered);

    QSettings s;
    const QString mode = s.value("theme", "dark").toString();
    QAction *checked = m_darkAct;
    if (mode == "light")
        checked = m_lightAct;
    else if (mode == "system")
        checked = m_systemAct;
    checked->setChecked(true);
    applyThemeMode(resolveThemeMode(mode));

    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
        QSettings s2;
        if (s2.value("theme", "dark").toString() == "system")
            applyThemeMode(resolveThemeMode("system"));
    });
}

Theme::Mode MainWindow::resolveThemeMode(const QString &name)
{
    if (name == "light")
        return Theme::Mode::Light;
    if (name == "system") {
        const auto scheme = QGuiApplication::styleHints()->colorScheme();
        return (scheme == Qt::ColorScheme::Dark) ? Theme::Mode::Dark : Theme::Mode::Light;
    }
    return Theme::Mode::Dark;
}

void MainWindow::applyThemeMode(Theme::Mode mode)
{
    Theme::apply(*qApp, mode);
    m_domainPage->refreshCharts();
    m_r2Page->refreshCharts();
}

void MainWindow::onThemeTriggered(QAction *action)
{
    QString name = "dark";
    if (action == m_lightAct)
        name = "light";
    else if (action == m_systemAct)
        name = "system";
    QSettings s;
    s.setValue("theme", name);
    applyThemeMode(resolveThemeMode(name));
}

void MainWindow::login(const QString &token)
{
    m_api->setToken(token);
    setStatus("正在验证 Token...");
    m_api->validateToken([this, token](bool ok, const QJsonObject &, const QString &err) {
        if (!ok) {
            QMessageBox::warning(this, "登录失败", "Token 无效或已过期: " + err);
            onLoginAction();
            return;
        }
        m_loggedIn = true;
        m_domainPage->setLoggedIn(true);
        m_r2Page->setLoggedIn(true);
        m_ztPage->setLoggedIn(true);
        m_magicPage->setLoggedIn(true);
        m_workersPage->setLoggedIn(true);
        m_emailPage->setLoggedIn(true);
        loadAccount(token);
    });
}

void MainWindow::loadAccount(const QString &token)
{
    setStatus("正在获取账号信息...");
    m_api->listAccounts([this, token](bool ok, const QJsonObject &root, const QString &err) {
        if (ok) {
            const QJsonArray arr = root.value("result").toArray();
            if (!arr.isEmpty()) {
                const QJsonObject a = arr.first().toObject();
                m_accountId = a.value("id").toString();
                m_accountName = a.value("name").toString();
            }
        }
        if (m_accountName.isEmpty())
            m_accountName = QStringLiteral("account");
        saveAccount(m_accountName, token);
        m_domainPage->setLoggedIn(true);
        m_r2Page->setAccount(m_accountId, m_accountName);
        m_ztPage->setAccount(m_accountId, m_accountName);
        m_magicPage->setAccount(m_accountId, m_accountName);
        m_workersPage->setAccount(m_accountId, m_accountName);
        m_emailPage->setAccount(m_accountId, m_accountName);
        refreshAccountCombo();
        setStatus(QString("账号: %1").arg(m_accountName));
        onMenuChanged();
    });
}

void MainWindow::saveAccount(const QString &name, const QString &token)
{
    KeychainStore::save("cfclient", name, token);
    QSettings s;
    QStringList accounts = s.value("accounts").toStringList();
    if (!accounts.contains(name))
        accounts.append(name);
    s.setValue("accounts", accounts);
}

void MainWindow::refreshAccountCombo()
{
    m_accountCombo->blockSignals(true);
    m_accountCombo->clear();
    QSettings s;
    const QStringList accounts = s.value("accounts").toStringList();
    for (const QString &name : accounts) {
        bool ok = false;
        const QString token = KeychainStore::load("cfclient", name, &ok);
        if (ok && !token.isEmpty())
            m_accountCombo->addItem(name, token);
    }
    const int idx = m_accountCombo->findText(m_accountName);
    if (idx >= 0)
        m_accountCombo->setCurrentIndex(idx);
    m_accountCombo->blockSignals(false);
}

void MainWindow::onAccountChanged(int index)
{
    if (index < 0)
        return;
    const QString token = m_accountCombo->itemData(index).toString();
    if (!token.isEmpty() && token != m_api->token())
        login(token);
}

void MainWindow::onAddAccount()
{
    onLoginAction();
}

void MainWindow::onMenuChanged()
{
    const int row = m_menu->currentRow();
    if (row < 0)
        return;
    m_stack->setCurrentIndex(row);
    switch (row) {
    case 1: m_r2Page->activate(); break;
    case 2: m_ztPage->activate(); break;
    case 3: m_magicPage->activate(); break;
    case 4: m_workersPage->activate(); break;
    case 5: m_emailPage->activate(); break;
    default: m_domainPage->activate(); break;
    }
}

void MainWindow::onLoginAction()
{
    LoginDialog dlg(m_api, this);
    if (dlg.exec() == QDialog::Accepted)
        login(dlg.token());
}

void MainWindow::onLogoutAction()
{
    m_api->setToken(QString());
    m_loggedIn = false;
    m_accountId.clear();
    m_accountName.clear();
    m_domainPage->setLoggedIn(false);
    m_r2Page->setLoggedIn(false);
    m_ztPage->setLoggedIn(false);
    m_magicPage->setLoggedIn(false);
    m_workersPage->setLoggedIn(false);
    m_emailPage->setLoggedIn(false);
    setStatus("已退出登录");
}

void MainWindow::setStatus(const QString &msg)
{
    statusBar()->showMessage(msg);
}
