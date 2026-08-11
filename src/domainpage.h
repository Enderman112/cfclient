#pragma once

#include <QWidget>
#include <QJsonObject>

class QListWidget;
class QTabWidget;
class QLabel;
class QTableWidget;
class QCheckBox;
class QComboBox;
class QPushButton;
class QLineEdit;
class QChartView;
class CFApi;

class DomainPage : public QWidget
{
    Q_OBJECT
public:
    explicit DomainPage(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void activate();
    void refreshCharts();

private slots:
    void onZoneChanged();
    void onRefreshZones();
    void onRefreshOverview();
    void onPauseToggle();
    void onActivationCheck();
    void onPurgeEverything();
    void onPurgeFiles();
    void onPurgePrefixes();
    void onPurgeHosts();
    void onRefreshDns();
    void onAddDns();
    void onEditDns();
    void onDeleteDns();
    void onExportDns();
    void onImportDns();
    void onAttackToggled(bool on);
    void onDevModeToggled(bool on);
    void onRefreshSettings();

private:
    void loadZones();
    void loadZoneSettings(const QString &zoneId);
    void loadAnalytics();
    void applyDnsFilter();
    void buildPie();
    void applySetting(const QString &settingId, const QJsonValue &value);
    void showError(const QString &msg);

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QListWidget *m_zoneList;
    QTabWidget *m_tabs;
    QLabel *m_overviewName;
    QLabel *m_overviewStatus;
    QLabel *m_overviewPlan;
    QLabel *m_overviewNs;
    QLabel *m_overviewCreated;
    QLabel *m_overviewActivated;
    QLabel *m_overviewPaused;
    QPushButton *m_pauseBtn;
    QLabel *m_zoneChartLabel;
    QChartView *m_zoneChartView;
    QChartView *m_pieChartView;
    QComboBox *m_metricCombo;
    QComboBox *m_rangeCombo;
    QComboBox *m_pieCombo;
    QVector<QPair<QString, double>> m_statusPie;
    QVector<QPair<QString, double>> m_countryPie;
    QLineEdit *m_purgeUrls;
    QLineEdit *m_purgePrefixes;
    QLineEdit *m_purgeHosts;
    QLineEdit *m_dnsSearch;
    QComboBox *m_dnsTypeFilter;
    QVector<QJsonObject> m_dnsRecords;
    QTableWidget *m_dnsTable;
    QCheckBox *m_attackToggle;
    QCheckBox *m_devToggle;
    QLabel *m_attackNote;
    QLabel *m_devNote;
    QComboBox *m_sslCombo;
    QCheckBox *m_httpsToggle;
    QCheckBox *m_http3Toggle;
    QCheckBox *m_brotliToggle;
    QCheckBox *m_ipv6Toggle;
    QCheckBox *m_wafToggle;
    QComboBox *m_cacheTtlCombo;
    QString m_currentZoneId;
    QString m_lastSecurityLevel = "medium";
    bool m_loadingSettings = false;
};
