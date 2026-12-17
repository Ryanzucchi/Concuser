#pragma once

#include <QColor>
#include <QImage>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>

namespace concuser {

struct StrokePoint {
    qreal x = 0.0;
    qreal y = 0.0;
    qreal pressure = 1.0;
};

struct Stroke {
    QColor color = QColor(QStringLiteral("#1e293b"));
    qreal width = 3.0;
    bool isEraser = false;
    QVector<StrokePoint> points;
};

class ScratchpadCanvas : public QWidget {
    Q_OBJECT

public:
    explicit ScratchpadCanvas(QWidget* parent = nullptr);

    void setPenColor(const QColor& color);
    QColor penColor() const { return m_penColor; }

    void setPenWidth(qreal width);
    qreal penWidth() const { return m_penWidth; }

    void setEraserMode(bool enabled);
    bool isEraserMode() const { return m_eraserMode; }

    void setShowGrid(bool show);
    bool showGrid() const { return m_showGrid; }

    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }

    void undo();
    void redo();
    void clearAll();

    QString toJson() const;
    void fromJson(const QString& json);

signals:
    void modified();
    void historyChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void tabletEvent(QTabletEvent* event) override;

private:
    void beginStroke(const QPointF& pos, qreal pressure, bool forceEraser);
    void appendStrokePoint(const QPointF& pos, qreal pressure);
    void endStroke();
    void pushUndoSnapshot();
    void ensureInkLayer();
    void redrawInkLayer();
    void drawStrokeSegment(QPainter& painter, const Stroke& stroke, int fromIndex, int toIndex) const;
    void drawFullStroke(QPainter& painter, const Stroke& stroke) const;

    QColor m_penColor = QColor(QStringLiteral("#1e293b"));
    qreal m_penWidth = 3.0;
    bool m_eraserMode = false;
    bool m_showGrid = true;

    bool m_drawing = false;
    bool m_tabletActive = false;
    Stroke m_currentStroke;

    QVector<Stroke> m_strokes;
    QVector<QVector<Stroke>> m_undoStack;
    QVector<QVector<Stroke>> m_redoStack;

    QImage m_inkLayer;
};

} // namespace concuser
