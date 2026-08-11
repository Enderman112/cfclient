#pragma once

#include <QWidget>
#include <QJsonObject>
#include <QVector>
#include <QPair>

class QTabWidget;
class QTableWidget;
class QLabel;
class MeshMapWidget;
class CFApi;

class MagicNetworksPage : public QWidget
{
    Q_OBJECT
public:
    explicit MagicNetworksPage(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void setAccount(const QString &accountId, const QString &accountName);
    void activate();

private slots:
    void onRefreshGre();
    void onNewGre();
    void onDeleteGre();
    void onRefreshIpsec();
    void onNewIpsec();
    void onDeleteIpsec();
    void onRefreshPrefixes();
    void onRefreshFirewall();
    void onAddFirewallRule();
    void onDeleteFirewallRule();
    void onRefreshMonitoring();
    void onRefreshMesh();
    void onNewMesh();
    void onMeshToken();
    void onDeleteMesh();
    void onRefreshRoutes();
    void onNewRoute();
    void onDeleteRoute();

private:
    void loadGre();
    void loadIpsec();
    void loadPrefixes();
    void loadFirewall();
    void loadMonitoring();
    void loadMesh();
    void loadRoutes();
    void loadTunnelOptions();
    void requireAccount();
    void showError(const QString &msg);

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QString m_accountId;
    QString m_accountName;
    QTabWidget *m_tabs;
    QTableWidget *m_greTable;
    QTableWidget *m_ipsecTable;
    QTableWidget *m_prefixTable;
    QTableWidget *m_fwTable;
    QTableWidget *m_meshTable;
    QTableWidget *m_routeTable;
    MeshMapWidget *m_meshMap;
    QLabel *m_monName;
    QLabel *m_monSampling;
    QLabel *m_monRouters;
    QString m_fwRulesetId;
    QVector<QPair<QString, QString>> m_tunnelOptions;
};
