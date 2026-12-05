#pragma once
// UI-side selection: identifiers only (body/sketch UUID + persistent name), never shapes.

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "model/Math.h"
#include "model/TopoRef.h"
#include "model/Uuid.h"

namespace silex::ui {

enum class SelKind { None, Face, Edge, Profile, OriginPlane, Body };

struct SelItem
{
    SelKind kind = SelKind::None;
    Uuid owner;          ///< body id (Face/Edge) or sketch id (Profile)
    std::string name;    ///< persistent name / region key / "XY" "XZ" "YZ"
    GeomSignature sig;
    int object = -1;     ///< index of the body / profile in the snapshot
    int index = -1;      ///< face / edge index in the mesh
    bool planar = false;
    Placement plane;

    bool valid() const { return kind != SelKind::None; }
    bool sameAs(const SelItem& o) const { return kind == o.kind && owner == o.owner && name == o.name && index == o.index; }
    TopoRef ref() const { return TopoRef{name, sig}; }
};


/// Selection policy shared by mouse handlers: repeated single clicks never drill down.
inline SelItem clickTarget(const SelItem& hit, const SelItem& body, bool bodyFirst, bool doubleClick)
{
    if (hit.kind != SelKind::Face && hit.kind != SelKind::Edge)
        return hit;
    if (bodyFirst != doubleClick && body.kind == SelKind::Body && body.owner == hit.owner)
        return body;
    return hit;
}

inline std::vector<SelItem> selectionAfterPick(const std::vector<SelItem>& previous, const SelItem& pick,
                                               bool additive)
{
    std::vector<SelItem> sel = additive ? previous : std::vector<SelItem>{};
    if (!pick.valid())
        return sel;
    // Whole-body and subshape selection on the same body are mutually exclusive.
    std::erase_if(sel, [&](const SelItem& s) {
        return s.owner == pick.owner && ((s.kind == SelKind::Body) != (pick.kind == SelKind::Body));
    });
    auto it = std::find_if(sel.begin(), sel.end(), [&](const SelItem& s) { return s.sameAs(pick); });
    if (it != sel.end())
        sel.erase(it);
    else
        sel.push_back(pick);
    return sel;
}

namespace SelFilter {
enum : uint32_t {
    Faces = 1,
    Edges = 2,
    Profiles = 4,
    OriginPlanes = 8,
    PlanarOnly = 16,
    Model = Faces | Edges,
    All = Faces | Edges | Profiles,
};
}

}  // namespace silex::ui
