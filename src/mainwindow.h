#pragma once

#include <QMainWindow>
#include "theme.h"

class QListWidget;
class QStackedWidget;
class QComboBox;
class QAction;
class CFApi;
class DomainPage;
class R2Page;
class ZeroTrustPage;
class MagicNetworksPage;
class WorkersPage;
class EmailRoutingPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onLoginAction();
    void onLogoutAction();
    void onMenuChanged();
    void onAccountChanged(int index);
    void onAddAccount();
    void onThemeTriggered(QAction *action);

private:
    void login(const QString &token);
    void loadAccount(const QString &token);
    void saveAccount(const QString &name, const QString &token);
    void refreshAccountCombo();
    void setupThemeMenu();
    void applyThemeMode(Theme::Mode mode);
    static Theme::Mode resolveThemeMode(const QString &name);
    void setStatus(const QString &msg);

    CFApi *m_api;
    QListWidget *m_menu;
    QStackedWidget *m_stack;
    QComboBox *m_accountCombo;
    DomainPage *m_domainPage;
    R2Page *m_r2Page;
    ZeroTrustPage *m_ztPage;
    MagicNetworksPage *m_magicPage;
    WorkersPage *m_workersPage;
    EmailRoutingPage *m_emailPage;
    QAction *m_darkAct;
    QAction *m_lightAct;
    QAction *m_systemAct;
    QString m_accountId;
    QString m_accountName;
    bool m_loggedIn = false;
};
