#pragma once
// Move / rotate gizmo shared by the Move/Copy session (DirectEditor) and the direct manipulation
// of selected bodies (Workspace): 3 translation arrows X / Y / Z and 3 rotation arcs, drawn with a
// constant size on screen around a world-space center.

#include <QPointF>
#include <vector>

#include "model/Math.h"
#include "model/Document.h"

class QPainter;

namespace silex {
struct ModelSnapshot;
}

namespace silex::ui {

class Viewport;

namespace gizmo {

extern const Vec3 kAxes[3];

/// Length of the arrows in world units (80 px on screen).
double worldLength(const Viewport* vp);
/// Rotation arc around `axis` (0 X, 1 Y, 2 Z) centered on `c`, in screen coordinates.
std::vector<QPointF> arcPoints(const Viewport* vp, int axis, const Vec3& c, double r);
/// Handle under `px`: 0..2 arrows X Y Z, 3..5 arcs X Y Z, -1 none.
int hit(const Viewport* vp, const Vec3& c, double len, QPointF px);
/// Draws the arrows and arcs; `hot` is the hovered / dragged handle (-1 none).
void paint(QPainter& p, const Viewport* vp, const Vec3& c, double len, int hot);
/// Parameter along the world axis line (o, axis) closest to the camera ray through `px`.
double axisParam(const Viewport* vp, QPointF px, const Vec3& o, int axis);
/// Angle (degrees) turned around `axis` through `c` by a drag from px0 to px.
double dragAngle(const Viewport* vp, const Vec3& c, int axis, QPointF px0, QPointF px);
/// Bounding box of the given bodies in the snapshot (invalid when none is found).
BBox bodiesBox(const ModelSnapshot& snap, const std::vector<Uuid>& bodies);

}  // namespace gizmo
}  // namespace silex::ui
