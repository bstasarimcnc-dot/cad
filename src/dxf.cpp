#include "dxf.h"
#include <QFile>
#include <QTextStream>
#include <QPair>

namespace {

void pair(QTextStream &out, int code, const QString &value)
{
    out << code << "\n" << value << "\n";
}
void pair(QTextStream &out, int code, double value)
{
    out << code << "\n" << QString::number(value, 'f', 6) << "\n";
}

using Group = QPair<int, QString>;

double num(const QString &s) { return s.trimmed().toDouble(); }

} // namespace

bool Dxf::save(const QString &fileName, const QVector<Shape> &shapes, QString *error)
{
    QFile f(fileName);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = f.errorString();
        return false;
    }
    QTextStream out(&f);

    pair(out, 0, "SECTION");
    pair(out, 2, "HEADER");
    pair(out, 9, "$ACADVER");
    pair(out, 1, "AC1009");          // R12
    pair(out, 0, "ENDSEC");

    pair(out, 0, "SECTION");
    pair(out, 2, "ENTITIES");

    for (const Shape &s : shapes) {
        switch (s.type) {
        case Shape::Line:
            pair(out, 0, "LINE");
            pair(out, 8, "0");
            pair(out, 10, s.p1.x()); pair(out, 20, s.p1.y()); pair(out, 30, 0.0);
            pair(out, 11, s.p2.x()); pair(out, 21, s.p2.y()); pair(out, 31, 0.0);
            break;
        case Shape::Circle:
            pair(out, 0, "CIRCLE");
            pair(out, 8, "0");
            pair(out, 10, s.center.x()); pair(out, 20, s.center.y()); pair(out, 30, 0.0);
            pair(out, 40, s.radius);
            break;
        case Shape::Arc:
            pair(out, 0, "ARC");
            pair(out, 8, "0");
            pair(out, 10, s.center.x()); pair(out, 20, s.center.y()); pair(out, 30, 0.0);
            pair(out, 40, s.radius);
            pair(out, 50, s.startDeg);
            pair(out, 51, s.endDeg);
            break;
        case Shape::Polyline:
            // R12 tarzı POLYLINE + VERTEX + SEQEND (her CAD programı okur)
            pair(out, 0, "POLYLINE");
            pair(out, 8, "0");
            pair(out, 66, "1");
            pair(out, 10, 0.0); pair(out, 20, 0.0); pair(out, 30, 0.0);
            pair(out, 70, s.closed ? "1" : "0");
            for (const QPointF &p : s.pts) {
                pair(out, 0, "VERTEX");
                pair(out, 8, "0");
                pair(out, 10, p.x()); pair(out, 20, p.y()); pair(out, 30, 0.0);
            }
            pair(out, 0, "SEQEND");
            pair(out, 8, "0");
            break;
        }
    }

    pair(out, 0, "ENDSEC");
    pair(out, 0, "EOF");
    return true;
}

bool Dxf::load(const QString &fileName, QVector<Shape> &shapes, QString *error)
{
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = f.errorString();
        return false;
    }
    QTextStream in(&f);

    // 1) Dosyayı (kod, değer) çiftlerine ayır
    QVector<Group> groups;
    while (!in.atEnd()) {
        QString codeLine = in.readLine();
        if (in.atEnd() && codeLine.trimmed().isEmpty()) break;
        QString value = in.readLine();
        bool ok = false;
        int code = codeLine.trimmed().toInt(&ok);
        if (!ok) {
            if (error) *error = QObject::tr("Geçersiz DXF (ikili DXF desteklenmez).");
            return false;
        }
        groups.append({code, value.trimmed()});
    }

    // 2) ENTITIES bölümündeki varlıkları grupla
    shapes.clear();
    bool inEntities = false;
    int i = 0;
    const int n = groups.size();

    // Açık POLYLINE (R12) için geçici durum
    bool inPolyline = false;
    Shape poly;

    while (i < n) {
        const Group g = groups[i];
        if (g.first == 0 && g.second == "SECTION") {
            if (i + 1 < n && groups[i + 1].first == 2)
                inEntities = (groups[i + 1].second == "ENTITIES");
            i += 2;
            continue;
        }
        if (g.first == 0 && g.second == "ENDSEC") { inEntities = false; ++i; continue; }
        if (!inEntities || g.first != 0) { ++i; continue; }

        // Bir varlık: g.second türü; sonraki 0 koduna kadar olan gruplar
        const QString type = g.second;
        int j = i + 1;
        QVector<Group> body;
        while (j < n && groups[j].first != 0) body.append(groups[j++]);
        i = j;

        auto get = [&](int code, double def = 0.0) {
            for (const Group &b : body) if (b.first == code) return num(b.second);
            return def;
        };

        if (type == "LINE") {
            Shape s; s.type = Shape::Line;
            s.p1 = {get(10), get(20)};
            s.p2 = {get(11), get(21)};
            shapes.append(s);
        } else if (type == "CIRCLE") {
            Shape s; s.type = Shape::Circle;
            s.center = {get(10), get(20)};
            s.radius = get(40);
            shapes.append(s);
        } else if (type == "ARC") {
            Shape s; s.type = Shape::Arc;
            s.center = {get(10), get(20)};
            s.radius = get(40);
            s.startDeg = get(50);
            s.endDeg = get(51);
            shapes.append(s);
        } else if (type == "LWPOLYLINE") {
            Shape s; s.type = Shape::Polyline;
            s.closed = (int(get(70)) & 1);
            double x = 0; bool haveX = false;
            for (const Group &b : body) {
                if (b.first == 10) { x = num(b.second); haveX = true; }
                else if (b.first == 20 && haveX) { s.pts.append({x, num(b.second)}); haveX = false; }
            }
            if (s.pts.size() >= 2) shapes.append(s);
        } else if (type == "POLYLINE") {
            inPolyline = true;
            poly = Shape(); poly.type = Shape::Polyline;
            poly.closed = (int(get(70)) & 1);
        } else if (type == "VERTEX" && inPolyline) {
            poly.pts.append({get(10), get(20)});
        } else if (type == "SEQEND" && inPolyline) {
            inPolyline = false;
            if (poly.pts.size() >= 2) shapes.append(poly);
        }
        // Diğer varlıklar (TEXT, SPLINE vb.) yok sayılır
    }
    return true;
}
