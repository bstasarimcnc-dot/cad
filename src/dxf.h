#pragma once
#include "shape.h"
#include <QString>

namespace Dxf {
// ASCII DXF (R12 uyumlu) olarak kaydeder. Hata olursa false döner.
bool save(const QString &fileName, const QVector<Shape> &shapes, QString *error = nullptr);

// LINE, CIRCLE, ARC, LWPOLYLINE, POLYLINE varlıklarını okur.
bool load(const QString &fileName, QVector<Shape> &shapes, QString *error = nullptr);
}
