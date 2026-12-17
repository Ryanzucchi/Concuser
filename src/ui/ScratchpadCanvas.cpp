#include "ui/ScratchpadCanvas.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPointingDevice>
#include <QTabletEvent>
#include <cmath>

namespace concuser {

namespace {
constexpr int kMaxUndoHistory = 50;

qreal round1(qreal v) {
    return std::round(v * 10.0) / 10.0;
}
} // namespace

ScratchpadCanvas::ScratchpadCanvas(QWidget* parent)
    : QWidget(parent) {
    setMinimumSize(260, 240);
    setAttribute(Qt::WA_StaticContents);
    setMouseTracking(false);
    setCursor(Qt::CrossCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ScratchpadCanvas::setPenColor(const QColor& color) {
    m_penColor = color;
}

void ScratchpadCanvas::setPenWidth(qreal width) {
    m_penWidth = std::clamp(width, 1.0, 24.0);
}

void ScratchpadCanvas::setEraserMode(bool enabled) {
    m_eraserMode = enabled;
}

void ScratchpadCanvas::setShowGrid(bool show) {
    if (m_showGrid != show) {
        m_showGrid = show;
        update();
    }
}

void ScratchpadCanvas::pushUndoSnapshot() {
    m_undoStack.append(m_strokes);
    if (m_undoStack.size() > kMaxUndoHistory) {
        m_undoStack.removeFirst();
    }
    m_redoStack.clear();
    emit historyChanged();
}

void ScratchpadCanvas::undo() {
    if (m_undoStack.isEmpty()) {
        return;
    }
    m_redoStack.append(m_strokes);
    m_strokes = m_undoStack.takeLast();
    redrawInkLayer();
    update();
    emit historyChanged();
    emit modified();
}

void ScratchpadCanvas::redo() {
    if (m_redoStack.isEmpty()) {
        return;
    }
    m_undoStack.append(m_strokes);
    m_strokes = m_redoStack.takeLast();
    redrawInkLayer();
    update();
    emit historyChanged();
    emit modified();
}

void ScratchpadCanvas::clearAll() {
    if (m_strokes.isEmpty()) {
        return;
    }
    pushUndoSnapshot();
    m_strokes.clear();
    redrawInkLayer();
    update();
    emit modified();
}

QString ScratchpadCanvas::toJson() const {
    QJsonArray arr;
    for (const Stroke& stroke : m_strokes) {
        if (stroke.points.isEmpty()) {
            continue;
        }
        QJsonObject obj;
        obj.insert(QStringLiteral("c"), stroke.color.name(QColor::HexRgb));
        obj.insert(QStringLiteral("w"), round1(stroke.width));
        obj.insert(QStringLiteral("e"), stroke.isEraser);

        QJsonArray pts;
        for (const StrokePoint& pt : stroke.points) {
            QJsonArray pair;
            pair.append(round1(pt.x));
            pair.append(round1(pt.y));
            pair.append(round1(pt.pressure));
            pts.append(pair);
        }
        obj.insert(QStringLiteral("p"), pts);
        arr.append(obj);
    }

    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

void ScratchpadCanvas::fromJson(const QString& json) {
    m_drawing = false;
    m_strokes.clear();
    m_undoStack.clear();
    m_redoStack.clear();

    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
    if (doc.isArray()) {
        const QJsonArray arr = doc.array();
        for (const QJsonValue& val : arr) {
            if (!val.isObject()) {
                continue;
            }
            const QJsonObject obj = val.toObject();
            Stroke stroke;
            stroke.color = QColor(obj.value(QStringLiteral("c")).toString(QStringLiteral("#1e293b")));
            if (!stroke.color.isValid()) {
                stroke.color = QColor(QStringLiteral("#1e293b"));
            }
            stroke.width = std::clamp(obj.value(QStringLiteral("w")).toDouble(3.0), 1.0, 32.0);
            stroke.isEraser = obj.value(QStringLiteral("e")).toBool(false);

            const QJsonArray pts = obj.value(QStringLiteral("p")).toArray();
            stroke.points.reserve(pts.size());
            for (const QJsonValue& pVal : pts) {
                const QJsonArray pair = pVal.toArray();
                if (pair.size() >= 2) {
                    StrokePoint pt;
                    pt.x = pair.at(0).toDouble();
                    pt.y = pair.at(1).toDouble();
                    pt.pressure = pair.size() >= 3 ? std::clamp(pair.at(2).toDouble(1.0), 0.15, 1.0) : 1.0;
                    stroke.points.append(pt);
                }
            }
            if (!stroke.points.isEmpty()) {
                m_strokes.append(std::move(stroke));
            }
        }
    }

    redrawInkLayer();
    update();
    emit historyChanged();
}

void ScratchpadCanvas::ensureInkLayer() {
    const qreal dpr = devicePixelRatioF();
    const QSize targetSize(
        std::max(1, static_cast<int>(std::ceil(width() * dpr))),
        std::max(1, static_cast<int>(std::ceil(height() * dpr))));

    if (m_inkLayer.size() != targetSize || std::abs(m_inkLayer.devicePixelRatio() - dpr) > 0.01) {
        m_inkLayer = QImage(targetSize, QImage::Format_ARGB32_Premultiplied);
        m_inkLayer.setDevicePixelRatio(dpr);
        redrawInkLayer();
    }
}

void ScratchpadCanvas::redrawInkLayer() {
    if (m_inkLayer.isNull()) {
        return;
    }
    m_inkLayer.fill(Qt::transparent);
    QPainter painter(&m_inkLayer);
    painter.setRenderHint(QPainter::Antialiasing, true);
    for (const Stroke& stroke : m_strokes) {
        drawFullStroke(painter, stroke);
    }
    if (m_drawing && !m_currentStroke.points.isEmpty()) {
        drawFullStroke(painter, m_currentStroke);
    }
}

void ScratchpadCanvas::drawStrokeSegment(
    QPainter& painter,
    const Stroke& stroke,
    int fromIndex,
    int toIndex) const {
    if (stroke.points.isEmpty() || fromIndex < 0 || toIndex >= stroke.points.size()) {
        return;
    }

    if (stroke.isEraser) {
        painter.setCompositionMode(QPainter::CompositionMode_Clear);
    } else {
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    }

    const StrokePoint& p1 = stroke.points.at(fromIndex);
    const StrokePoint& p2 = stroke.points.at(toIndex);
    const qreal avgPressure = (p1.pressure + p2.pressure) * 0.5;
    const qreal effectiveWidth = stroke.isEraser
        ? std::max(12.0, stroke.width * 3.5)
        : std::max(1.2, stroke.width * (0.45 + 0.55 * avgPressure));

    QPen pen(stroke.isEraser ? Qt::transparent : stroke.color, effectiveWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);

    if (fromIndex == toIndex) {
        painter.drawPoint(QPointF(p1.x, p1.y));
    } else {
        painter.drawLine(QPointF(p1.x, p1.y), QPointF(p2.x, p2.y));
    }
}

void ScratchpadCanvas::drawFullStroke(QPainter& painter, const Stroke& stroke) const {
    if (stroke.points.isEmpty()) {
        return;
    }
    if (stroke.points.size() == 1) {
        drawStrokeSegment(painter, stroke, 0, 0);
        return;
    }
    for (int i = 1; i < stroke.points.size(); ++i) {
        drawStrokeSegment(painter, stroke, i - 1, i);
    }
}

void ScratchpadCanvas::paintEvent(QPaintEvent* /*event*/) {
    ensureInkLayer();

    QPainter painter(this);
    painter.fillRect(rect(), QColor(QStringLiteral("#fdfdfb")));

    if (m_showGrid) {
        constexpr int step = 24;
        painter.setPen(QPen(QColor(QStringLiteral("#e5e7eb")), 1.0));
        for (int x = step; x < width(); x += step) {
            painter.drawLine(x, 0, x, height());
        }
        for (int y = step; y < height(); y += step) {
            painter.drawLine(0, y, width(), y);
        }
    }

    painter.drawImage(0, 0, m_inkLayer);
}

void ScratchpadCanvas::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    ensureInkLayer();
    redrawInkLayer();
}

void ScratchpadCanvas::beginStroke(const QPointF& pos, qreal pressure, bool forceEraser) {
    ensureInkLayer();
    pushUndoSnapshot();

    m_drawing = true;
    m_currentStroke = Stroke{};
    m_currentStroke.color = m_penColor;
    m_currentStroke.width = m_penWidth;
    m_currentStroke.isEraser = forceEraser || m_eraserMode;
    m_currentStroke.points.append(StrokePoint{pos.x(), pos.y(), std::clamp(pressure, 0.2, 1.0)});

    QPainter painter(&m_inkLayer);
    painter.setRenderHint(QPainter::Antialiasing, true);
    drawStrokeSegment(painter, m_currentStroke, 0, 0);
    update();
}

void ScratchpadCanvas::appendStrokePoint(const QPointF& pos, qreal pressure) {
    if (!m_drawing || m_currentStroke.points.isEmpty()) {
        return;
    }
    const StrokePoint& last = m_currentStroke.points.last();
    const qreal dx = pos.x() - last.x;
    const qreal dy = pos.y() - last.y;
    if ((dx * dx + dy * dy) < 2.25) {
        return; // Filter micro-jitter for lighter JSON & smoother lines
    }

    m_currentStroke.points.append(StrokePoint{pos.x(), pos.y(), std::clamp(pressure, 0.2, 1.0)});
    const int lastIdx = m_currentStroke.points.size() - 1;

    QPainter painter(&m_inkLayer);
    painter.setRenderHint(QPainter::Antialiasing, true);
    drawStrokeSegment(painter, m_currentStroke, lastIdx - 1, lastIdx);
    update();
}

void ScratchpadCanvas::endStroke() {
    if (!m_drawing) {
        return;
    }
    m_drawing = false;
    if (!m_currentStroke.points.isEmpty()) {
        m_strokes.append(m_currentStroke);
        m_currentStroke = Stroke{};
        emit modified();
    }
    update();
}

void ScratchpadCanvas::mousePressEvent(QMouseEvent* event) {
    if (m_tabletActive) {
        return;
    }
    if (event->button() == Qt::LeftButton) {
        beginStroke(event->position(), 1.0, false);
        event->accept();
    } else if (event->button() == Qt::RightButton) {
        beginStroke(event->position(), 1.0, true);
        event->accept();
    } else {
        QWidget::mousePressEvent(event);
    }
}

void ScratchpadCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (m_tabletActive) {
        return;
    }
    if (m_drawing && (event->buttons() & (Qt::LeftButton | Qt::RightButton))) {
        appendStrokePoint(event->position(), 1.0);
        event->accept();
    } else {
        QWidget::mouseMoveEvent(event);
    }
}

void ScratchpadCanvas::mouseReleaseEvent(QMouseEvent* event) {
    if (m_tabletActive) {
        return;
    }
    if (m_drawing && (event->button() == Qt::LeftButton || event->button() == Qt::RightButton)) {
        endStroke();
        event->accept();
    } else {
        QWidget::mouseReleaseEvent(event);
    }
}

void ScratchpadCanvas::tabletEvent(QTabletEvent* event) {
    const bool stylusEraser = event->pointerType() == QPointingDevice::PointerType::Eraser;
    switch (event->type()) {
    case QEvent::TabletPress:
        m_tabletActive = true;
        beginStroke(event->position(), event->pressure(), stylusEraser);
        event->accept();
        break;
    case QEvent::TabletMove:
        if (m_drawing) {
            appendStrokePoint(event->position(), event->pressure());
        }
        event->accept();
        break;
    case QEvent::TabletRelease:
        endStroke();
        m_tabletActive = false;
        event->accept();
        break;
    default:
        QWidget::tabletEvent(event);
        break;
    }
}

} // namespace concuser
