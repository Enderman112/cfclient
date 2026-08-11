#include "meshmapwidget.h"

#include <QPainter>
#include <QFontMetrics>
#include <QToolTip>
#include <QMouseEvent>
#include <cmath>
#include "theme.h"

namespace {
constexpr double kPi = 3.14159265358979323846;
}

MeshMapWidget::MeshMapWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(300);
    setMouseTracking(true);
}

QSize MeshMapWidget::sizeHint() const
{
    return QSize(600, 340);
}

QColor MeshMapWidget::statusColor(const QString &status)
{
    if (status == "healthy")
        return QColor(0x2f, 0xb3, 0x44);
    if (status == "degraded")
        return QColor(0xf5, 0xa5, 0x24);
    if (status == "down")
        return QColor(0xe5, 0x48, 0x4d);
    if (status == "inactive")
        return QColor(0x8b, 0x95, 0x9e);
    return QColor(0x8b, 0x95, 0x9e);
}

QString MeshMapWidget::statusLabel(const QString &status)
{
    if (status == "healthy")
        return QStringLiteral("健康");
    if (status == "degraded")
        return QStringLiteral("降级");
    if (status == "down")
        return QStringLiteral("离线");
    if (status == "inactive")
        return QStringLiteral("未启用");
    return status;
}

void MeshMapWidget::drawCentered(QPainter &p, const QPointF &pos, const QString &text)
{
    const QRectF br = p.fontMetrics().boundingRect(text);
    p.drawText(QPointF(pos.x() - br.width() / 2.0, pos.y() + br.height() / 2.0 - p.fontMetrics().ascent() / 2.0), text);
}

void MeshMapWidget::setNodes(const QVector<MeshNodeInfo> &nodes)
{
    m_nodes = nodes;
    update();
}

void MeshMapWidget::setDevices(const QVector<MeshDeviceInfo> &devices)
{
    m_devices = devices;
    update();
}

void MeshMapWidget::setNote(const QString &note)
{
    m_note = note;
    update();
}

void MeshMapWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRect r = rect();
    const bool dark = Theme::isDark();
    const QColor bg = dark ? QColor(0x17, 0x19, 0x1c) : QColor(0xf5, 0xf6, 0xf8);
    const QColor lineColor = dark ? QColor(0x2c, 0x30, 0x36) : QColor(0xd0, 0xd7, 0xde);
    const QColor textColor = dark ? QColor(0xd7, 0xda, 0xe0) : QColor(0x24, 0x29, 0x2f);
    const QColor faintColor = dark ? QColor(0x8b, 0x94, 0x9e) : QColor(0x57, 0x60, 0x69);
    p.fillRect(r, bg);
    m_hoverRects.clear();

    struct Item {
        QString tooltip;
        QColor color;
        int radius;
    };
    QVector<Item> items;
    for (const MeshNodeInfo &node : m_nodes) {
        items.append({QStringLiteral("节点: %1\n状态: %2\n连接数: %3")
                          .arg(node.name, statusLabel(node.status), node.extra),
                      statusColor(node.status), 16});
    }
    for (const MeshDeviceInfo &dev : m_devices) {
        items.append({QStringLiteral("设备: %1\n内网 IP: %2\nIPv6: %3\n最后在线: %4\n状态: %5")
                          .arg(dev.name, dev.ipv4, dev.ipv6, dev.lastSeen,
                               dev.online ? QStringLiteral("在线") : QStringLiteral("离线")),
                      dev.online ? QColor(0x3b, 0x82, 0xf6) : QColor(0x9a, 0xa3, 0xac), 10});
    }

    const int total = items.size();
    const QPointF center(r.width() / 2.0, r.height() * 0.40);

    const double avail = qMin(r.width(), r.height()) * 0.38;
    const double requiredR = total > 0 ? total * 64.0 / (2 * kPi) : 0;
    const double radius = qBound(70.0, qMax(requiredR, 60.0), avail);

    for (int i = 0; i < total; ++i) {
        const double angle = -kPi / 2 + 2 * kPi * i / total;
        const QPointF pos(center.x() + radius * std::cos(angle),
                          center.y() + radius * std::sin(angle));
        p.setPen(QPen(lineColor, 2));
        p.drawLine(center, pos);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xff, 0x73, 0x00));
    p.drawEllipse(center, 36, 36);
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setBold(true);
    f.setPixelSize(12);
    p.setFont(f);
    drawCentered(p, QPointF(center.x(), center.y() - 2), "Cloudflare");
    f.setPixelSize(9);
    f.setBold(false);
    p.setFont(f);
    drawCentered(p, QPointF(center.x(), center.y() + 12), "网络");

    for (int i = 0; i < total; ++i) {
        const double angle = -kPi / 2 + 2 * kPi * i / total;
        const QPointF pos(center.x() + radius * std::cos(angle),
                          center.y() + radius * std::sin(angle));
        p.setPen(Qt::NoPen);
        p.setBrush(items[i].color);
        p.drawEllipse(pos, items[i].radius, items[i].radius);

        const QRectF hitRect(pos.x() - items[i].radius - 4, pos.y() - items[i].radius - 4,
                             (items[i].radius + 4) * 2, (items[i].radius + 4) * 2);
        m_hoverRects.append({hitRect, items[i].tooltip});

        QString label;
        if (i < m_nodes.size())
            label = m_nodes[i].name;
        else
            label = m_devices[i - m_nodes.size()].name;
        if (label.size() > 10)
            label = label.left(9) + "…";
        p.setPen(textColor);
        f = p.font();
        f.setBold(false);
        f.setPixelSize(9);
        p.setFont(f);
        drawCentered(p, QPointF(pos.x(), pos.y() + items[i].radius + 12), label);
    }

    p.setPen(faintColor);
    if (total == 0) {
        QFont nf = p.font();
        nf.setPixelSize(12);
        p.setFont(nf);
        drawCentered(p, QPointF(center.x(), center.y() + 70), m_note.isEmpty() ? "暂无 Mesh 节点和设备" : m_note);
    }

    int lx = 10;
    const int ly = 18;
    const int sw = 10;
    const auto legend = QVector<QPair<QString, QColor>>{{"健康", QColor(0x2f, 0xb3, 0x44)},
                                                         {"降级", QColor(0xf5, 0xa5, 0x24)},
                                                         {"离线", QColor(0xe5, 0x48, 0x4d)},
                                                         {"未启用", QColor(0x8b, 0x95, 0x9e)},
                                                         {"设备在线", QColor(0x3b, 0x82, 0xf6)},
                                                         {"设备离线", QColor(0x9a, 0xa3, 0xac)}};
    for (const auto &item : legend) {
        p.setPen(Qt::NoPen);
        p.setBrush(item.second);
        p.drawRect(QRect(lx, ly - sw, sw, sw));
        p.setPen(faintColor);
        p.drawText(QPoint(lx + sw + 4, ly), item.first);
        lx += sw + 4 + p.fontMetrics().horizontalAdvance(item.first) + 12;
    }
}

void MeshMapWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint pos = event->pos();
    for (const auto &h : m_hoverRects) {
        if (h.first.contains(pos)) {
            QToolTip::showText(mapToGlobal(pos), h.second, this);
            setCursor(Qt::PointingHandCursor);
            return;
        }
    }
    QToolTip::hideText();
    unsetCursor();
    QWidget::mouseMoveEvent(event);
}

void MeshMapWidget::leaveEvent(QEvent *event)
{
    QToolTip::hideText();
    unsetCursor();
    QWidget::leaveEvent(event);
}
