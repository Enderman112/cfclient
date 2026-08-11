#include "r2page.h"
#include "cfapi.h"
#include "chartutil.h"

#include <QListWidget>
#include <QTabWidget>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QDateTime>
#include <QDate>
#include <QMap>
#include <QtCharts/QChartView>

R2Page::R2Page(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
    , m_bucketList(new QListWidget(this))
{
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(4, 4, 4, 4);
    auto *leftTitle = new QLabel("R2 存储桶", leftPanel);
    leftTitle->setStyleSheet("font-weight: bold;");
    leftLayout->addWidget(leftTitle);
    m_bucketList->setMinimumWidth(200);
    leftLayout->addWidget(m_bucketList, 1);
    auto *btnRefresh = new QPushButton("刷新列表", leftPanel);
    connect(btnRefresh, &QPushButton::clicked, this, &R2Page::onRefreshBuckets);
    leftLayout->addWidget(btnRefresh);
    auto *btnNew = new QPushButton("新建存储桶", leftPanel);
    connect(btnNew, &QPushButton::clicked, this, &R2Page::onNewBucket);
    leftLayout->addWidget(btnNew);
    auto *btnDel = new QPushButton("删除存储桶", leftPanel);
    connect(btnDel, &QPushButton::clicked, this, &R2Page::onDeleteBucket);
    leftLayout->addWidget(btnDel);

    m_tabs = new QTabWidget(this);

    auto *detailPage = new QWidget(m_tabs);
    auto *detailLayout = new QVBoxLayout(detailPage);
    auto *form = new QFormLayout;
    m_detailName = new QLabel("-", detailPage);
    m_detailCreated = new QLabel("-", detailPage);
    m_detailLocation = new QLabel("-", detailPage);
    m_detailClass = new QLabel("-", detailPage);
    m_detailJurisdiction = new QLabel("-", detailPage);
    form->addRow("名称:", m_detailName);
    form->addRow("创建时间:", m_detailCreated);
    form->addRow("区域:", m_detailLocation);
    form->addRow("存储类:", m_detailClass);
    form->addRow("管辖区:", m_detailJurisdiction);
    detailLayout->addLayout(form);
    detailLayout->addStretch();
    m_tabs->addTab(detailPage, "概览");

    auto *objPage = new QWidget(m_tabs);
    auto *objLayout = new QVBoxLayout(objPage);
    auto *objBtns = new QHBoxLayout;
    auto *btnObjRefresh = new QPushButton("刷新", objPage);
    auto *btnUpload = new QPushButton("上传", objPage);
    auto *btnDownload = new QPushButton("下载", objPage);
    auto *btnObjDel = new QPushButton("删除", objPage);
    objBtns->addWidget(btnObjRefresh);
    objBtns->addWidget(btnUpload);
    objBtns->addWidget(btnDownload);
    objBtns->addWidget(btnObjDel);
    objBtns->addStretch();
    objLayout->addLayout(objBtns);
    m_objTable = new QTableWidget(0, 5, objPage);
    m_objTable->setHorizontalHeaderLabels({"名称", "大小", "修改时间", "类型", "存储类"});
    m_objTable->horizontalHeader()->setStretchLastSection(true);
    m_objTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_objTable->verticalHeader()->setVisible(false);
    m_objTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_objTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_objTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    objLayout->addWidget(m_objTable, 1);
    connect(btnObjRefresh, &QPushButton::clicked, this, &R2Page::onRefreshObjects);
    connect(btnUpload, &QPushButton::clicked, this, &R2Page::onUploadObject);
    connect(btnDownload, &QPushButton::clicked, this, &R2Page::onDownloadObject);
    connect(btnObjDel, &QPushButton::clicked, this, &R2Page::onDeleteObject);
    connect(m_objTable, &QTableWidget::doubleClicked, this, &R2Page::onDownloadObject);
    m_tabs->addTab(objPage, "对象");

    auto *metricPage = new QWidget(m_tabs);
    auto *metricLayout = new QVBoxLayout(metricPage);
    auto *storageBox = new QGroupBox("存储概览", metricPage);
    auto *storageForm = new QFormLayout(storageBox);
    m_metricObjects = new QLabel("-", metricPage);
    m_metricSize = new QLabel("-", metricPage);
    storageForm->addRow("对象数:", m_metricObjects);
    storageForm->addRow("数据量:", m_metricSize);
    metricLayout->addWidget(storageBox);
    auto *opsBox = new QGroupBox("操作量 (近 14 天)", metricPage);
    auto *opsLayout = new QVBoxLayout(opsBox);
    m_metricsChartLabel = new QLabel("选择存储桶后显示指标", metricPage);
    m_metricsChartLabel->setWordWrap(true);
    m_metricsChartView = new QChartView(metricPage);
    m_metricsChartView->setRenderHint(QPainter::Antialiasing);
    opsLayout->addWidget(m_metricsChartLabel);
    opsLayout->addWidget(m_metricsChartView, 1);
    metricLayout->addWidget(opsBox, 1);
    auto *btnMetrics = new QPushButton("刷新指标", metricPage);
    connect(btnMetrics, &QPushButton::clicked, this, &R2Page::loadMetrics);
    metricLayout->addWidget(btnMetrics);
    m_tabs->addTab(metricPage, "指标");

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(leftPanel);
    splitter->addWidget(m_tabs);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(splitter);

    connect(m_bucketList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *cur, QListWidgetItem *) {
        if (cur)
            onBucketChanged();
    });
}

void R2Page::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_bucketList->clear();
        m_currentBucket.clear();
        m_objTable->setRowCount(0);
        m_detailName->setText("-");
        m_detailCreated->setText("-");
        m_detailLocation->setText("-");
        m_detailClass->setText("-");
        m_detailJurisdiction->setText("-");
        m_metricObjects->setText("-");
        m_metricSize->setText("-");
        m_metricsChartLabel->setText("选择存储桶后显示指标");
        if (auto *old = m_metricsChartView->chart())
            old->deleteLater();
        m_metricsChartView->setChart(new QChart);
    }
}

void R2Page::setAccount(const QString &accountId, const QString &accountName)
{
    m_accountId = accountId;
    m_accountName = accountName;
}

void R2Page::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        if (m_accountId.isEmpty())
            showError("未获取到账号 ID，无法加载 R2 存储桶");
        else
            loadBuckets();
    }
}

void R2Page::refreshCharts()
{
    loadMetrics();
}

QString R2Page::currentBucket() const
{
    auto *item = m_bucketList->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void R2Page::loadBuckets()
{
    m_bucketList->clear();
    m_api->listR2Buckets(m_accountId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_loaded = false;
            showError("加载存储桶失败: " + err);
            return;
        }
        const QJsonArray buckets = root.value("result").toObject().value("buckets").toArray();
        for (const QJsonValue &v : buckets) {
            const QJsonObject b = v.toObject();
            auto *item = new QListWidgetItem(b.value("name").toString());
            item->setData(Qt::UserRole, b.value("name").toString());
            m_bucketList->addItem(item);
        }
        if (m_bucketList->count() > 0)
            m_bucketList->setCurrentRow(0);
    });
}

void R2Page::onBucketChanged()
{
    m_currentBucket = currentBucket();
    if (m_currentBucket.isEmpty())
        return;
    loadBucketDetail();
    loadObjects();
    loadMetrics();
}

void R2Page::loadMetrics()
{
    if (m_currentBucket.isEmpty() || m_accountId.isEmpty())
        return;
    const QDateTime end(QDate::currentDate().addDays(1), QTime(0, 0), Qt::UTC);
    const QDateTime start = end.addDays(-15);
    const QString startIso = start.toString(Qt::ISODateWithMs);
    const QString endIso = end.toString(Qt::ISODateWithMs);

    const QString storageQuery = QString(
        "{ viewer { accounts(filter: { accountTag: \"%1\" }) {"
        " r2StorageAdaptiveGroups(limit: 1,"
        " filter: { bucketName: \"%2\", datetime_geq: \"%3\", datetime_lt: \"%4\" },"
        " orderBy: [datetime_DESC]) {"
        " max { objectCount uploadCount payloadSize metadataSize }"
        " dimensions { datetime } } } } }")
        .arg(m_accountId, m_currentBucket, startIso, endIso);
    m_api->graphql(storageQuery, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_metricObjects->setText("获取失败");
            m_metricSize->setText(err);
            return;
        }
        const QJsonArray accs = root.value("data").toObject().value("viewer").toObject().value("accounts").toArray();
        if (accs.isEmpty()) {
            m_metricObjects->setText("-");
            m_metricSize->setText("-");
            return;
        }
        const QJsonArray groups = accs.first().toObject().value("r2StorageAdaptiveGroups").toArray();
        if (groups.isEmpty()) {
            m_metricObjects->setText("0");
            m_metricSize->setText("0 B");
            return;
        }
        const QJsonObject max = groups.first().toObject().value("max").toObject();
        m_metricObjects->setText(QString::number(max.value("objectCount").toDouble()));
        m_metricSize->setText(humanSize(max.value("payloadSize").toDouble()));
    });

    const QString opsQuery = QString(
        "{ viewer { accounts(filter: { accountTag: \"%1\" }) {"
        " r2OperationsAdaptiveGroups(limit: 5000,"
        " filter: { datetime_geq: \"%2\", datetime_lt: \"%3\", bucketName: \"%4\" }) {"
        " dimensions { datetime actionType }"
        " sum { requests } } } } }")
        .arg(m_accountId, startIso, endIso, m_currentBucket);
    m_metricsChartLabel->setText("正在加载操作量...");
    m_api->graphql(opsQuery, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_metricsChartLabel->setText("操作量加载失败: " + err);
            return;
        }
        const QJsonArray accs = root.value("data").toObject().value("viewer").toObject().value("accounts").toArray();
        if (accs.isEmpty()) {
            m_metricsChartLabel->setText("无操作数据");
            return;
        }
        const QJsonArray groups = accs.first().toObject().value("r2OperationsAdaptiveGroups").toArray();
        QMap<QDate, QPair<double, double>> byDay;
        for (const QJsonValue &g : groups) {
            const QJsonObject go = g.toObject();
            const QJsonObject dims = go.value("dimensions").toObject();
            const QDateTime t = QDateTime::fromString(dims.value("datetime").toString(), Qt::ISODate);
            const QString action = dims.value("actionType").toString();
            const double req = go.value("sum").toObject().value("requests").toDouble();
            const bool isRead = action.startsWith("Get") || action.startsWith("Head") || action.startsWith("List");
            auto &slot = byDay[t.date()];
            if (isRead)
                slot.first += req;
            else
                slot.second += req;
        }
        QVector<qint64> times;
        QVector<double> reads, writes;
        for (auto it = byDay.constBegin(); it != byDay.constEnd(); ++it) {
            times.append(QDateTime(it.key(), QTime(0, 0)).toMSecsSinceEpoch());
            reads.append(it.value().first);
            writes.append(it.value().second);
        }
        if (times.isEmpty()) {
            m_metricsChartLabel->setText("近 14 天没有操作数据");
            return;
        }
        m_metricsChartLabel->clear();
        auto *old = m_metricsChartView->chart();
        m_metricsChartView->setChart(makeLineChart("近 14 天操作量 (读 / 写)", times,
                                                   {"读取", "写入"}, {reads, writes},
                                                   "日期", "请求次数", "MM-dd"));
        if (old)
            old->deleteLater();
    });
}

void R2Page::loadBucketDetail()
{
    m_api->getR2Bucket(m_accountId, m_currentBucket, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_detailName->setText("获取失败: " + err);
            return;
        }
        const QJsonObject b = root.value("result").toObject();
        m_detailName->setText(b.value("name").toString());
        m_detailCreated->setText(b.value("creation_date").toString());
        m_detailLocation->setText(b.value("location").toString());
        m_detailClass->setText(b.value("storage_class").toString());
        m_detailJurisdiction->setText(b.value("jurisdiction").toString());
    });
}

void R2Page::loadObjects()
{
    m_objTable->setRowCount(0);
    m_api->listR2Objects(m_accountId, m_currentBucket, QString(), [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载对象失败: " + err);
            return;
        }
        const QJsonArray objs = root.value("result").toArray();
        m_objTable->setRowCount(objs.size());
        for (int i = 0; i < objs.size(); ++i) {
            const QJsonObject o = objs.at(i).toObject();
            auto set = [this, i](int col, const QString &text) {
                m_objTable->setItem(i, col, new QTableWidgetItem(text));
            };
            set(0, o.value("key").toString());
            set(1, humanSize(o.value("size").toDouble()));
            set(2, o.value("last_modified").toString().left(19));
            set(3, o.value("http_metadata").toObject().value("contentType").toString());
            set(4, o.value("storage_class").toString());
            m_objTable->item(i, 0)->setData(Qt::UserRole, o.value("key").toString());
        }
    });
}

void R2Page::onRefreshBuckets()
{
    loadBuckets();
}

void R2Page::onNewBucket()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, "新建存储桶", "存储桶名称 (小写字母、数字、连字符):", QLineEdit::Normal, QString(), &ok);
    if (!ok || name.isEmpty())
        return;
    m_api->createR2Bucket(m_accountId, name.trimmed(), [this](bool ok2, const QJsonObject &, const QString &err) {
        if (!ok2)
            showError("新建存储桶失败: " + err);
        else
            loadBuckets();
    });
}

void R2Page::onDeleteBucket()
{
    const QString name = currentBucket();
    if (name.isEmpty())
        return;
    const auto ret = QMessageBox::question(this, "确认删除",
                                           QString("确定删除存储桶 %1 ?\n注意：存储桶必须为空才能删除。").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteR2Bucket(m_accountId, name, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除存储桶失败: " + err);
        else
            loadBuckets();
    });
}

void R2Page::onRefreshObjects()
{
    if (!m_currentBucket.isEmpty())
        loadObjects();
}

void R2Page::onUploadObject()
{
    if (m_currentBucket.isEmpty())
        return;
    const QString filePath = QFileDialog::getOpenFileName(this, "选择要上传的文件");
    if (filePath.isEmpty())
        return;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        showError("无法打开文件: " + filePath);
        return;
    }
    const QByteArray data = f.readAll();
    f.close();
    const QString key = QFileInfo(filePath).fileName();
    const QString suffix = QFileInfo(filePath).suffix().toLower();
    QString contentType = "application/octet-stream";
    if (suffix == "txt" || suffix == "md" || suffix == "json" || suffix == "xml" || suffix == "csv")
        contentType = "text/plain";
    else if (suffix == "html" || suffix == "htm")
        contentType = "text/html";
    else if (suffix == "css")
        contentType = "text/css";
    else if (suffix == "js")
        contentType = "application/javascript";
    else if (suffix == "png")
        contentType = "image/png";
    else if (suffix == "jpg" || suffix == "jpeg")
        contentType = "image/jpeg";
    else if (suffix == "gif")
        contentType = "image/gif";
    else if (suffix == "svg")
        contentType = "image/svg+xml";
    else if (suffix == "pdf")
        contentType = "application/pdf";
    else if (suffix == "zip")
        contentType = "application/zip";

    m_api->uploadR2Object(m_accountId, m_currentBucket, key, data, contentType,
                          [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("上传失败: " + err);
        else
            loadObjects();
    });
}

void R2Page::onDownloadObject()
{
    const int row = m_objTable->currentRow();
    if (row < 0)
        return;
    const QString key = m_objTable->item(row, 0)->data(Qt::UserRole).toString();
    const QString savePath = QFileDialog::getSaveFileName(this, "保存对象", QFileInfo(key).fileName());
    if (savePath.isEmpty())
        return;
    m_api->downloadR2Object(m_accountId, m_currentBucket, key, [this, savePath](bool ok, const QByteArray &data, const QString &err) {
        if (!ok) {
            showError("下载失败: " + err);
            return;
        }
        QFile f(savePath);
        if (!f.open(QIODevice::WriteOnly)) {
            showError("无法写入文件: " + savePath);
            return;
        }
        f.write(data);
        f.close();
        QMessageBox::information(this, "下载完成", QString("已保存到 %1 (%2 字节)").arg(savePath).arg(data.size()));
    });
}

void R2Page::onDeleteObject()
{
    const int row = m_objTable->currentRow();
    if (row < 0)
        return;
    const QString key = m_objTable->item(row, 0)->data(Qt::UserRole).toString();
    const auto ret = QMessageBox::question(this, "确认删除", QString("确定删除对象 %1 ?").arg(key),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteR2Object(m_accountId, m_currentBucket, key, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除对象失败: " + err);
        else
            loadObjects();
    });
}

QString R2Page::humanSize(qint64 bytes)
{
    if (bytes < 1024)
        return QString::number(bytes) + " B";
    if (bytes < 1024 * 1024)
        return QString::number(bytes / 1024.0, 'f', 1) + " KB";
    if (bytes < 1024LL * 1024 * 1024)
        return QString::number(bytes / (1024.0 * 1024), 'f', 1) + " MB";
    return QString::number(bytes / (1024.0 * 1024 * 1024), 'f', 1) + " GB";
}

void R2Page::showError(const QString &msg)
{
    QMessageBox::warning(this, "R2 存储桶", msg);
}
