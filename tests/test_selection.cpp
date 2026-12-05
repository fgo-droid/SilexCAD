#include <gtest/gtest.h>
#include "app/Selection.h"

using namespace silex::ui;
namespace {
SelItem item(SelKind kind, const char* owner, const char* name)
{
    SelItem s;
    s.kind = kind;
    s.owner = owner;
    s.name = name;
    return s;
}
const auto lid = item(SelKind::Body, "lid", "Lid");
const auto base = item(SelKind::Body, "base", "Base");
const auto face = item(SelKind::Face, "lid", "top");
}

TEST(SelectionClicks, RepeatedSingleClicksSelectOnlyLid)
{
    auto sel = selectionAfterPick({base}, clickTarget(face, lid, true, false), false);
    sel = selectionAfterPick(sel, clickTarget(face, lid, true, false), false);
    ASSERT_EQ(sel.size(), 1u);
    EXPECT_TRUE(sel.front().sameAs(lid));
}

TEST(SelectionClicks, ControlClickAddsThenRemovesOnlyClickedBody)
{
    auto sel = selectionAfterPick({base}, clickTarget(face, lid, true, false), true);
    ASSERT_EQ(sel.size(), 2u);
    sel = selectionAfterPick(sel, clickTarget(face, lid, true, false), true);
    ASSERT_EQ(sel.size(), 1u);
    EXPECT_TRUE(sel.front().sameAs(base));
}

TEST(SelectionClicks, QtPressThenDoubleClickEndsOnFace)
{
    auto sel = selectionAfterPick({}, clickTarget(face, lid, true, false), false);
    sel = selectionAfterPick(sel, clickTarget(face, lid, true, true), false);
    ASSERT_EQ(sel.size(), 1u);
    EXPECT_TRUE(sel.front().sameAs(face));
}

TEST(SelectionClicks, ControlClickPromotesFaceWithoutKeepingIt)
{
    auto sel = selectionAfterPick({base, face}, clickTarget(face, lid, true, false), true);
    ASSERT_EQ(sel.size(), 2u);
    EXPECT_TRUE(sel[0].sameAs(base));
    EXPECT_TRUE(sel[1].sameAs(lid));
}

TEST(SelectionClicks, LegacySingleFaceAndDoubleBody)
{
    EXPECT_TRUE(clickTarget(face, lid, false, false).sameAs(face));
    EXPECT_TRUE(clickTarget(face, lid, false, true).sameAs(lid));
}

TEST(SelectionClicks, BlankClickClearsAndProfilesAreUnchanged)
{
    EXPECT_TRUE(selectionAfterPick({base, lid}, {}, false).empty());
    const auto profile = item(SelKind::Profile, "sketch", "region");
    EXPECT_TRUE(clickTarget(profile, {}, true, false).sameAs(profile));
    EXPECT_TRUE(clickTarget(profile, {}, true, true).sameAs(profile));
}
