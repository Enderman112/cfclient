#include "domainpage.h"
#include "cfapi.h"
#include "dnsrecorddialog.h"
#include "chartutil.h"

#include <QListWidget>
#include <QTabWidget>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QCheckBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QJsonArray>
#include <QRegularExpression>
#include <QDateTime>
#include <QDate>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QtCharts/QChartView>
#include <QAction>
#include <memory>
#include <algorithm>

DomainPage::DomainPage(CFApi *api, QWidget *parent)
    : QWidget(parent)
    , m_api(api)
    , m_zoneList(new QListWidget(this))
{
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(4, 4, 4, 4);
    auto *leftTitle = new QLabel("活跃域名", leftPanel);
    leftTitle->setStyleSheet("font-weight: bold;");
    leftLayout->addWidget(leftTitle);
    m_zoneList->setMinimumWidth(220);
    leftLayout->addWidget(m_zoneList, 1);
    auto *refreshZonesBtn = new QPushButton("刷新列表", leftPanel);
    connect(refreshZonesBtn, &QPushButton::clicked, this, &DomainPage::onRefreshZones);
    leftLayout->addWidget(refreshZonesBtn);

    m_tabs = new QTabWidget(this);

    auto *overviewPage = new QWidget(m_tabs);
    auto *ovLayout = new QVBoxLayout(overviewPage);
    auto *ovForm = new QFormLayout;
    m_overviewName = new QLabel("-", overviewPage);
    m_overviewStatus = new QLabel("-", overviewPage);
    m_overviewPlan = new QLabel("-", overviewPage);
    m_overviewNs = new QLabel("-", overviewPage);
    m_overviewNs->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_overviewCreated = new QLabel("-", overviewPage);
    m_overviewActivated = new QLabel("-", overviewPage);
    m_overviewPaused = new QLabel("-", overviewPage);
    ovForm->addRow("域名:", m_overviewName);
    ovForm->addRow("状态:", m_overviewStatus);
    ovForm->addRow("套餐:", m_overviewPlan);
    ovForm->addRow("Nameserver:", m_overviewNs);
    ovForm->addRow("创建时间:", m_overviewCreated);
    ovForm->addRow("激活时间:", m_overviewActivated);
    ovForm->addRow("仅 DNS (paused):", m_overviewPaused);
    ovLayout->addLayout(ovForm);
    auto *ovBtns = new QHBoxLayout;
    m_pauseBtn = new QPushButton("暂停代理", overviewPage);
    auto *ovCheck = new QPushButton("激活检查", overviewPage);
    auto *ovRefresh = new QPushButton("刷新概览", overviewPage);
    ovBtns->addWidget(m_pauseBtn);
    ovBtns->addWidget(ovCheck);
    ovBtns->addWidget(ovRefresh);
    ovLayout->addLayout(ovBtns);
    connect(m_pauseBtn, &QPushButton::clicked, this, &DomainPage::onPauseToggle);
    connect(ovCheck, &QPushButton::clicked, this, &DomainPage::onActivationCheck);
    connect(ovRefresh, &QPushButton::clicked, this, &DomainPage::onRefreshOverview);

    auto *chartBox = new QGroupBox("流量分析", overviewPage);
    auto *chartLayout = new QVBoxLayout(chartBox);
    auto *chartToolbar = new QHBoxLayout;
    chartToolbar->addWidget(new QLabel("指标:", chartBox));
    m_metricCombo = new QComboBox(chartBox);
    m_metricCombo->addItems({"唯一访问者", "请求总数", "已缓存百分比", "已提供数据总计", "已缓存数据", "威胁拦截数"});
    chartToolbar->addWidget(m_metricCombo);
    chartToolbar->addSpacing(8);
    chartToolbar->addWidget(new QLabel("时间范围:", chartBox));
    m_rangeCombo = new QComboBox(chartBox);
    m_rangeCombo->addItems({"24 小时", "7 天", "30 天"});
    chartToolbar->addWidget(m_rangeCombo);
    chartToolbar->addSpacing(8);
    chartToolbar->addWidget(new QLabel("饼图:", chartBox));
    m_pieCombo = new QComboBox(chartBox);
    m_pieCombo->addItems({"状态码", "国家"});
    chartToolbar->addWidget(m_pieCombo);
    chartToolbar->addStretch();
    auto *chartRefresh = new QPushButton("刷新流量", chartBox);
    connect(chartRefresh, &QPushButton::clicked, this, &DomainPage::loadAnalytics);
    chartToolbar->addWidget(chartRefresh);
    chartLayout->addLayout(chartToolbar);
    m_zoneChartLabel = new QLabel("选择域名后显示流量数据", chartBox);
    m_zoneChartLabel->setWordWrap(true);
    auto *chartSplit = new QSplitter(Qt::Horizontal, chartBox);
    m_zoneChartView = new QChartView(chartBox);
    m_zoneChartView->setRenderHint(QPainter::Antialiasing);
    m_pieChartView = new QChartView(chartBox);
    m_pieChartView->setRenderHint(QPainter::Antialiasing);
    chartSplit->addWidget(m_zoneChartView);
    chartSplit->addWidget(m_pieChartView);
    chartLayout->addWidget(m_zoneChartLabel);
    chartLayout->addWidget(chartSplit, 1);
    connect(m_metricCombo, &QComboBox::currentIndexChanged, this, [this](int) { loadAnalytics(); });
    connect(m_rangeCombo, &QComboBox::currentIndexChanged, this, [this](int) { loadAnalytics(); });
    connect(m_pieCombo, &QComboBox::currentIndexChanged, this, [this](int) { buildPie(); });
    ovLayout->addWidget(chartBox, 1);
    m_tabs->addTab(overviewPage, "概览");

    auto *dnsPage = new QWidget(m_tabs);
    auto *dnsLayout = new QVBoxLayout(dnsPage);
    auto *dnsBtns = new QHBoxLayout;
    auto *btnRefresh = new QPushButton("刷新", dnsPage);
    auto *btnAdd = new QPushButton("新增", dnsPage);
    auto *btnEdit = new QPushButton("编辑", dnsPage);
    auto *btnDel = new QPushButton("删除", dnsPage);
    dnsBtns->addWidget(btnRefresh);
    dnsBtns->addWidget(btnAdd);
    dnsBtns->addWidget(btnEdit);
    dnsBtns->addWidget(btnDel);
    dnsBtns->addStretch();
    dnsLayout->addLayout(dnsBtns);

    auto *filterRow = new QHBoxLayout;
    filterRow->addWidget(new QLabel("搜索:", dnsPage));
    m_dnsSearch = new QLineEdit(dnsPage);
    m_dnsSearch->setPlaceholderText("按名称 / 内容搜索");
    filterRow->addWidget(m_dnsSearch, 1);
    filterRow->addWidget(new QLabel("类型:", dnsPage));
    m_dnsTypeFilter = new QComboBox(dnsPage);
    m_dnsTypeFilter->addItem("全部");
    for (const QString &t : {"A", "AAAA", "CNAME", "MX", "TXT", "NS", "CAA", "PTR", "HTTPS"})
        m_dnsTypeFilter->addItem(t);
    filterRow->addWidget(m_dnsTypeFilter);
    auto *btnExport = new QPushButton("导出", dnsPage);
    auto *btnImport = new QPushButton("导入", dnsPage);
    filterRow->addWidget(btnExport);
    filterRow->addWidget(btnImport);
    dnsLayout->insertLayout(1, filterRow);
    connect(m_dnsSearch, &QLineEdit::textChanged, this, [this](const QString &) { applyDnsFilter(); });
    connect(m_dnsTypeFilter, &QComboBox::currentIndexChanged, this, [this](int) { applyDnsFilter(); });
    connect(btnExport, &QPushButton::clicked, this, &DomainPage::onExportDns);
    connect(btnImport, &QPushButton::clicked, this, &DomainPage::onImportDns);

    m_dnsTable = new QTableWidget(0, 6, dnsPage);
    m_dnsTable->setHorizontalHeaderLabels({"类型", "名称", "内容", "TTL", "代理", "修改时间"});
    m_dnsTable->horizontalHeader()->setStretchLastSection(true);
    m_dnsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_dnsTable->verticalHeader()->setVisible(false);
    m_dnsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_dnsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_dnsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dnsLayout->addWidget(m_dnsTable, 1);
    connect(btnRefresh, &QPushButton::clicked, this, &DomainPage::onRefreshDns);
    connect(btnAdd, &QPushButton::clicked, this, &DomainPage::onAddDns);
    connect(btnEdit, &QPushButton::clicked, this, &DomainPage::onEditDns);
    connect(btnDel, &QPushButton::clicked, this, &DomainPage::onDeleteDns);
    connect(m_dnsTable, &QTableWidget::doubleClicked, this, &DomainPage::onEditDns);
    m_tabs->addTab(dnsPage, "DNS 记录");

    auto *cachePage = new QWidget(m_tabs);
    auto *cacheLayout = new QVBoxLayout(cachePage);
    auto *cacheAll = new QHBoxLayout;
    auto *btnPurgeAll = new QPushButton("清除全部缓存", cachePage);
    btnPurgeAll->setToolTip("清除整个域名的所有缓存");
    cacheAll->addWidget(btnPurgeAll);
    cacheAll->addStretch();
    cacheLayout->addLayout(cacheAll);
    auto *cacheHint = new QLabel("按条件清除：多个值用逗号或换行分隔。", cachePage);
    cacheHint->setWordWrap(true);
    cacheLayout->addWidget(cacheHint);
    m_purgeUrls = new QLineEdit(cachePage);
    m_purgeUrls->setPlaceholderText("URL，如 https://example.com/image.png");
    cacheLayout->addWidget(m_purgeUrls);
    m_purgePrefixes = new QLineEdit(cachePage);
    m_purgePrefixes->setPlaceholderText("前缀，如 https://example.com/css/");
    cacheLayout->addWidget(m_purgePrefixes);
    m_purgeHosts = new QLineEdit(cachePage);
    m_purgeHosts->setPlaceholderText("主机名，如 example.com");
    cacheLayout->addWidget(m_purgeHosts);
    auto *cacheBtns = new QHBoxLayout;
    auto *btnPurgeFiles = new QPushButton("按 URL 清除", cachePage);
    auto *btnPurgePrefixes = new QPushButton("按前缀清除", cachePage);
    auto *btnPurgeHosts = new QPushButton("按主机名清除", cachePage);
    cacheBtns->addWidget(btnPurgeFiles);
    cacheBtns->addWidget(btnPurgePrefixes);
    cacheBtns->addWidget(btnPurgeHosts);
    cacheBtns->addStretch();
    cacheLayout->addLayout(cacheBtns);
    cacheLayout->addStretch();
    connect(btnPurgeAll, &QPushButton::clicked, this, &DomainPage::onPurgeEverything);
    connect(btnPurgeFiles, &QPushButton::clicked, this, &DomainPage::onPurgeFiles);
    connect(btnPurgePrefixes, &QPushButton::clicked, this, &DomainPage::onPurgePrefixes);
    connect(btnPurgeHosts, &QPushButton::clicked, this, &DomainPage::onPurgeHosts);
    m_tabs->addTab(cachePage, "缓存");

    auto *secPage = new QWidget(m_tabs);
    auto *secLayout = new QVBoxLayout(secPage);

    auto *attackBox = new QGroupBox("Under Attack 模式", secPage);
    auto *attackLayout = new QVBoxLayout(attackBox);
    m_attackToggle = new QCheckBox("开启 Under Attack 模式", attackBox);
    m_attackToggle->setToolTip("将安全级别设为 under_attack，所有访客先经过质询页，适合 DDoS 攻击期间使用");
    m_attackNote = new QLabel("-", attackBox);
    m_attackNote->setWordWrap(true);
    attackLayout->addWidget(m_attackToggle);
    attackLayout->addWidget(m_attackNote);
    secLayout->addWidget(attackBox);

    auto *devBox = new QGroupBox("开发模式", secPage);
    auto *devLayout = new QVBoxLayout(devBox);
    m_devToggle = new QCheckBox("开启开发模式", devBox);
    m_devToggle->setToolTip("绕过 Cloudflare 缓存，立即看到源站改动，3 小时后自动关闭");
    m_devNote = new QLabel("-", devBox);
    m_devNote->setWordWrap(true);
    devLayout->addWidget(m_devToggle);
    devLayout->addWidget(m_devNote);
    secLayout->addWidget(devBox);

    auto *sslBox = new QGroupBox("SSL / TLS", secPage);
    auto *sslForm = new QFormLayout(sslBox);
    m_sslCombo = new QComboBox(sslBox);
    m_sslCombo->addItems({"off", "flexible", "full", "strict"});
    sslForm->addRow("SSL 模式:", m_sslCombo);
    m_httpsToggle = new QCheckBox("始终使用 HTTPS (Always Use HTTPS)", sslBox);
    sslForm->addRow(m_httpsToggle);
    secLayout->addWidget(sslBox);

    auto *perfBox = new QGroupBox("性能 / 缓存", secPage);
    auto *perfForm = new QFormLayout(perfBox);
    m_http3Toggle = new QCheckBox("HTTP/3", perfBox);
    m_brotliToggle = new QCheckBox("Brotli 压缩", perfBox);
    m_ipv6Toggle = new QCheckBox("IPv6", perfBox);
    m_wafToggle = new QCheckBox("Web 应用防火墙 (WAF)", perfBox);
    perfForm->addRow(m_http3Toggle);
    perfForm->addRow(m_brotliToggle);
    perfForm->addRow(m_ipv6Toggle);
    perfForm->addRow(m_wafToggle);
    m_cacheTtlCombo = new QComboBox(perfBox);
    m_cacheTtlCombo->addItem("不缓存 (0)", 0);
    m_cacheTtlCombo->addItem("30 分钟", 1800);
    m_cacheTtlCombo->addItem("1 小时", 3600);
    m_cacheTtlCombo->addItem("1 天", 86400);
    m_cacheTtlCombo->addItem("1 周", 604800);
    m_cacheTtlCombo->addItem("1 个月", 2592000);
    perfForm->addRow("浏览器缓存 TTL:", m_cacheTtlCombo);
    secLayout->addWidget(perfBox);

    auto *secRefresh = new QPushButton("刷新安全设置", secPage);
    connect(secRefresh, &QPushButton::clicked, this, &DomainPage::onRefreshSettings);
    secLayout->addWidget(secRefresh);
    secLayout->addStretch();
    m_tabs->addTab(secPage, "设置");

    connect(m_attackToggle, &QCheckBox::toggled, this, &DomainPage::onAttackToggled);
    connect(m_devToggle, &QCheckBox::toggled, this, &DomainPage::onDevModeToggled);
    connect(m_sslCombo, &QComboBox::currentTextChanged, this, [this](const QString &t) {
        if (m_loadingSettings)
            return;
        applySetting("ssl", t);
    });
    connect(m_httpsToggle, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loadingSettings)
            return;
        applySetting("always_use_https", on ? "on" : "off");
    });
    connect(m_http3Toggle, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loadingSettings)
            return;
        applySetting("http3", on ? "on" : "off");
    });
    connect(m_brotliToggle, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loadingSettings)
            return;
        applySetting("brotli", on ? "on" : "off");
    });
    connect(m_ipv6Toggle, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loadingSettings)
            return;
        applySetting("ipv6", on ? "on" : "off");
    });
    connect(m_wafToggle, &QCheckBox::toggled, this, [this](bool on) {
        if (m_loadingSettings)
            return;
        applySetting("waf", on ? "on" : "off");
    });
    connect(m_cacheTtlCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        if (m_loadingSettings)
            return;
        applySetting("browser_cache_ttl", m_cacheTtlCombo->currentData().toInt());
    });

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(leftPanel);
    splitter->addWidget(m_tabs);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(splitter);

    connect(m_zoneList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *cur, QListWidgetItem *) {
        if (cur)
            onZoneChanged();
    });
}

void DomainPage::setLoggedIn(bool loggedIn)
{
    m_loggedIn = loggedIn;
    if (!loggedIn) {
        m_loaded = false;
        m_zoneList->clear();
        m_currentZoneId.clear();
        m_dnsTable->setRowCount(0);
        m_overviewName->setText("-");
        m_overviewStatus->setText("-");
        m_overviewPlan->setText("-");
        m_overviewNs->setText("-");
        m_overviewCreated->setText("-");
        m_overviewActivated->setText("-");
        m_overviewPaused->setText("-");
        m_zoneChartLabel->setText("选择域名后显示流量数据");
        if (auto *old = m_zoneChartView->chart())
            old->deleteLater();
        m_zoneChartView->setChart(new QChart);
        if (auto *old = m_pieChartView->chart())
            old->deleteLater();
        m_pieChartView->setChart(new QChart);
        m_dnsRecords.clear();
        m_attackNote->setText("-");
        m_devNote->setText("-");
    }
}

void DomainPage::activate()
{
    if (m_loggedIn && !m_loaded) {
        m_loaded = true;
        loadZones();
    }
}

void DomainPage::refreshCharts()
{
    loadAnalytics();
}

void DomainPage::loadZones()
{
    m_zoneList->clear();
    m_api->listZones([this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_loaded = false;
            showError("加载域名失败: " + err);
            return;
        }
        const QJsonArray zones = root.value("result").toArray();
        for (const QJsonValue &v : zones) {
            const QJsonObject z = v.toObject();
            auto *item = new QListWidgetItem(z.value("name").toString());
            item->setData(Qt::UserRole, z.value("id").toString());
            m_zoneList->addItem(item);
        }
        if (m_zoneList->count() > 0)
            m_zoneList->setCurrentRow(0);
    });
}

void DomainPage::onZoneChanged()
{
    auto *item = m_zoneList->currentItem();
    if (!item)
        return;
    m_currentZoneId = item->data(Qt::UserRole).toString();
    onRefreshOverview();
    onRefreshDns();
    loadZoneSettings(m_currentZoneId);
}

void DomainPage::loadAnalytics()
{
    if (m_currentZoneId.isEmpty())
        return;
    const int range = m_rangeCombo->currentIndex();
    const int metric = m_metricCombo->currentIndex();
    QString query;
    QString xTitle, xFormat;
    if (range == 0) {
        const QDateTime now = QDateTime::currentDateTimeUtc();
        const QDateTime start = now.addSecs(-24 * 3600);
        query = QString(
            "{ viewer { zones(filter: { zoneTag: \"%1\" }) {"
            " httpRequests1hGroups(limit: 48,"
            " filter: { datetime_geq: \"%2\", datetime_lt: \"%3\" },"
            " orderBy: [datetime_ASC]) {"
            " dimensions { datetime }"
            " sum { requests cachedRequests bytes cachedBytes pageViews threats"
            " responseStatusMap { requests edgeResponseStatus }"
            " countryMap { requests clientCountryName } }"
            " uniq { uniques } } } } }")
            .arg(m_currentZoneId, start.toString(Qt::ISODateWithMs), now.toString(Qt::ISODateWithMs));
        xTitle = "时间";
        xFormat = "HH:mm";
    } else {
        const int days = (range == 1) ? 7 : 30;
        const QDate end = QDate::currentDate().addDays(1);
        const QDate start = end.addDays(-days);
        query = QString(
            "{ viewer { zones(filter: { zoneTag: \"%1\" }) {"
            " httpRequests1dGroups(limit: %2,"
            " filter: { date_geq: \"%3\", date_lt: \"%4\" },"
            " orderBy: [date_ASC]) {"
            " dimensions { date }"
            " sum { requests cachedRequests bytes cachedBytes pageViews threats"
            " responseStatusMap { requests edgeResponseStatus }"
            " countryMap { requests clientCountryName } }"
            " uniq { uniques } } } } }")
            .arg(m_currentZoneId).arg(days)
            .arg(start.toString(Qt::ISODate), end.toString(Qt::ISODate));
        xTitle = "日期";
        xFormat = "MM-dd";
    }

    m_zoneChartLabel->setText("正在加载流量数据...");
    m_api->graphql(query, [this, metric, range, xTitle, xFormat](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_zoneChartLabel->setText("流量数据加载失败: " + err);
            return;
        }
        const QJsonObject data = root.value("data").toObject().value("viewer").toObject();
        const QJsonArray zones = data.value("zones").toArray();
        if (zones.isEmpty()) {
            m_zoneChartLabel->setText("无流量数据");
            return;
        }
        const QJsonArray groups = (range == 0)
            ? zones.first().toObject().value("httpRequests1hGroups").toArray()
            : zones.first().toObject().value("httpRequests1dGroups").toArray();

        const QStringList labels = {"唯一访问者", "请求总数", "已缓存百分比", "已提供数据总计", "已缓存数据", "威胁拦截数"};
        const QStringList units = {"访问次数", "请求次数", "%", "字节", "字节", "次数"};

        QVector<qint64> times;
        QVector<double> values;
        QMap<QString, double> statusMap, countryMap;
        for (const QJsonValue &g : groups) {
            const QJsonObject go = g.toObject();
            const QString timeStr = (range == 0)
                ? go.value("dimensions").toObject().value("datetime").toString()
                : go.value("dimensions").toObject().value("date").toString();
            if (timeStr.isEmpty())
                continue;
            times.append(QDateTime::fromString(timeStr, Qt::ISODate).toMSecsSinceEpoch());
            const QJsonObject sum = go.value("sum").toObject();
            const double uniques = go.value("uniq").toObject().value("uniques").toDouble();
            const double requests = sum.value("requests").toDouble();
            const double cachedRequests = sum.value("cachedRequests").toDouble();
            const double bytes = sum.value("bytes").toDouble();
            const double cachedBytes = sum.value("cachedBytes").toDouble();
            const double threats = sum.value("threats").toDouble();
            double v = 0;
            switch (metric) {
            case 0: v = uniques; break;
            case 1: v = requests; break;
            case 2: v = requests > 0 ? cachedRequests / requests * 100.0 : 0; break;
            case 3: v = bytes; break;
            case 4: v = cachedBytes; break;
            case 5: v = threats; break;
            }
            values.append(v);
            const QJsonArray resp = sum.value("responseStatusMap").toArray();
            for (const QJsonValue &r : resp)
                statusMap[QString::number(r.toObject().value("edgeResponseStatus").toInt())]
                    += r.toObject().value("requests").toDouble();
            const QJsonArray cnt = sum.value("countryMap").toArray();
            for (const QJsonValue &c : cnt)
                countryMap[c.toObject().value("clientCountryName").toString()]
                    += c.toObject().value("requests").toDouble();
        }
        if (times.isEmpty()) {
            m_zoneChartLabel->setText("该时间范围内没有流量数据");
            return;
        }
        m_zoneChartLabel->clear();
        const QString rangeName = (range == 0) ? "近 24 小时" : (range == 1 ? "近 7 天" : "近 30 天");
        auto *old = m_zoneChartView->chart();
        m_zoneChartView->setChart(makeLineChart(labels[metric] + " - " + rangeName, times,
                                                {labels[metric]}, {values},
                                                xTitle, units[metric], xFormat,
                                                metric == 2 ? 100.0 : -1));
        if (old)
            old->deleteLater();

        auto toTop = [](const QMap<QString, double> &m) {
            QVector<QPair<QString, double>> v;
            for (auto it = m.constBegin(); it != m.constEnd(); ++it)
                v.append({it.key(), it.value()});
            std::sort(v.begin(), v.end(), [](const QPair<QString, double> &a, const QPair<QString, double> &b) {
                return a.second > b.second;
            });
            if (v.size() > 8)
                v.resize(8);
            return v;
        };
        m_statusPie = toTop(statusMap);
        m_countryPie = toTop(countryMap);
        buildPie();
    });
}

void DomainPage::buildPie()
{
    const bool countries = (m_pieCombo->currentIndex() == 1);
    const QVector<QPair<QString, double>> &data = countries ? m_countryPie : m_statusPie;
    QStringList names;
    QVector<double> vals;
    for (const auto &p : data) {
        names << p.first;
        vals << p.second;
    }
    auto *old = m_pieChartView->chart();
    m_pieChartView->setChart(makePieChart(countries ? "请求按国家分布" : "请求按状态码分布", names, vals));
    if (old)
        old->deleteLater();
}

void DomainPage::onRefreshZones()
{
    loadZones();
}

void DomainPage::onRefreshOverview()
{
    if (m_currentZoneId.isEmpty())
        return;
    m_api->getZone(m_currentZoneId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("获取概览失败: " + err);
            return;
        }
        const QJsonObject z = root.value("result").toObject();
        m_overviewName->setText(z.value("name").toString());
        m_overviewStatus->setText(z.value("status").toString());
        const QJsonObject plan = z.value("plan").toObject();
        m_overviewPlan->setText(plan.value("name").toString() + " (" + plan.value("legacy_id").toString() + ")");
        const QJsonArray ns = z.value("name_servers").toArray();
        QStringList nsList;
        for (const QJsonValue &v : ns)
            nsList << v.toString();
        m_overviewNs->setText(nsList.join("\n"));
        m_overviewCreated->setText(z.value("created_on").toString());
        m_overviewActivated->setText(z.value("activated_on").toString());
        const bool paused = z.value("paused").toBool();
        m_overviewPaused->setText(paused ? "是" : "否");
        m_pauseBtn->setText(paused ? "启用代理" : "暂停代理");
    });
    loadAnalytics();
}

void DomainPage::onPauseToggle()
{
    if (m_currentZoneId.isEmpty())
        return;
    const bool target = m_pauseBtn->text() != QStringLiteral("暂停代理");
    m_api->setZonePaused(m_currentZoneId, target, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("切换代理状态失败: " + err);
        onRefreshOverview();
    });
}

void DomainPage::onActivationCheck()
{
    if (m_currentZoneId.isEmpty())
        return;
    m_api->triggerActivationCheck(m_currentZoneId, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("激活检查失败: " + err);
        else
            QMessageBox::information(this, "激活检查", "已触发激活检查，将重新验证域名所有权。");
    });
}

void DomainPage::onPurgeEverything()
{
    if (m_currentZoneId.isEmpty())
        return;
    QJsonObject body;
    body.insert("purge_everything", true);
    m_api->purgeCache(m_currentZoneId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("清除缓存失败: " + err);
        else
            QMessageBox::information(this, "缓存清除", "已清除全部缓存。");
    });
}

QJsonArray splitInput(const QString &text)
{
    QJsonArray arr;
    const QStringList parts = text.split(QRegularExpression("[,\\n;]"), Qt::SkipEmptyParts);
    for (QString p : parts)
        arr.append(p.trimmed());
    return arr;
}

void DomainPage::onPurgeFiles()
{
    const QJsonArray files = splitInput(m_purgeUrls->text());
    if (m_currentZoneId.isEmpty() || files.isEmpty()) {
        showError("请先输入要清除的 URL");
        return;
    }
    QJsonObject body;
    body.insert("files", files);
    m_api->purgeCache(m_currentZoneId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("按 URL 清除缓存失败: " + err);
        else
            QMessageBox::information(this, "缓存清除", "已提交按 URL 清除。");
    });
}

void DomainPage::onPurgePrefixes()
{
    const QJsonArray prefixes = splitInput(m_purgePrefixes->text());
    if (m_currentZoneId.isEmpty() || prefixes.isEmpty()) {
        showError("请先输入要清除的前缀");
        return;
    }
    QJsonObject body;
    body.insert("prefixes", prefixes);
    m_api->purgeCache(m_currentZoneId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("按前缀清除缓存失败: " + err);
        else
            QMessageBox::information(this, "缓存清除", "已提交按前缀清除。");
    });
}

void DomainPage::onPurgeHosts()
{
    const QJsonArray hosts = splitInput(m_purgeHosts->text());
    if (m_currentZoneId.isEmpty() || hosts.isEmpty()) {
        showError("请先输入要清除的主机名");
        return;
    }
    QJsonObject body;
    body.insert("hosts", hosts);
    m_api->purgeCache(m_currentZoneId, body, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("按主机名清除缓存失败: " + err);
        else
            QMessageBox::information(this, "缓存清除", "已提交按主机名清除。");
    });
}

void DomainPage::onRefreshDns()
{
    if (m_currentZoneId.isEmpty())
        return;
    m_dnsRecords.clear();
    m_dnsTable->setRowCount(0);
    m_api->listDnsRecords(m_currentZoneId, [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            showError("加载 DNS 记录失败: " + err);
            return;
        }
        const QJsonArray recs = root.value("result").toArray();
        m_dnsRecords.clear();
        for (const QJsonValue &v : recs)
            m_dnsRecords.append(v.toObject());
        applyDnsFilter();
    });
}

void DomainPage::applyDnsFilter()
{
    const QString query = m_dnsSearch->text().trimmed().toLower();
    const QString type = m_dnsTypeFilter->currentText();
    QVector<QJsonObject> filtered;
    for (const QJsonObject &r : m_dnsRecords) {
        if (type != "全部" && r.value("type").toString() != type)
            continue;
        if (!query.isEmpty()) {
            const QString hay = (r.value("name").toString() + " " + r.value("content").toString()).toLower();
            if (!hay.contains(query))
                continue;
        }
        filtered.append(r);
    }
    m_dnsTable->setRowCount(filtered.size());
    for (int i = 0; i < filtered.size(); ++i) {
        const QJsonObject r = filtered.at(i);
        auto set = [this, i](int col, const QString &text) {
            m_dnsTable->setItem(i, col, new QTableWidgetItem(text));
        };
        set(0, r.value("type").toString());
        set(1, r.value("name").toString());
        set(2, r.value("content").toString());
        const int ttl = r.value("ttl").toInt();
        set(3, ttl == 0 ? "自动" : QString::number(ttl));
        set(4, r.value("proxied").toBool() ? "是" : "否");
        set(5, r.value("modified_on").toString().left(19));
        m_dnsTable->item(i, 0)->setData(Qt::UserRole, QVariant::fromValue(r));
    }
}

void DomainPage::onExportDns()
{
    if (m_dnsRecords.isEmpty()) {
        showError("当前没有可导出的 DNS 记录");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, "导出 DNS 记录 (BIND 格式)", "dns-records.txt");
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        showError("无法写入文件");
        return;
    }
    QTextStream out(&f);
    for (const QJsonObject &r : m_dnsRecords) {
        const QString name = r.value("name").toString();
        const int ttl = r.value("ttl").toInt();
        const QString type = r.value("type").toString();
        QString content = r.value("content").toString();
        if (type == "TXT" && !content.startsWith('"'))
            content = "\"" + content + "\"";
        out << name << "\t" << ttl << "\tIN\t" << type << "\t" << content << "\n";
    }
    f.close();
    QMessageBox::information(this, "导出完成", QString("已导出 %1 条记录").arg(m_dnsRecords.size()));
}

void DomainPage::onImportDns()
{
    if (m_currentZoneId.isEmpty())
        return;
    const QString path = QFileDialog::getOpenFileName(this, "导入 DNS 记录 (BIND 格式)");
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        showError("无法读取文件");
        return;
    }
    QTextStream in(&f);
    QVector<QJsonObject> records;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(';') || line.startsWith('#'))
            continue;
        const QStringList parts = line.split(QRegularExpression("\\s+"));
        if (parts.size() < 4)
            continue;
        QString name = parts[0];
        int idx = 1;
        int ttl = 1;
        if (parts[idx].toInt() > 0) {
            ttl = parts[idx].toInt();
            idx++;
        }
        if (parts.size() <= idx)
            continue;
        if (parts[idx] == "IN")
            idx++;
        if (parts.size() <= idx)
            continue;
        const QString type = parts[idx].toUpper();
        idx++;
        if (idx >= parts.size())
            continue;
        QString content = parts.mid(idx).join(" ");
        content = content.replace("\"", "");
        QJsonObject o;
        o.insert("name", name);
        o.insert("type", type);
        o.insert("content", content);
        o.insert("ttl", ttl);
        records.append(o);
    }
    f.close();
    if (records.isEmpty()) {
        showError("没有解析到有效的记录");
        return;
    }
    const auto ret = QMessageBox::question(this, "确认导入",
                                           QString("将导入 %1 条记录，继续?").arg(records.size()),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    auto done = std::make_shared<QPair<int, int>>(0, 0);
    const int total = records.size();
    for (const QJsonObject &r : records) {
        m_api->createDnsRecord(m_currentZoneId, r, [this, done, total](bool ok, const QJsonObject &, const QString &) {
            if (ok)
                done->first++;
            else
                done->second++;
            if (done->first + done->second == total) {
                QMessageBox::information(this, "导入完成",
                                         QString("成功 %1 条，失败 %2 条").arg(done->first).arg(done->second));
                onRefreshDns();
            }
        });
    }
}

void DomainPage::onAddDns()
{
    if (m_currentZoneId.isEmpty())
        return;
    DnsRecordDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->createDnsRecord(m_currentZoneId, dlg.record(), [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("新增记录失败: " + err);
        else
            onRefreshDns();
    });
}

void DomainPage::onEditDns()
{
    const int row = m_dnsTable->currentRow();
    if (row < 0)
        return;
    const QJsonObject rec = m_dnsTable->item(row, 0)->data(Qt::UserRole).toJsonObject();
    const QString id = rec.value("id").toString();
    DnsRecordDialog dlg(this);
    dlg.setRecord(rec);
    if (dlg.exec() != QDialog::Accepted)
        return;
    m_api->updateDnsRecord(m_currentZoneId, id, dlg.record(), [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("更新记录失败: " + err);
        else
            onRefreshDns();
    });
}

void DomainPage::onDeleteDns()
{
    const int row = m_dnsTable->currentRow();
    if (row < 0)
        return;
    const QJsonObject rec = m_dnsTable->item(row, 0)->data(Qt::UserRole).toJsonObject();
    const QString id = rec.value("id").toString();
    const QString name = rec.value("name").toString();
    const auto ret = QMessageBox::question(this, "确认删除",
                                           QString("确定删除 DNS 记录 %1 ?").arg(name),
                                           QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;
    m_api->deleteDnsRecord(m_currentZoneId, id, [this](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError("删除记录失败: " + err);
        else
            onRefreshDns();
    });
}

void DomainPage::loadZoneSettings(const QString &zoneId)
{
    m_loadingSettings = true;
    m_api->getZoneSetting(zoneId, "security_level", [this](bool ok, const QJsonObject &root, const QString &err) {
        m_loadingSettings = false;
        if (!ok) {
            m_attackNote->setText("获取失败: " + err);
            return;
        }
        const QJsonObject r = root.value("result").toObject();
        const QString level = r.value("value").toString();
        m_lastSecurityLevel = level;
        m_attackToggle->blockSignals(true);
        m_attackToggle->setChecked(level == "under_attack");
        m_attackToggle->blockSignals(false);
        m_attackNote->setText("当前安全级别: " + level);
    });
    m_api->getZoneSetting(zoneId, "development_mode", [this](bool ok, const QJsonObject &root, const QString &err) {
        if (!ok) {
            m_devNote->setText("获取失败: " + err);
            return;
        }
        const QJsonObject r = root.value("result").toObject();
        const bool on = (r.value("value").toString() == "on");
        m_devToggle->blockSignals(true);
        m_devToggle->setChecked(on);
        m_devToggle->blockSignals(false);
        const qint64 remain = r.value("time_remaining").toDouble();
        if (on)
            m_devNote->setText(QString("开发模式已开启，剩余 %1 秒后自动关闭").arg(remain));
        else
            m_devNote->setText("开发模式已关闭");
    });
    m_api->getZoneSetting(zoneId, "ssl", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const QString v = root.value("result").toObject().value("value").toString();
        m_sslCombo->blockSignals(true);
        m_sslCombo->setCurrentText(v);
        m_sslCombo->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "always_use_https", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const bool v = root.value("result").toObject().value("value").toString() == "on";
        m_httpsToggle->blockSignals(true);
        m_httpsToggle->setChecked(v);
        m_httpsToggle->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "http3", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const bool v = root.value("result").toObject().value("value").toString() == "on";
        m_http3Toggle->blockSignals(true);
        m_http3Toggle->setChecked(v);
        m_http3Toggle->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "brotli", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const bool v = root.value("result").toObject().value("value").toString() == "on";
        m_brotliToggle->blockSignals(true);
        m_brotliToggle->setChecked(v);
        m_brotliToggle->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "ipv6", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const bool v = root.value("result").toObject().value("value").toString() == "on";
        m_ipv6Toggle->blockSignals(true);
        m_ipv6Toggle->setChecked(v);
        m_ipv6Toggle->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "waf", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const bool v = root.value("result").toObject().value("value").toString() == "on";
        m_wafToggle->blockSignals(true);
        m_wafToggle->setChecked(v);
        m_wafToggle->blockSignals(false);
    });
    m_api->getZoneSetting(zoneId, "browser_cache_ttl", [this](bool ok, const QJsonObject &root, const QString &) {
        m_loadingSettings = false;
        if (!ok)
            return;
        const int v = root.value("result").toObject().value("value").toInt();
        m_cacheTtlCombo->blockSignals(true);
        const int idx = m_cacheTtlCombo->findData(v);
        m_cacheTtlCombo->setCurrentIndex(idx < 0 ? 0 : idx);
        m_cacheTtlCombo->blockSignals(false);
    });
}

void DomainPage::applySetting(const QString &settingId, const QJsonValue &value)
{
    if (m_currentZoneId.isEmpty())
        return;
    m_api->setZoneSetting(m_currentZoneId, settingId, value,
                          [this, settingId](bool ok, const QJsonObject &, const QString &err) {
        if (!ok)
            showError(QString("设置 %1 失败: %2").arg(settingId, err));
        loadZoneSettings(m_currentZoneId);
    });
}

void DomainPage::onAttackToggled(bool on)
{
    if (m_loadingSettings || m_currentZoneId.isEmpty())
        return;
    const QString level = on ? QStringLiteral("under_attack")
                             : (m_lastSecurityLevel == "under_attack" ? QStringLiteral("medium") : m_lastSecurityLevel);
    m_attackToggle->setEnabled(false);
    m_api->setZoneSetting(m_currentZoneId, "security_level", level, [this](bool ok, const QJsonObject &, const QString &err) {
        m_attackToggle->setEnabled(true);
        if (!ok)
            showError("设置 Under Attack 失败: " + err);
        loadZoneSettings(m_currentZoneId);
    });
}

void DomainPage::onDevModeToggled(bool on)
{
    if (m_loadingSettings || m_currentZoneId.isEmpty())
        return;
    m_devToggle->setEnabled(false);
    m_api->setZoneSetting(m_currentZoneId, "development_mode", on ? "on" : "off", [this](bool ok, const QJsonObject &, const QString &err) {
        m_devToggle->setEnabled(true);
        if (!ok)
            showError("设置开发模式失败: " + err);
        loadZoneSettings(m_currentZoneId);
    });
}

void DomainPage::onRefreshSettings()
{
    if (!m_currentZoneId.isEmpty())
        loadZoneSettings(m_currentZoneId);
}

void DomainPage::showError(const QString &msg)
{
    QMessageBox::warning(this, "域名管理", msg);
}
