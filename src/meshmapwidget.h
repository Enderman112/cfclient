#pragma once

#include <QWidget>
#include <QVector>
#include <QString>
#include <QPair>
#include <QRectF>

struct MeshNodeInfo {
    QString name;
    QString status;
    QString extra;
};

struct MeshDeviceInfo {
    QString name;
    QString ipv4;
    QString ipv6;
    QString lastSeen;
    bool online = true;
};

class MeshMapWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MeshMapWidget(QWidget *parent = nullptr);

    void setNodes(const QVector<MeshNodeInfo> &nodes);
    void setDevices(const QVector<MeshDeviceInfo> &devices);
    void setNote(const QString &note);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    static QColor statusColor(const QString &status);
    static QString statusLabel(const QString &status);
    void drawCentered(QPainter &p, const QPointF &pos, const QString &text);

    QVector<MeshNodeInfo> m_nodes;
    QVector<MeshDeviceInfo> m_devices;
    QVector<QPair<QRectF, QString>> m_hoverRects;
    QString m_note;
};
