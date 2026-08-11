#pragma once

#include <QWidget>
#include <QJsonObject>

class QTabWidget;
class QTableWidget;
class CFApi;

class ZeroTrustPage : public QWidget
{
    Q_OBJECT
public:
    explicit ZeroTrustPage(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void setAccount(const QString &accountId, const QString &accountName);
    void activate();

private slots:
    void onRefreshApps();
    void onNewApp();
    void onDeleteApp();
    void onViewPolicies();
    void onRefreshTokens();
    void onNewToken();
    void onRotateToken();
    void onDeleteToken();
    void onRefreshTunnels();
    void onNewTunnel();
    void onDeleteTunnel();
    void onRefreshDevices();
    void onRevokeDevice();
    void onDeleteDevice();
    void onRefreshUsers();
    void onViewUserSessions();
    void onDeleteUser();

private:
    void loadApps();
    void loadTokens();
    void loadTunnels();
    void loadDevices();
    void loadUsers();
    void showError(const QString &msg);
    void showSecret(const QString &title, const QJsonObject &result);
    void requireAccount();

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QString m_accountId;
    QString m_accountName;
    QTabWidget *m_tabs;
    QTableWidget *m_appsTable;
    QTableWidget *m_tokensTable;
    QTableWidget *m_tunnelsTable;
    QTableWidget *m_devicesTable;
    QTableWidget *m_usersTable;
};
