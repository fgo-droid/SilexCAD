#include "MoveGizmo.h"

#include <QPainter>
#include <QPolygonF>
#include <algorithm>
#include <cmath>

#include "Viewport.h"
#include "model/RenderModel.h"

namespace silex::ui::gizmo {

const Vec3 kAxes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

namespace {

const QColor kAxisColors[3] = {QColor(0xe0, 0x60, 0x60), QColor(0x70, 0xc8, 0x70), QColor(0x4a, 0xa3, 0xff)};

QVector3D toQ(const Vec3& v) { return {float(v.x), float(v.y), float(v.z)}; }

double segDist(QPointF p, QPointF a, QPointF b)
{
    const QPointF d = b - a;
    const double l2 = d.x() * d.x() + d.y() * d.y();
    double t = l2 > 1e-12 ? ((p.x() - a.x()) * d.x() + (p.y() - a.y()) * d.y()) / l2 : 0;
    t = std::clamp(t, 0.0, 1.0);
    const QPointF f = a + d * t;
    return std::hypot(p.x() - f.x(), p.y() - f.y());
}

}  // namespace

double worldLength(const Viewport* vp) { return vp->camera().pixelSize(vp->logicalSize()) * 80; }

std::vector<QPointF> arcPoints(const Viewport* vp, int axis, const Vec3& c, double r)
{
    const Vec3 u = kAxes[(axis + 1) % 3], v = kAxes[(axis + 2) % 3];
    std::vector<QPointF> pts;
    for (int k = 0; k <= 48; ++k) {
        const double t = 2 * kPi * k / 48;
        QPointF q;
        if (vp->toScreen(c + u * (r * std::cos(t)) + v * (r * std::sin(t)), &q))
            pts.push_back(q);
    }
    return pts;
}

int hit(const Viewport* vp, const Vec3& c, double len, QPointF px)
{
    QPointF s0, s1;
    for (int a = 0; a < 3; ++a)
        if (vp->toScreen(c, &s0) && vp->toScreen(c + kAxes[a] * len, &s1) &&
            std::hypot(px.x() - s1.x(), px.y() - s1.y()) < 11)
            return a;
    for (int a = 0; a < 3; ++a) {
        const auto pts = arcPoints(vp, a, c, len * 0.62);
        for (size_t k = 1; k < pts.size(); ++k)
            if (segDist(px, pts[k - 1], pts[k]) < 5)
                return 3 + a;
    }
    return -1;
}

void paint(QPainter& p, const Viewport* vp, const Vec3& c, double len, int hot)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    for (int a = 0; a < 3; ++a) {  // rotation arcs
        const auto pts = arcPoints(vp, a, c, len * 0.62);
        QColor col = kAxisColors[a];
        col.setAlpha(hot == 3 + a ? 255 : 150);
        p.setPen(QPen(col, hot == 3 + a ? 3.2 : 2.0));
        p.drawPolyline(pts.data(), int(pts.size()));
    }
    QPointF s0, s1;
    for (int a = 0; a < 3; ++a)  // translation arrows
        if (vp->toScreen(c, &s0) && vp->toScreen(c + kAxes[a] * len, &s1)) {
            const QColor col = hot == a ? QColor(0xff, 0xd0, 0x40) : kAxisColors[a];
            p.setPen(QPen(col, 2.6, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(s0, s1);
            QPointF d = s1 - s0;
            const double l = std::hypot(d.x(), d.y());
            if (l > 1) {
                d /= l;
                const QPointF n(-d.y(), d.x());
                p.setBrush(col);
                p.drawPolygon(QPolygonF{s1 + d * 12, s1 + n * 6, s1 - n * 6});
                p.setBrush(Qt::NoBrush);
            }
        }
    p.restore();
}

double axisParam(const Viewport* vp, QPointF px, const Vec3& o, int axis)
{
    const Ray r = vp->camera().ray(px, vp->logicalSize());
    const QVector3D O = toQ(o), D = toQ(kAxes[axis]);
    const QVector3D w0 = O - r.origin;
    const float b = QVector3D::dotProduct(D, r.dir);
    const float dd = QVector3D::dotProduct(D, w0);
    const float e = QVector3D::dotProduct(r.dir, w0);
    const float denom = 1.f - b * b;
    return std::abs(denom) < 1e-6f ? 0 : (b * e - dd) / denom;
}

double dragAngle(const Viewport* vp, const Vec3& c, int axis, QPointF px0, QPointF px)
{
    QPointF sc;
    vp->toScreen(c, &sc);
    const double a0 = std::atan2(px0.y() - sc.y(), px0.x() - sc.x());
    const double a1 = std::atan2(px.y() - sc.y(), px.x() - sc.x());
    // screen y is down; turn the right way depending on whether the axis faces the camera
    const double sign = QVector3D::dotProduct(vp->camera().forward(), toQ(kAxes[axis])) > 0 ? 1.0 : -1.0;
    return sign * (a1 - a0) * 180.0 / kPi;
}

BBox bodiesBox(const ModelSnapshot& snap, const std::vector<Uuid>& bodies)
{
    BBox box;
    for (const auto& b : snap.bodies)
        if (std::find(bodies.begin(), bodies.end(), b.id) != bodies.end() && b.mesh.bbox.valid())
            box.add(b.mesh.bbox);
    return box;
}

}  // namespace silex::ui::gizmo
