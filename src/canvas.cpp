#include "canvas.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QtMath>
#include <limits>

// ---------------- Geri al / ileri al komutları ----------------

class AddShapeCommand : public QUndoCommand {
public:
    AddShapeCommand(Canvas *c, const Shape &s, const QString &text)
        : QUndoCommand(text), m_c(c), m_s(s) {}
    void redo() override { m_c->rawAppend(m_s); }
    void undo() override { m_c->rawRemoveLast(); }
private:
    Canvas *m_c; Shape m_s;
};

class SetShapesCommand : public QUndoCommand {
public:
    SetShapesCommand(Canvas *c, const QVector<Shape> &before, const QVector<Shape> &after,
                     const QString &text)
        : QUndoCommand(text), m_c(c), m_before(before), m_after(after) {}
    void redo() override { m_c->rawSetShapes(m_after); }
    void undo() override { m_c->rawSetShapes(m_before); }
private:
    Canvas *m_c; QVector<Shape> m_before, m_after;
};

// ---------------- Canvas ----------------

Canvas::Canvas(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(30, 33, 40));
    setPalette(pal);
    setMinimumSize(400, 300);
}

QPointF Canvas::toScreen(const QPointF &w) const
{
    return { m_offset.x() + w.x() * m_zoom, height() - (m_offset.y() + w.y() * m_zoom) };
}

QPointF Canvas::toWorld(const QPointF &s) const
{
    return { (s.x() - m_offset.x()) / m_zoom, ((height() - s.y()) - m_offset.y()) / m_zoom };
}

QPointF Canvas::snapped(const QPointF &w) const
{
    if (!m_snap) return w;
    return { qRound(w.x() / m_gridStep) * m_gridStep, qRound(w.y() / m_gridStep) * m_gridStep };
}

void Canvas::setTool(Tool t)
{
    m_tool = t;
    resetTool();
}

void Canvas::resetTool()
{
    m_clicks.clear();
    updateHint();
    update();
}

void Canvas::updateHint()
{
    QString h;
    switch (m_tool) {
    case ToolLine:   h = m_clicks.isEmpty() ? tr("Çizgi: başlangıç noktasına tıklayın") : tr("Çizgi: bitiş noktasına tıklayın"); break;
    case ToolRect:   h = m_clicks.isEmpty() ? tr("Kare: ilk köşeye tıklayın") : tr("Kare: karşı köşeye tıklayın (Shift = dikdörtgen)"); break;
    case ToolCircle: h = m_clicks.isEmpty() ? tr("Daire: merkeze tıklayın") : tr("Daire: yarıçap noktasına tıklayın"); break;
    case ToolArc:
        if (m_clicks.isEmpty())      h = tr("Yay: merkeze tıklayın");
        else if (m_clicks.size()==1) h = tr("Yay: başlangıç noktasına tıklayın (yarıçapı belirler)");
        else                         h = tr("Yay: bitiş noktasına tıklayın (saat yönü tersine)");
        break;
    }
    emit statusMessage(h + tr("   |  Orta tuş/Boşluk+sürükle: kaydır, Tekerlek: yakınlaştır, Esc: iptal"));
}

void Canvas::addShape(const Shape &s)
{
    static const char *names[] = {"Çizgi", "Kare", "Daire", "Yay"};
    m_undo.push(new AddShapeCommand(this, s, tr("%1 ekle").arg(tr(names[s.type]))));
}

void Canvas::setShapesUndoable(const QVector<Shape> &v, const QString &text)
{
    m_undo.push(new SetShapesCommand(this, m_shapes, v, text));
}

// Şu anki tıklamalar + fare konumundan oluşacak şekil
Shape Canvas::previewShape(bool *ok) const
{
    Shape s;
    *ok = false;
    if (m_clicks.isEmpty()) return s;
    const QPointF a = m_clicks[0];
    const QPointF m = m_mouse;

    switch (m_tool) {
    case ToolLine:
        s.type = Shape::Line; s.p1 = a; s.p2 = m; *ok = true; break;
    case ToolRect: {
        QPointF b = m;
        if (!m_shift) { // varsayılan: kare
            double dx = m.x() - a.x(), dy = m.y() - a.y();
            double d = qMax(qAbs(dx), qAbs(dy));
            b = { a.x() + (dx < 0 ? -d : d), a.y() + (dy < 0 ? -d : d) };
        }
        s.type = Shape::Polyline; s.closed = true;
        s.pts = { a, {b.x(), a.y()}, b, {a.x(), b.y()} };
        *ok = true; break;
    }
    case ToolCircle:
        s.type = Shape::Circle; s.center = a;
        s.radius = QLineF(a, m).length(); *ok = s.radius > 0; break;
    case ToolArc:
        if (m_clicks.size() < 2) return s;
        s.type = Shape::Arc; s.center = a;
        s.radius = QLineF(a, m_clicks[1]).length();
        s.startDeg = qRadiansToDegrees(qAtan2(m_clicks[1].y() - a.y(), m_clicks[1].x() - a.x()));
        s.endDeg   = qRadiansToDegrees(qAtan2(m.y() - a.y(), m.x() - a.x()));
        if (s.startDeg < 0) s.startDeg += 360;
        if (s.endDeg < 0)   s.endDeg += 360;
        *ok = s.radius > 0; break;
    }
    return s;
}

void Canvas::drawShape(QPainter &p, const Shape &s) const
{
    switch (s.type) {
    case Shape::Line:
        p.drawLine(toScreen(s.p1), toScreen(s.p2));
        break;
    case Shape::Polyline: {
        QPolygonF poly;
        for (const QPointF &pt : s.pts) poly << toScreen(pt);
        if (s.closed) p.drawPolygon(poly); else p.drawPolyline(poly);
        break;
    }
    case Shape::Circle: {
        double r = s.radius * m_zoom;
        p.drawEllipse(toScreen(s.center), r, r);
        break;
    }
    case Shape::Arc: {
        double sweep = s.endDeg - s.startDeg;
        while (sweep <= 0) sweep += 360;   // DXF: hep saat yönü tersine
        const int steps = qMax(8, int(sweep / 2));
        QPainterPath path;
        for (int i = 0; i <= steps; ++i) {
            double a = qDegreesToRadians(s.startDeg + sweep * i / steps);
            QPointF w(s.center.x() + s.radius * qCos(a), s.center.y() + s.radius * qSin(a));
            if (i == 0) path.moveTo(toScreen(w)); else path.lineTo(toScreen(w));
        }
        p.drawPath(path);
        break;
    }
    }
}

void Canvas::drawGrid(QPainter &p)
{
    double step = m_gridStep;
    while (step * m_zoom < 8) step *= 5;    // çok sık olmasın
    const QPointF w0 = toWorld({0, double(height())});
    const QPointF w1 = toWorld({double(width()), 0});

    p.setPen(QPen(QColor(45, 49, 58), 0));
    for (double x = std::floor(w0.x() / step) * step; x <= w1.x(); x += step)
        p.drawLine(toScreen({x, w0.y()}), toScreen({x, w1.y()}));
    for (double y = std::floor(w0.y() / step) * step; y <= w1.y(); y += step)
        p.drawLine(toScreen({w0.x(), y}), toScreen({w1.x(), y}));

    // Eksenler
    p.setPen(QPen(QColor(150, 60, 60), 0));
    p.drawLine(toScreen({w0.x(), 0}), toScreen({w1.x(), 0}));
    p.setPen(QPen(QColor(60, 150, 60), 0));
    p.drawLine(toScreen({0, w0.y()}), toScreen({0, w1.y()}));
}

void Canvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawGrid(p);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(230, 230, 230), 1.5));
    for (const Shape &s : m_shapes) drawShape(p, s);

    // Önizleme
    bool ok;
    Shape prev = previewShape(&ok);
    if (ok) {
        p.setPen(QPen(QColor(255, 190, 60), 1.2, Qt::DashLine));
        drawShape(p, prev);
    }
    if (m_tool == ToolArc && m_clicks.size() == 1) {  // yarıçap çizgisi
        p.setPen(QPen(QColor(255, 190, 60), 1, Qt::DotLine));
        p.drawLine(toScreen(m_clicks[0]), toScreen(m_mouse));
    }

    // İmleç artısı
    QPointF c = toScreen(m_mouse);
    p.setPen(QPen(QColor(120, 200, 255), 1));
    p.drawLine(c + QPointF(-8, 0), c + QPointF(8, 0));
    p.drawLine(c + QPointF(0, -8), c + QPointF(0, 8));

    p.setPen(QColor(170, 170, 170));
    p.drawText(10, height() - 10,
               QString("X: %1   Y: %2").arg(m_mouse.x(), 0, 'f', 2).arg(m_mouse.y(), 0, 'f', 2));
}

void Canvas::mousePressEvent(QMouseEvent *e)
{
    setFocus();
    if (e->button() == Qt::MiddleButton ||
        (e->button() == Qt::LeftButton && (e->modifiers() & Qt::AltModifier))) {
        m_panning = true;
        m_panStart = e->position();
        setCursor(Qt::ClosedHandCursor);
        return;
    }
    if (e->button() == Qt::RightButton) { resetTool(); return; }
    if (e->button() != Qt::LeftButton) return;

    m_shift = e->modifiers() & Qt::ShiftModifier;
    m_mouse = snapped(toWorld(e->position()));
    m_clicks.append(m_mouse);

    const int needed = (m_tool == ToolArc) ? 3 : 2;
    if (m_clicks.size() >= needed) {
        bool ok;
        Shape s = previewShape(&ok);
        if (ok) addShape(s);
        m_clicks.clear();
    }
    updateHint();
    update();
}

void Canvas::mouseMoveEvent(QMouseEvent *e)
{
    if (m_panning) {
        QPointF d = e->position() - m_panStart;
        m_panStart = e->position();
        m_offset += QPointF(d.x(), -d.y());
    }
    m_shift = e->modifiers() & Qt::ShiftModifier;
    m_mouse = snapped(toWorld(e->position()));
    update();
}

void Canvas::mouseReleaseEvent(QMouseEvent *e)
{
    if (m_panning && (e->button() == Qt::MiddleButton || e->button() == Qt::LeftButton)) {
        m_panning = false;
        unsetCursor();
    }
}

void Canvas::wheelEvent(QWheelEvent *e)
{
    const QPointF before = toWorld(e->position());
    double factor = e->angleDelta().y() > 0 ? 1.2 : 1.0 / 1.2;
    m_zoom = qBound(0.01, m_zoom * factor, 1000.0);
    // Fare altındaki nokta sabit kalsın
    const QPointF after = toScreen(before);
    m_offset += QPointF(e->position().x() - after.x(), -(e->position().y() - after.y()));
    update();
}

void Canvas::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Escape) { resetTool(); return; }
    QWidget::keyPressEvent(e);
}

void Canvas::zoomToFit()
{
    if (m_shapes.isEmpty()) { m_zoom = 2.0; m_offset = {50, 50}; update(); return; }
    double minX = std::numeric_limits<double>::max(), minY = minX;
    double maxX = -minX, maxY = -minX;
    auto add = [&](QPointF p) {
        minX = qMin(minX, p.x()); maxX = qMax(maxX, p.x());
        minY = qMin(minY, p.y()); maxY = qMax(maxY, p.y());
    };
    for (const Shape &s : m_shapes) {
        switch (s.type) {
        case Shape::Line: add(s.p1); add(s.p2); break;
        case Shape::Polyline: for (auto &p : s.pts) add(p); break;
        case Shape::Circle: case Shape::Arc:
            add(s.center - QPointF(s.radius, s.radius));
            add(s.center + QPointF(s.radius, s.radius)); break;
        }
    }
    double w = qMax(maxX - minX, 1e-6), h = qMax(maxY - minY, 1e-6);
    m_zoom = 0.9 * qMin(width() / w, height() / h);
    m_offset = { (width() - w * m_zoom) / 2 - minX * m_zoom,
                 (height() - h * m_zoom) / 2 - minY * m_zoom };
    update();
}
