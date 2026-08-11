#pragma once

#include <QWidget>
#include <QJsonObject>

class QTabWidget;
class QTableWidget;
class QLabel;
class QCheckBox;
class QComboBox;
class CFApi;

class EmailRoutingPage : public QWidget
{
    Q_OBJECT
public:
    explicit EmailRoutingPage(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void setAccount(const QString &accountId, const QString &accountName);
    void activate();

private slots:
    void onZoneChanged();
    void onRefreshStatus();
    void onToggleEnable(bool on);
    void onRefreshRules();
    void onNewRule();
    void onDeleteRule();
    void onRefreshAddresses();
    void onNewAddress();
    void onDeleteAddress();

private:
    void loadZones();
    void loadStatus();
    void loadRules();
    void loadAddresses();
    void requireZone();
    void showError(const QString &msg);

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QString m_accountId;
    QString m_accountName;
    QString m_currentZoneId;
    QTabWidget *m_tabs;
    QComboBox *m_zoneCombo;
    QLabel *m_enabledLabel;
    QCheckBox *m_enableToggle;
    QTableWidget *m_rulesTable;
    QTableWidget *m_addressTable;
};
