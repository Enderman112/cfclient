#include "mainwindow.h"
#include "cfapi.h"
#include "logindialog.h"
#include "domainpage.h"
#include "r2page.h"
#include "zerotrustpage.h"
#include "magicnetworkspage.h"

#include <QListWidget>
#include <QStackedWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QSettings>
#include <QJsonArray>
#include <QAction>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_api(new CFApi(this))
    , m_menu(new QListWidget(this))
{
    setWindowTitle("Cloudflare 客户端");
    resize(1100, 700);

    auto *fileMenu = menuBar()->addMenu("账号");
    auto *loginAct = fileMenu->addAction("切换账号...");
    connect(loginAct, &QAction::triggered, this, &MainWindow::onLoginAction);
    auto *logoutAct = fileMenu->addAction("退出登录");
    connect(logoutAct, &QAction::triggered, this, &MainWindow::onLogoutAction);

    auto *sidebar = new QWidget(this);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(4, 4, 4, 4);
    auto *title = new QLabel("Cloudflare", sidebar);
    title->setStyleSheet("font-weight: bold; font-size: 15px; padding: 4px;");
    sideLayout->addWidget(title);
    m_menu->setMinimumWidth(150);
    m_menu->setMaximumWidth(180);
    m_menu->addItems({"域名", "R2 存储桶", "Zero Trust", "联网 (Magic Networks)"});
    sideLayout->addWidget(m_menu, 1);

    m_stack = new QStackedWidget(this);
    m_domainPage = new DomainPage(m_api, m_stack);
    m_r2Page = new R2Page(m_api, m_stack);
    m_ztPage = new ZeroTrustPage(m_api, m_stack);
    m_magicPage = new MagicNetworksPage(m_api, m_stack);
    m_stack->addWidget(m_domainPage);
    m_stack->addWidget(m_r2Page);
    m_stack->addWidget(m_ztPage);
    m_stack->addWidget(m_magicPage);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(sidebar);
    splitter->addWidget(m_stack);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    setCentralWidget(splitter);

    connect(m_menu, &QListWidget::currentRowChanged, this, &MainWindow::onMenuChanged);
    m_menu->setCurrentRow(0);

    setStatus("就绪");

    QSettings s;
    const QString saved = s.value("api_token").toString();
    if (!saved.isEmpty())
        login(saved);
    else
        onLoginAction();
}

void MainWindow::login(const QString &token)
{
    m_api->setToken(token);
    setStatus("正在验证 Token...");
    m_api->validateToken([this, token](bool ok, const QJsonObject &, const QString &err) {
        if (!ok) {
            QSettings s;
            s.remove("api_token");
            QMessageBox::warning(this, "登录失败", "Token 无效或已过期: " + err);
            onLoginAction();
            return;
        }
        QSettings s;
        s.setValue("api_token", token);
        m_loggedIn = true;
        m_domainPage->setLoggedIn(true);
        m_r2Page->setLoggedIn(true);
        m_ztPage->setLoggedIn(true);
        m_magicPage->setLoggedIn(true);
        loadAccount();
    });
}

void MainWindow::loadAccount()
{
    setStatus("正在获取账号信息...");
    m_api->listAccounts([this](bool ok, const QJsonObject &root, const QString &err) {
        if (ok) {
            const QJsonArray arr = root.value("result").toArray();
            if (!arr.isEmpty()) {
                const QJsonObject a = arr.first().toObject();
                m_accountId = a.value("id").toString();
                m_accountName = a.value("name").toString();
            }
        }
        m_domainPage->setLoggedIn(true);
        m_r2Page->setAccount(m_accountId, m_accountName);
        m_ztPage->setAccount(m_accountId, m_accountName);
        m_magicPage->setAccount(m_accountId, m_accountName);
        if (!m_accountId.isEmpty())
            setStatus(QString("账号: %1").arg(m_accountName));
        else
            setStatus("未能获取账号 ID (R2 / Zero Trust / 联网 可能不可用): " + err);
        onMenuChanged();
    });
}

void MainWindow::onMenuChanged()
{
    const int row = m_menu->currentRow();
    if (row < 0)
        return;
    m_stack->setCurrentIndex(row);
    switch (row) {
    case 1:
        m_r2Page->activate();
        break;
    case 2:
        m_ztPage->activate();
        break;
    case 3:
        m_magicPage->activate();
        break;
    default:
        m_domainPage->activate();
        break;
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
    QSettings s;
    s.remove("api_token");
    m_api->setToken(QString());
    m_loggedIn = false;
    m_accountId.clear();
    m_accountName.clear();
    m_domainPage->setLoggedIn(false);
    m_r2Page->setLoggedIn(false);
    m_ztPage->setLoggedIn(false);
    m_magicPage->setLoggedIn(false);
    setStatus("已退出登录");
    onLoginAction();
}

void MainWindow::setStatus(const QString &msg)
{
    statusBar()->showMessage(msg);
}
