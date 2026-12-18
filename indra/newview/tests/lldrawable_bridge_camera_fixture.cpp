/** SPDX-License-Identifier: LGPL-2.1-or-later
 * Real production visitor, bridge visibility and consumer bodies are inserted
 * below. Stubs expose camera transforms, traversal order and visibility effects;
 * they do not supply a replacement visibility or camera-admission algorithm.
 */
#include <array>
#include <cstdlib>
#include <iostream>
#include <vector>

#define LL_PROFILE_ZONE_SCOPED_CATEGORY_DRAWABLE

unsigned checks = 0;
#define CHECK(...) do { ++checks; if (!(__VA_ARGS__)) { \
    std::cerr << "check failed at line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    std::exit(1); } } while (false)

using U32 = unsigned;
struct LLVector4a
{
    float x = 0.f;
    void setAdd(const LLVector4a& a, const LLVector4a& b) { x = a.x + b.x; }
    void setSub(const LLVector4a& a, const LLVector4a& b) { x = a.x - b.x; }
    void mul(float value) { x *= value; }
};
struct LLCamera
{
    int identity = 17;
    bool frustum = true, no_far = true;
    float mFrustumCornerDist = 100.f;
    int frustum_calls = 0, no_far_calls = 0;
    bool AABBInFrustum(const LLVector4a&, const LLVector4a&) { ++frustum_calls; return frustum; }
    bool AABBInFrustumNoFarClip(const LLVector4a&, const LLVector4a&) { ++no_far_calls; return no_far; }
    int getOrigin() const { return identity; }
};
struct LLViewerCamera
{
    enum { CAMERA_WORLD = 0 };
    inline static int sCurCameraID = CAMERA_WORLD;
};
bool gCubeSnapshot = false;
bool sphere_intersection = true;
bool AABBSphereIntersect(const LLVector4a&, const LLVector4a&, int, float) { return sphere_intersection; }
constexpr float FORCE_INVISIBLE_AREA = .25f;

struct LLSpatialPartition { bool mRenderByGroup = true; };
std::vector<int> visible_trace;
struct LLSpatialGroup
{
    int id;
    explicit LLSpatialGroup(int identity) : id(identity) {}
    LLSpatialPartition partition;
    bool empty = false, update = false, included = true;
    unsigned visible = 99, rebound_calls = 0;
    std::vector<int> distance_cameras;
    bool isEmpty() const { return empty; }
    void setVisible() { visible_trace.push_back(id); }
    void rebound() { ++rebound_calls; }
    void updateDistance(LLCamera& camera) { distance_cameras.push_back(camera.identity); }
    LLSpatialPartition* getSpatialPartition() { return &partition; }
    bool needsUpdate() const { return update; }
    unsigned getVisible(int) const { return visible; }
};
struct LLDrawable;
struct LLViewerObject
{
    using child_list_t = std::vector<LLViewerObject*>;
    using const_child_list_t = const child_list_t;
    LLDrawable* mDrawable = nullptr;
    bool attachment = false, hud = false, avatar = false;
    child_list_t children;
    bool isAttachment() const { return attachment; }
    bool isHUDAttachment() const { return hud; }
    bool isAvatar() const { return avatar; }
    const child_list_t& getChildren() const { return children; }
};
struct LLVOAvatar : LLViewerObject
{
    bool visible = true, impostor = false, loaded = true;
    LLVOAvatar() { avatar = true; }
    bool isVisible() const { return visible; }
    bool isImpostor() const { return impostor; }
    bool isFullyLoaded() const { return loaded; }
};
struct LLDrawable
{
    LLViewerObject* object = nullptr;
    LLDrawable* parent = nullptr;
    LLSpatialGroup* group = nullptr;
    unsigned visible = 100, set_visible_calls = 0;
    LLViewerObject* getVObj() const { return object; }
    LLDrawable* getParent() const { return parent; }
    LLSpatialGroup* getSpatialGroup() const { return group; }
    unsigned getVisible() const { return visible; }
    static unsigned getCurrentFrame() { return 100; }
    void setVisible(LLCamera&) { ++set_visible_calls; }
};
struct OctreeNode
{
    LLSpatialGroup* group;
    std::vector<OctreeNode*> children;
    void* getListener(int) const { return group; }
};
class OctreeTraveler
{
public:
    virtual ~OctreeTraveler() = default;
    virtual void traverse(const OctreeNode* node)
    {
        visit(node);
        for (auto* child : node->children) traverse(child);
    }
    virtual void visit(const OctreeNode*) = 0;
};
struct CullResult
{
    std::vector<int> drawable_groups, visible_groups;
    void pushDrawableGroup(LLSpatialGroup* group) { drawable_groups.push_back(group->id); }
    void pushVisibleGroup(LLSpatialGroup* group) { visible_groups.push_back(group->id); }
};
struct LLPipeline
{
    inline static bool sShadowRender = false, sImpostorRender = false;
    bool render_type = true, cutout = false;
    float pixel_area = 10.f;
    CullResult* sCull = nullptr;
    unsigned mNumVisibleNodes = 0, initialized_checks = 0;
    std::vector<int> occluders;
    bool hasRenderType(int) const { return render_type; }
    static float calcPixelArea(const LLVector4a&, const LLVector4a&, LLCamera&);
    bool cullingToCutoutSubject() const { return cutout; }
    void assertInitialized() { ++initialized_checks; }
    void markOccluder(LLSpatialGroup* group) { occluders.push_back(group->id); }
    void markNotCulled(LLSpatialGroup*, LLCamera&);
} gPipeline;
float LLPipeline::calcPixelArea(const LLVector4a&, const LLVector4a&, LLCamera&) { return gPipeline.pixel_area; }
namespace ALRenderIsolation { bool includes(const LLSpatialGroup* group) { return group->included; } }
struct LLSpatialBridge : LLDrawable
{
    int mDrawableType = 1;
    LLDrawable* mDrawable = nullptr;
    OctreeNode* mOctree = nullptr;
    std::array<LLVector4a, 2> extents{{{-1.f}, {1.f}}};
    unsigned transforms = 0;
    const LLVector4a* getSpatialExtents() const { return extents.data(); }
    LLCamera transformCamera(LLCamera& input)
    { ++transforms; auto local = input; local.identity += 1000; return local; }
    void setVisible(LLCamera&, std::vector<LLDrawable*>*, bool);
};

@mark_not_culled@
@bridge_visitor@
@bridge_visibility@

struct Fixture
{
    CullResult cull;
    LLSpatialGroup root{1}, drawable_group{2}, empty{3};
    OctreeNode child_node{&drawable_group, {}}, empty_node{&empty, {}};
    OctreeNode root_node{&root, {&child_node, &empty_node}};
    LLViewerObject object, child_object;
    LLDrawable drawable, child;
    LLSpatialBridge bridge;
    LLCamera camera;
    Fixture()
    {
        gPipeline = {}; gPipeline.sCull = &cull;
        LLPipeline::sShadowRender = LLPipeline::sImpostorRender = false;
        LLViewerCamera::sCurCameraID = LLViewerCamera::CAMERA_WORLD;
        gCubeSnapshot = false; sphere_intersection = true; visible_trace.clear();
        drawable_group.partition.mRenderByGroup = false;
        drawable_group.update = true; empty.empty = true;
        drawable.object = &object; object.mDrawable = &drawable;
        child.object = &child_object; child_object.mDrawable = &child;
        object.children.push_back(&child_object);
        bridge.mDrawable = &drawable; bridge.mOctree = &root_node;
    }
    void checkTraversal(bool local_camera)
    {
        CHECK(visible_trace == std::vector<int>({1, 1, 2, 2, 3}));
        CHECK(cull.visible_groups == std::vector<int>({1}));
        CHECK(cull.drawable_groups == std::vector<int>({2}));
        CHECK(gPipeline.occluders == std::vector<int>({2}));
        CHECK(gPipeline.mNumVisibleNodes == 2);
        CHECK(gPipeline.initialized_checks == 2);
        CHECK(bridge.set_visible_calls == 1);
        CHECK(root.rebound_calls == 1);
        const auto expected = local_camera ? std::vector<int>{1017} : std::vector<int>{};
        CHECK(root.distance_cameras == expected);
        CHECK(drawable_group.distance_cameras == expected);
        CHECK(empty.distance_cameras.empty());
    }
};

int main()
{
    // The production consumer, not a copied predicate, establishes whether a
    // transformed camera can affect any distance or visibility side effect.
    for (int camera_id : {0, 1, 2, 3, 4, 5, 6})
        for (bool cube : {false, true}) for (bool shadow : {false, true})
            for (bool impostor : {false, true})
            {
                Fixture f;
                LLViewerCamera::sCurCameraID = camera_id;
                gCubeSnapshot = cube;
                LLPipeline::sShadowRender = shadow;
                LLPipeline::sImpostorRender = impostor;
                f.bridge.setVisible(f.camera, nullptr, false);
                const bool local = camera_id == LLViewerCamera::CAMERA_WORLD && !cube;
                CHECK(f.bridge.transforms == unsigned(local));
                f.checkTraversal(local);
                CHECK(f.camera.identity == 17);
            }
    {
        Fixture f;
        std::vector<LLDrawable*> selected;
        f.bridge.setVisible(f.camera, &selected, true);
        CHECK(selected == std::vector<LLDrawable*>({&f.drawable, &f.child}));
        CHECK(f.bridge.transforms == 0);
        CHECK(f.bridge.set_visible_calls == 1);
        CHECK(visible_trace.empty());
        CHECK(f.root.rebound_calls == 1);
    }
    {
        Fixture f;
        LLViewerCamera::sCurCameraID = 1;
        LLPipeline::sShadowRender = true;
        f.camera.no_far = false;
        f.bridge.setVisible(f.camera, nullptr, false);
        f.checkTraversal(false);
        CHECK(f.camera.frustum_calls == 1);
        CHECK(f.camera.no_far_calls == 0); // Full shadow-frustum acceptance wins.
    }
    {
        Fixture f;
        LLPipeline::sImpostorRender = true;
        f.camera.frustum = f.camera.no_far = false;
        sphere_intersection = false;
        f.bridge.setVisible(f.camera, nullptr, false);
        f.checkTraversal(true); // World-camera impostors still update local distances.
        CHECK(f.bridge.transforms == 1);
        CHECK(f.camera.frustum_calls == 0);
        CHECK(f.camera.no_far_calls == 0);
    }
    // Preserve rejection before traversal, including both outer-frustum routes,
    // tiny ordinary geometry, disabled types and incomplete attachment owners.
    for (unsigned rejection = 0; rejection < 7; ++rejection)
    {
        Fixture f;
        LLVOAvatar avatar;
        LLDrawable avatar_drawable;
        avatar.mDrawable = &avatar_drawable; avatar_drawable.object = &avatar;
        avatar_drawable.group = &f.root;
        if (rejection == 0) gPipeline.render_type = false;
        if (rejection == 1) f.camera.frustum = f.camera.no_far = false;
        if (rejection == 2) sphere_intersection = false;
        if (rejection == 3) gPipeline.pixel_area = 0.f;
        if (rejection >= 4)
        {
            f.object.attachment = true; f.drawable.parent = &avatar_drawable;
            if (rejection == 4) avatar.visible = false;
            if (rejection == 5) avatar.loaded = false;
            if (rejection == 6) avatar.impostor = true;
        }
        f.bridge.setVisible(f.camera, nullptr, false);
        CHECK(f.bridge.transforms == 0);
        CHECK(f.bridge.set_visible_calls == 0);
        CHECK(visible_trace.empty());
        CHECK(gPipeline.mNumVisibleNodes == 0);
    }
    // A cutout still marks excluded groups visible, but never inserts them.
    {
        Fixture f;
        gPipeline.cutout = true; f.root.included = false;
        f.bridge.setVisible(f.camera, nullptr, false);
        CHECK(visible_trace == std::vector<int>({1, 1, 2, 2, 3}));
        CHECK(f.cull.visible_groups.empty());
        CHECK(f.cull.drawable_groups == std::vector<int>({2}));
        CHECK(f.root.distance_cameras == std::vector<int>({1017}));
        CHECK(f.bridge.transforms == 1);
    }
    std::cout << "bridge camera production contract: " << checks << " checks passed\n";
}
