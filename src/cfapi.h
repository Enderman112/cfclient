#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QString>
#include <functional>

class CFApi : public QObject
{
    Q_OBJECT
public:
    explicit CFApi(QObject *parent = nullptr);

    void setToken(const QString &token);
    QString token() const;

    using Callback = std::function<void(bool success, const QJsonObject &result, const QString &error)>;
    using BytesCallback = std::function<void(bool success, const QByteArray &data, const QString &error)>;

    void verifyToken(Callback cb);
    void validateToken(Callback cb);
    void listAccounts(Callback cb);
    void graphql(const QString &query, Callback cb);

    void listZones(Callback cb);
    void getZone(const QString &zoneId, Callback cb);
    void setZonePaused(const QString &zoneId, bool paused, Callback cb);
    void triggerActivationCheck(const QString &zoneId, Callback cb);
    void purgeCache(const QString &zoneId, const QJsonObject &body, Callback cb);
    void getZoneSetting(const QString &zoneId, const QString &settingId, Callback cb);
    void setZoneSetting(const QString &zoneId, const QString &settingId, const QJsonValue &value, Callback cb);
    void listDnsRecords(const QString &zoneId, Callback cb);
    void createDnsRecord(const QString &zoneId, const QJsonObject &record, Callback cb);
    void updateDnsRecord(const QString &zoneId, const QString &recordId, const QJsonObject &record, Callback cb);
    void deleteDnsRecord(const QString &zoneId, const QString &recordId, Callback cb);

    void listR2Buckets(const QString &accountId, Callback cb);
    void getR2Bucket(const QString &accountId, const QString &bucket, Callback cb);
    void createR2Bucket(const QString &accountId, const QString &name, Callback cb);
    void deleteR2Bucket(const QString &accountId, const QString &bucket, Callback cb);
    void listR2Objects(const QString &accountId, const QString &bucket, const QString &prefix, Callback cb);
    void uploadR2Object(const QString &accountId, const QString &bucket, const QString &key,
                        const QByteArray &data, const QString &contentType, Callback cb);
    void downloadR2Object(const QString &accountId, const QString &bucket, const QString &key, BytesCallback cb);
    void deleteR2Object(const QString &accountId, const QString &bucket, const QString &key, Callback cb);

    void listAccessApps(const QString &accountId, Callback cb);
    void createAccessApp(const QString &accountId, const QJsonObject &app, Callback cb);
    void deleteAccessApp(const QString &accountId, const QString &appId, Callback cb);
    void listAppPolicies(const QString &accountId, const QString &appId, Callback cb);
    void listServiceTokens(const QString &accountId, Callback cb);
    void createServiceToken(const QString &accountId, const QString &name, Callback cb);
    void rotateServiceToken(const QString &accountId, const QString &tokenId, Callback cb);
    void deleteServiceToken(const QString &accountId, const QString &tokenId, Callback cb);
    void listTunnels(const QString &accountId, Callback cb);
    void createTunnel(const QString &accountId, const QString &name, Callback cb);
    void deleteTunnel(const QString &accountId, const QString &tunnelId, Callback cb);

    void listGreTunnels(const QString &accountId, Callback cb);
    void createGreTunnel(const QString &accountId, const QJsonObject &tunnel, Callback cb);
    void deleteGreTunnel(const QString &accountId, const QString &tunnelId, Callback cb);
    void listIpsecTunnels(const QString &accountId, Callback cb);
    void createIpsecTunnel(const QString &accountId, const QJsonObject &tunnel, Callback cb);
    void deleteIpsecTunnel(const QString &accountId, const QString &tunnelId, Callback cb);
    void listAddressingPrefixes(const QString &accountId, Callback cb);
    void getMagicFirewallEntrypoint(const QString &accountId, Callback cb);
    void addMagicFirewallRule(const QString &accountId, const QString &rulesetId, const QJsonObject &rule, Callback cb);
    void deleteMagicFirewallRule(const QString &accountId, const QString &rulesetId, const QString &ruleId, Callback cb);
    void getNetworkMonitoringConfig(const QString &accountId, Callback cb);

    void listMeshNodes(const QString &accountId, Callback cb);
    void createMeshNode(const QString &accountId, const QJsonObject &body, Callback cb);
    void getMeshNodeToken(const QString &accountId, const QString &nodeId, Callback cb);
    void deleteMeshNode(const QString &accountId, const QString &nodeId, Callback cb);
    void listTunnelRoutes(const QString &accountId, Callback cb);
    void createTunnelRoute(const QString &accountId, const QJsonObject &body, Callback cb);
    void deleteTunnelRoute(const QString &accountId, const QString &routeId, Callback cb);

    void listDevices(const QString &accountId, Callback cb);
    void listDeviceRegistrations(const QString &accountId, Callback cb);
    void revokeRegistration(const QString &accountId, const QString &registrationId, Callback cb);
    void revokeDevice(const QString &accountId, const QString &deviceId, Callback cb);
    void deleteDevice(const QString &accountId, const QString &deviceId, Callback cb);
    void listAccessUsers(const QString &accountId, Callback cb);
    void listUserActiveSessions(const QString &accountId, const QString &userId, Callback cb);
    void deleteAccessUser(const QString &accountId, const QString &userId, Callback cb);

    void listWorkers(const QString &accountId, Callback cb);
    void deleteWorker(const QString &accountId, const QString &name, Callback cb);
    void listPagesProjects(const QString &accountId, Callback cb);
    void deletePagesProject(const QString &accountId, const QString &name, Callback cb);

    void getEmailRouting(const QString &zoneId, Callback cb);
    void enableEmailRouting(const QString &zoneId, Callback cb);
    void disableEmailRouting(const QString &zoneId, Callback cb);
    void listEmailRoutingRules(const QString &zoneId, Callback cb);
    void createEmailRoutingRule(const QString &zoneId, const QJsonObject &rule, Callback cb);
    void deleteEmailRoutingRule(const QString &zoneId, const QString &ruleId, Callback cb);
    void listEmailRoutingAddresses(const QString &accountId, Callback cb);
    void createEmailRoutingAddress(const QString &accountId, const QString &email, Callback cb);
    void deleteEmailRoutingAddress(const QString &accountId, const QString &addressId, Callback cb);

private:
    void request(const QString &method, const QString &path, const QJsonObject &body, Callback cb);
    void requestBody(const QString &method, const QString &path, const QByteArray &payload,
                     const QString &contentType, Callback cb);
    void requestRaw(const QString &method, const QString &path, const QByteArray &payload,
                    const QString &contentType, BytesCallback cb);
    static QString encodePath(const QString &s);

    QNetworkAccessManager m_nam;
    QString m_token;
    static const QString kBaseUrl;
};
