#include "cfapi.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QUrl>

const QString CFApi::kBaseUrl = "https://api.cloudflare.com/client/v4";

CFApi::CFApi(QObject *parent)
    : QObject(parent)
{
}

void CFApi::setToken(const QString &token)
{
    m_token = token.trimmed();
}

QString CFApi::token() const
{
    return m_token;
}

QString CFApi::encodePath(const QString &s)
{
    return QString::fromUtf8(QUrl::toPercentEncoding(s, "/"));
}

void CFApi::request(const QString &method, const QString &path, const QJsonObject &body, Callback cb)
{
    requestBody(method, path, QJsonDocument(body).toJson(QJsonDocument::Compact), QStringLiteral("application/json"), cb);
}

void CFApi::requestBody(const QString &method, const QString &path, const QByteArray &payload,
                        const QString &contentType, Callback cb)
{
    QNetworkRequest req(QUrl(kBaseUrl + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = nullptr;
    if (method == "GET") {
        reply = m_nam.get(req);
    } else if (method == "POST") {
        reply = m_nam.post(req, payload);
    } else if (method == "PATCH") {
        reply = m_nam.sendCustomRequest(req, "PATCH", payload);
    } else if (method == "PUT") {
        reply = m_nam.put(req, payload);
    } else if (method == "DELETE") {
        reply = m_nam.deleteResource(req);
    }

    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        const QByteArray data = reply->readAll();
        const QJsonObject root = QJsonDocument::fromJson(data).object();
        const bool ok = (reply->error() == QNetworkReply::NoError) && root.value("success").toBool();
        QString err;
        if (!ok) {
            const QJsonArray errors = root.value("errors").toArray();
            if (!errors.isEmpty()) {
                const QJsonObject e = errors.first().toObject();
                err = e.value("message").toString();
                const int code = e.value("code").toInt();
                if (code != 0)
                    err += QStringLiteral(" (code %1)").arg(code);
            }
            if (err.isEmpty()) {
                const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                if (reply->error() != QNetworkReply::NoError)
                    err = QStringLiteral("%1 (HTTP %2)").arg(reply->errorString()).arg(http);
                else
                    err = QStringLiteral("请求失败");
            }
        }
        if (cb)
            cb(ok, root, err);
    });
}

void CFApi::requestRaw(const QString &method, const QString &path, const QByteArray &payload,
                       const QString &contentType, BytesCallback cb)
{
    QNetworkRequest req(QUrl(kBaseUrl + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, contentType);
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());

    QNetworkReply *reply = nullptr;
    if (method == "GET") {
        reply = m_nam.get(req);
    } else if (method == "PUT") {
        reply = m_nam.put(req, payload);
    }

    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        reply->deleteLater();
        const QByteArray data = reply->readAll();
        const bool ok = (reply->error() == QNetworkReply::NoError);
        if (cb)
            cb(ok, data, ok ? QString() : reply->errorString());
    });
}

void CFApi::verifyToken(Callback cb)
{
    request("GET", "/user/tokens/verify", {}, cb);
}

void CFApi::validateToken(Callback cb)
{
    verifyToken([this, cb](bool ok, const QJsonObject &r, const QString &err) {
        if (ok) {
            if (cb)
                cb(true, r, QString());
            return;
        }
        listZones([cb, err](bool ok2, const QJsonObject &r2, const QString &err2) {
            if (ok2) {
                if (cb)
                    cb(true, r2, QString());
            } else {
                if (cb)
                    cb(false, r2, QStringLiteral("%1; %2").arg(err, err2));
            }
        });
    });
}

void CFApi::listAccounts(Callback cb)
{
    request("GET", "/accounts", {}, cb);
}

void CFApi::graphql(const QString &query, Callback cb)
{
    QJsonObject body;
    body.insert("query", query);
    QNetworkRequest req(QUrl(kBaseUrl + "/graphql"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    QNetworkReply *reply = m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        const QByteArray data = reply->readAll();
        const QJsonObject root = QJsonDocument::fromJson(data).object();
        const QJsonArray errors = root.value("errors").toArray();
        QString err;
        if (reply->error() != QNetworkReply::NoError || !errors.isEmpty()) {
            if (!errors.isEmpty())
                err = errors.first().toObject().value("message").toString();
            if (err.isEmpty())
                err = reply->errorString();
            if (cb)
                cb(false, root, err);
            return;
        }
        if (cb)
            cb(true, root, QString());
    });
}

void CFApi::listZones(Callback cb)
{
    request("GET", "/zones?status=active&per_page=100&order=name", {}, cb);
}

void CFApi::getZone(const QString &zoneId, Callback cb)
{
    request("GET", "/zones/" + zoneId, {}, cb);
}

void CFApi::setZonePaused(const QString &zoneId, bool paused, Callback cb)
{
    QJsonObject body;
    body.insert("paused", paused);
    request("PATCH", "/zones/" + zoneId, body, cb);
}

void CFApi::triggerActivationCheck(const QString &zoneId, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/activation_check", {}, cb);
}

void CFApi::purgeCache(const QString &zoneId, const QJsonObject &body, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/purge_cache", body, cb);
}

void CFApi::getZoneSetting(const QString &zoneId, const QString &settingId, Callback cb)
{
    request("GET", "/zones/" + zoneId + "/settings/" + settingId, {}, cb);
}

void CFApi::setZoneSetting(const QString &zoneId, const QString &settingId, const QJsonValue &value, Callback cb)
{
    QJsonObject body;
    body.insert("value", value);
    request("PATCH", "/zones/" + zoneId + "/settings/" + settingId, body, cb);
}

void CFApi::listDnsRecords(const QString &zoneId, Callback cb)
{
    request("GET", "/zones/" + zoneId + "/dns_records?per_page=500", {}, cb);
}

void CFApi::createDnsRecord(const QString &zoneId, const QJsonObject &record, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/dns_records", record, cb);
}

void CFApi::updateDnsRecord(const QString &zoneId, const QString &recordId, const QJsonObject &record, Callback cb)
{
    request("PATCH", "/zones/" + zoneId + "/dns_records/" + recordId, record, cb);
}

void CFApi::deleteDnsRecord(const QString &zoneId, const QString &recordId, Callback cb)
{
    request("DELETE", "/zones/" + zoneId + "/dns_records/" + recordId, {}, cb);
}

void CFApi::listR2Buckets(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/r2/buckets", {}, cb);
}

void CFApi::getR2Bucket(const QString &accountId, const QString &bucket, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket), {}, cb);
}

void CFApi::createR2Bucket(const QString &accountId, const QString &name, Callback cb)
{
    QJsonObject body;
    body.insert("name", name);
    request("POST", "/accounts/" + accountId + "/r2/buckets", body, cb);
}

void CFApi::deleteR2Bucket(const QString &accountId, const QString &bucket, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket), {}, cb);
}

void CFApi::listR2Objects(const QString &accountId, const QString &bucket, const QString &prefix, Callback cb)
{
    QString path = "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket) + "/objects?per_page=1000";
    if (!prefix.isEmpty())
        path += "&prefix=" + QString::fromUtf8(QUrl::toPercentEncoding(prefix));
    request("GET", path, {}, cb);
}

void CFApi::uploadR2Object(const QString &accountId, const QString &bucket, const QString &key,
                           const QByteArray &data, const QString &contentType, Callback cb)
{
    requestBody("PUT", "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket) + "/objects/" + encodePath(key),
                data, contentType, cb);
}

void CFApi::downloadR2Object(const QString &accountId, const QString &bucket, const QString &key, BytesCallback cb)
{
    requestRaw("GET", "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket) + "/objects/" + encodePath(key),
               {}, QStringLiteral("application/octet-stream"), cb);
}

void CFApi::deleteR2Object(const QString &accountId, const QString &bucket, const QString &key, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/r2/buckets/" + encodePath(bucket) + "/objects/" + encodePath(key),
            {}, cb);
}

void CFApi::listAccessApps(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/access/apps?per_page=100", {}, cb);
}

void CFApi::createAccessApp(const QString &accountId, const QJsonObject &app, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/access/apps", app, cb);
}

void CFApi::deleteAccessApp(const QString &accountId, const QString &appId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/access/apps/" + appId, {}, cb);
}

void CFApi::listAppPolicies(const QString &accountId, const QString &appId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/access/apps/" + appId + "/policies", {}, cb);
}

void CFApi::listServiceTokens(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/access/service_tokens?per_page=100", {}, cb);
}

void CFApi::createServiceToken(const QString &accountId, const QString &name, Callback cb)
{
    QJsonObject body;
    body.insert("name", name);
    request("POST", "/accounts/" + accountId + "/access/service_tokens", body, cb);
}

void CFApi::rotateServiceToken(const QString &accountId, const QString &tokenId, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/access/service_tokens/" + tokenId + "/rotate", {}, cb);
}

void CFApi::deleteServiceToken(const QString &accountId, const QString &tokenId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/access/service_tokens/" + tokenId, {}, cb);
}

void CFApi::listTunnels(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/cfd_tunnel?per_page=100", {}, cb);
}

void CFApi::createTunnel(const QString &accountId, const QString &name, Callback cb)
{
    QJsonObject body;
    body.insert("name", name);
    request("POST", "/accounts/" + accountId + "/cfd_tunnel", body, cb);
}

void CFApi::deleteTunnel(const QString &accountId, const QString &tunnelId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/cfd_tunnel/" + tunnelId, {}, cb);
}

void CFApi::listGreTunnels(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/magic/gre_tunnels", {}, cb);
}

void CFApi::createGreTunnel(const QString &accountId, const QJsonObject &tunnel, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/magic/gre_tunnels", tunnel, cb);
}

void CFApi::deleteGreTunnel(const QString &accountId, const QString &tunnelId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/magic/gre_tunnels/" + tunnelId, {}, cb);
}

void CFApi::listIpsecTunnels(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/magic/ipsec_tunnels", {}, cb);
}

void CFApi::createIpsecTunnel(const QString &accountId, const QJsonObject &tunnel, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/magic/ipsec_tunnels", tunnel, cb);
}

void CFApi::deleteIpsecTunnel(const QString &accountId, const QString &tunnelId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/magic/ipsec_tunnels/" + tunnelId, {}, cb);
}

void CFApi::listAddressingPrefixes(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/addressing/prefixes", {}, cb);
}

void CFApi::getMagicFirewallEntrypoint(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/rulesets/phases/magic_transit/entrypoint", {}, cb);
}

void CFApi::addMagicFirewallRule(const QString &accountId, const QString &rulesetId, const QJsonObject &rule, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/rulesets/" + rulesetId + "/rules", rule, cb);
}

void CFApi::deleteMagicFirewallRule(const QString &accountId, const QString &rulesetId, const QString &ruleId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/rulesets/" + rulesetId + "/rules/" + ruleId, {}, cb);
}

void CFApi::getNetworkMonitoringConfig(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/mnm/config", {}, cb);
}

void CFApi::listMeshNodes(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/warp_connector?per_page=100", {}, cb);
}

void CFApi::createMeshNode(const QString &accountId, const QJsonObject &body, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/warp_connector", body, cb);
}

void CFApi::getMeshNodeToken(const QString &accountId, const QString &nodeId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/warp_connector/" + nodeId + "/token", {}, cb);
}

void CFApi::deleteMeshNode(const QString &accountId, const QString &nodeId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/warp_connector/" + nodeId, {}, cb);
}

void CFApi::listTunnelRoutes(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/teamnet/routes?per_page=100", {}, cb);
}

void CFApi::createTunnelRoute(const QString &accountId, const QJsonObject &body, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/teamnet/routes", body, cb);
}

void CFApi::deleteTunnelRoute(const QString &accountId, const QString &routeId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/teamnet/routes/" + routeId, {}, cb);
}

void CFApi::listDevices(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/devices/physical-devices?per_page=100", {}, cb);
}

void CFApi::listDeviceRegistrations(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/devices/registrations?per_page=100", {}, cb);
}

void CFApi::revokeRegistration(const QString &accountId, const QString &registrationId, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/devices/registrations/revoke?id=" + registrationId, {}, cb);
}

void CFApi::revokeDevice(const QString &accountId, const QString &deviceId, Callback cb)
{
    request("POST", "/accounts/" + accountId + "/devices/physical-devices/" + deviceId + "/revoke", {}, cb);
}

void CFApi::deleteDevice(const QString &accountId, const QString &deviceId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/devices/physical-devices/" + deviceId, {}, cb);
}

void CFApi::listAccessUsers(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/access/users?per_page=100", {}, cb);
}

void CFApi::listUserActiveSessions(const QString &accountId, const QString &userId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/access/users/" + userId + "/active_sessions", {}, cb);
}

void CFApi::deleteAccessUser(const QString &accountId, const QString &userId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/access/users/" + userId, {}, cb);
}

void CFApi::listWorkers(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/workers/scripts", {}, cb);
}

void CFApi::deleteWorker(const QString &accountId, const QString &name, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/workers/scripts/" + encodePath(name), {}, cb);
}

void CFApi::listPagesProjects(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/pages/projects", {}, cb);
}

void CFApi::deletePagesProject(const QString &accountId, const QString &name, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/pages/projects/" + encodePath(name), {}, cb);
}

void CFApi::getEmailRouting(const QString &zoneId, Callback cb)
{
    request("GET", "/zones/" + zoneId + "/email/routing", {}, cb);
}

void CFApi::enableEmailRouting(const QString &zoneId, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/email/routing/enable", {}, cb);
}

void CFApi::disableEmailRouting(const QString &zoneId, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/email/routing/disable", {}, cb);
}

void CFApi::listEmailRoutingRules(const QString &zoneId, Callback cb)
{
    request("GET", "/zones/" + zoneId + "/email/routing/rules", {}, cb);
}

void CFApi::createEmailRoutingRule(const QString &zoneId, const QJsonObject &rule, Callback cb)
{
    request("POST", "/zones/" + zoneId + "/email/routing/rules", rule, cb);
}

void CFApi::deleteEmailRoutingRule(const QString &zoneId, const QString &ruleId, Callback cb)
{
    request("DELETE", "/zones/" + zoneId + "/email/routing/rules/" + ruleId, {}, cb);
}

void CFApi::listEmailRoutingAddresses(const QString &accountId, Callback cb)
{
    request("GET", "/accounts/" + accountId + "/email/routing/addresses", {}, cb);
}

void CFApi::createEmailRoutingAddress(const QString &accountId, const QString &email, Callback cb)
{
    QJsonObject body;
    body.insert("email", email);
    request("POST", "/accounts/" + accountId + "/email/routing/addresses", body, cb);
}

void CFApi::deleteEmailRoutingAddress(const QString &accountId, const QString &addressId, Callback cb)
{
    request("DELETE", "/accounts/" + accountId + "/email/routing/addresses/" + addressId, {}, cb);
}
