#pragma once

#include <QWidget>

class QTabWidget;
class QTableWidget;
class CFApi;

class WorkersPage : public QWidget
{
    Q_OBJECT
public:
    explicit WorkersPage(CFApi *api, QWidget *parent = nullptr);

    void setLoggedIn(bool loggedIn);
    void setAccount(const QString &accountId, const QString &accountName);
    void activate();

private slots:
    void onRefreshWorkers();
    void onDeleteWorker();
    void onRefreshPages();
    void onDeletePages();

private:
    void loadWorkers();
    void loadPages();
    void requireAccount();
    void showError(const QString &msg);

    CFApi *m_api;
    bool m_loggedIn = false;
    bool m_loaded = false;
    QString m_accountId;
    QString m_accountName;
    QTabWidget *m_tabs;
    QTableWidget *m_workersTable;
    QTableWidget *m_pagesTable;
};
