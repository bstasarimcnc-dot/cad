#pragma once
#include "shape.h"
#include <QWidget>
#include <QUndoStack>

class Canvas : public QWidget {
    Q_OBJECT
public:
    enum Tool { ToolLine, ToolRect, ToolCircle, ToolArc };

    explicit Canvas(QWidget *parent = nullptr);

    QUndoStack *undoStack() { return &m_undo; }
    const QVector<Shape> &shapes() const { return m_shapes; }

    // Komutlar tarafından kullanılır (doğrudan çağırmayın, undo bozulur)
    void rawAppend(const Shape &s) { m_shapes.append(s); update(); }
    void rawRemoveLast() { if (!m_shapes.isEmpty()) m_shapes.removeLast(); update(); }
    void rawSetShapes(const QVector<Shape> &v) { m_shapes = v; update(); }

    void setShapesUndoable(const QVector<Shape> &v, const QString &text);
    void zoomToFit();

public slots:
    void setTool(Tool t);
    void setSnap(bool on) { m_snap = on; }

signals:
    void statusMessage(const QString &msg);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;

private:
    QPointF toScreen(const QPointF &w) const;
    QPointF toWorld(const QPointF &s) const;
    QPointF snapped(const QPointF &w) const;
    void drawShape(QPainter &p, const Shape &s) const;
    void drawGrid(QPainter &p);
    void addShape(const Shape &s);
    void resetTool();
    void updateHint();
    Shape previewShape(bool *ok) const;

    QVector<Shape> m_shapes;
    QUndoStack m_undo;

    Tool m_tool = ToolLine;
    QVector<QPointF> m_clicks;   // aracın şu ana kadar aldığı noktalar
    QPointF m_mouse;             // dünya koordinatında fare
    bool m_shift = false;

    // Görünüm
    double m_zoom = 2.0;         // 1 birim = m_zoom piksel
    QPointF m_offset{50, 50};    // dünya (0,0)'ın ekrandaki yeri (sol-alt referanslı)
    bool m_panning = false;
    QPointF m_panStart;
    bool m_snap = true;
    double m_gridStep = 10.0;
};
