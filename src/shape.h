#pragma once
#include <QPointF>
#include <QVector>

// Tüm koordinatlar "dünya" (çizim) koordinatıdır: Y yukarı doğru (DXF ile aynı).
struct Shape {
    enum Type { Line, Polyline, Circle, Arc };
    Type type = Line;

    QPointF p1, p2;            // Line
    QVector<QPointF> pts;      // Polyline (kare/dikdörtgen burada)
    bool closed = false;       // Polyline kapalı mı

    QPointF center;            // Circle / Arc
    double radius = 0.0;
    double startDeg = 0.0;     // Arc: başlangıç açısı (derece, saat yönü tersine)
    double endDeg = 0.0;       // Arc: bitiş açısı
};
