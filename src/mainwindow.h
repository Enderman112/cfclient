#pragma once

#include <QMainWindow>

class QListWidget;
class QStackedWidget;
class CFApi;
class DomainPage;
class R2Page;
class ZeroTrustPage;
class MagicNetworksPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onLoginAction();
    void onLogoutAction();
    void onMenuChanged();

private:
    void login(const QString &token);
    void loadAccount();
    void setStatus(const QString &msg);

    CFApi *m_api;
    QListWidget *m_menu;
    QStackedWidget *m_stack;
    DomainPage *m_domainPage;
    R2Page *m_r2Page;
    ZeroTrustPage *m_ztPage;
    MagicNetworksPage *m_magicPage;
    QString m_accountId;
    QString m_accountName;
    bool m_loggedIn = false;
};
