#pragma once

#include <QWidget>
#include <QJsonObject>

class QListWidget;
class QTabWidget;
class QLabel;
class QTableWidget;
class QChartView;
class CFApi;

class R2Page : public QWidget
{
    Q_OBJECT
public:
    explicit R2Page(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void setAccount(const QString &accountId, const QString &accountName);
    void activate();
    void refreshCharts();

private slots:
    void onBucketChanged();
    void onRefreshBuckets();
    void onNewBucket();
    void onDeleteBucket();
    void onRefreshObjects();
    void onUploadObject();
    void onDownloadObject();
    void onDeleteObject();

private:
    void loadBuckets();
    void loadBucketDetail();
    void loadObjects();
    void loadMetrics();
    void showError(const QString &msg);
    QString currentBucket() const;
    static QString humanSize(qint64 bytes);

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QString m_accountId;
    QString m_accountName;
    QListWidget *m_bucketList;
    QTabWidget *m_tabs;
    QLabel *m_detailName;
    QLabel *m_detailCreated;
    QLabel *m_detailLocation;
    QLabel *m_detailClass;
    QLabel *m_detailJurisdiction;
    QLabel *m_metricObjects;
    QLabel *m_metricSize;
    QLabel *m_metricsChartLabel;
    QChartView *m_metricsChartView;
    QTableWidget *m_objTable;
    QString m_currentBucket;
};
