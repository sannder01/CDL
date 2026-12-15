// CDL — Hyprland plugin (Hyprland 0.57.x).
// Windows with the `no_screen_share` rule become fully transparent in
// whole-monitor screen capture/recording/streaming, instead of being painted
// as black rectangles. Partial-region captures keep the black rectangle.
//
// How it works: Hyprland normally copies the finished screen image and paints
// hidden windows black. While such a window is on screen, CDL re-renders the
// capture frame from scratch and skips it (the same way Hyprland already
// does for workspace capture).

#include <hyprland/src/managers/screenshare/ScreenshareManager.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/SceneResources.hpp>
#include <hyprland/src/render/scene/SceneSelection.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/state/WindowState.hpp>
#include <hyprland/src/pointer/PointerManager.hpp>
#include <hyprland/src/output/Monitor.hpp>
#include <hyprland/src/plugins/PluginAPI.hpp>

// Access to private/protected Hyprland members without `#define private public`
// (that hack can change class layout and crash Hyprland). Explicit template
// instantiation is allowed to take the address of a private member.
template <typename Tag, typename Tag::type M>
struct Rob {
    friend typename Tag::type get(Tag) {
        return M;
    }
};
#define ROB(NAME, TYPE, PTR)                                                                                                                                                  \
    struct NAME {                                                                                                                                                              \
        using type = TYPE;                                                                                                                                                     \
        friend type get(NAME);                                                                                                                                                 \
    };                                                                                                                                                                         \
    template struct Rob<NAME, PTR>;

using Screenshare::CScreenshareFrame;
using Screenshare::CScreenshareSession;
using Render::IHyprRenderer;

ROB(FrSession, WP<CScreenshareSession> CScreenshareFrame::*, &CScreenshareFrame::m_session)
ROB(FrBuffer, SP<IHLBuffer> CScreenshareFrame::*, &CScreenshareFrame::m_buffer)
ROB(FrCursor, bool CScreenshareFrame::*, &CScreenshareFrame::m_overlayCursor)
ROB(SeType, Screenshare::eScreenshareType CScreenshareSession::*, &CScreenshareSession::m_type)
ROB(SeScene, SP<Render::CSceneResources> CScreenshareSession::*, &CScreenshareSession::m_sceneResources)
ROB(RBeginRender,
    bool (IHyprRenderer::*)(PHLMONITOR, CRegion&, Render::eRenderMode, SP<IHLBuffer>, SP<Render::IFramebuffer>, bool, const Render::SRenderOptions&,
                            std::optional<Monitor::CDamageRing::CTransaction>*),
    &IHyprRenderer::beginRender)
ROB(RRenderAll,
    void (IHyprRenderer::*)(Render::CRenderContext&, PHLMONITOR, PHLWORKSPACE, const Time::steady_tp&, Render::eSceneMode, const Vector2D&, const float&),
    &IHyprRenderer::renderAllClientsForWorkspace)
ROB(RRenderWsWin, void (IHyprRenderer::*)(Render::CRenderContext&, PHLMONITOR, PHLWORKSPACE, const Time::steady_tp&, Render::eSceneMode),
    &IHyprRenderer::renderWorkspaceWindows)

using namespace Screenshare;

inline HANDLE         PHANDLE     = nullptr;
inline CFunctionHook* g_beginCopy = nullptr;
inline CFunctionHook* g_renderMon = nullptr;

typedef bool (*origBeginCopy)(CScreenshareFrame*, SP<Render::IFramebuffer>);
typedef void (*origRenderMon)(CScreenshareFrame*, Render::CRenderContext&);

// Is there a visible no_screen_share window on this monitor?
static bool hasHiddenWindow(PHLMONITOR mon) {
    if (!mon)
        return false;
    for (auto const& w : Desktop::windowState()->windows()) {
        if (!w->m_ruleApplicator || !w->m_ruleApplicator->noScreenShare().valueOrDefault())
            continue;
        if (!w->mapped() || w->isHidden())
            continue;
        if (!g_pHyprRenderer->shouldRenderWindow(w, mon))
            continue;
        return true;
    }
    return false;
}

// Whole-monitor capture: MONITOR, or a REGION covering the full monitor
// (wf-recorder and some other tools request it that way)
static bool isWholeMonitor(CScreenshareFrame* self, CScreenshareSession* session) {
    if (!session)
        return false;
    const auto TYPE = session->*get(SeType{});
    if (TYPE == SHARE_MONITOR)
        return true;
    const auto MON = session->monitor();
    return TYPE == SHARE_REGION && MON && self->bufferSize() == MON->m_transformedSize;
}

static bool hkBeginCopy(CScreenshareFrame* self, SP<Render::IFramebuffer> framebuffer) {
    auto session = (self->*get(FrSession{})).get();
    // only whole-monitor captures; partial regions/windows/workspaces use the original path
    if (!isWholeMonitor(self, session) || !hasHiddenWindow(session->monitor()))
        return ((origBeginCopy)g_beginCopy->m_original)(self, framebuffer);

    // Same as the WORKSPACE branch of the original beginCopy: a full (non-simple)
    // render with its own scene buffers and m_renderingCapture set.
    if (!(session->*get(SeScene{})))
        (session->*get(SeScene{})) = makeShared<Render::CSceneResources>(g_pHyprRenderer->createFB("cdl capture blur"),
                                                                        Render::SSceneBufferDescription{
                                                                            .format           = DRM_FORMAT_ARGB8888,
                                                                            .imageDescription = NColorManagement::DEFAULT_SRGB_IMAGE_DESCRIPTION,
                                                                        });
    Render::SRenderOptions options;
    options.sceneResources = (session->*get(SeScene{}));

    CRegion damage = self->damage();
    if (!(g_pHyprRenderer.get()->*get(RBeginRender{}))(session->monitor(), damage, framebuffer ? Render::RENDER_MODE_FULL_FAKE : Render::RENDER_MODE_TO_BUFFER,
                                      framebuffer ? nullptr : (self->*get(FrBuffer{})), framebuffer, false, options, nullptr))
        return false;

    auto& ctx = g_pHyprRenderer->context();
    ctx.m_data.outFB->setImageDescription(NColorManagement::DEFAULT_SRGB_IMAGE_DESCRIPTION);
    ctx.m_data.blockScreenShader = true;
    ctx.m_renderingCapture       = true; // skip no_screen_share windows
    ctx.m_blockSurfaceFeedback   = true;
    return true;
}

static void hkRenderMonitor(CScreenshareFrame* self, Render::CRenderContext& ctx) {
    auto session = (self->*get(FrSession{})).get();
    // for monitor captures, m_renderingCapture is only set by our beginCopy
    if (!isWholeMonitor(self, session) || !ctx.m_renderingCapture || self->done())
        return ((origRenderMon)g_renderMon->m_original)(self, ctx);

    const auto MON = session->monitor();
    const auto WS  = MON ? MON->m_activeWorkspace : nullptr;
    if (!MON || !WS)
        return;

    const auto NOW = Time::steadyNow();
    g_pHyprRenderer->startRenderPass(ctx);
    // wallpaper + bars + workspace windows (hidden windows are skipped)
    (g_pHyprRenderer.get()->*get(RRenderAll{}))(ctx, MON, WS, NOW, Render::eSceneMode::WORKSPACE_WITH_SHELL, Vector2D{0, 0}, 1.F);

    // the open special workspace on top (hidden windows skipped here too)
    const auto SPECIAL = MON->m_activeSpecialWorkspace;
    if (SPECIAL)
        (g_pHyprRenderer.get()->*get(RRenderWsWin{}))(ctx, MON, SPECIAL, NOW, Render::eSceneMode::WORKSPACE_WITH_SHELL);

    if ((self->*get(FrCursor{}))) {
        CRegion damage{0, 0, self->bufferSize().x, self->bufferSize().y};
        Pointer::mgr()->renderSoftwareCursorsFor(ctx, MON, NOW, damage, Pointer::mgr()->untransformedPosition() - MON->m_position, true, true);
    }
}

static CFunctionHook* hookByName(const std::string& name, void* dst) {
    for (auto const& f : HyprlandAPI::findFunctionsByName(PHANDLE, name)) {
        if (f.demangled.find("Screenshare::CScreenshareFrame::" + name + "(") == std::string::npos)
            continue;
        auto h = HyprlandAPI::createFunctionHook(PHANDLE, f.address, dst);
        if (h && h->hook())
            return h;
    }
    return nullptr;
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    if (HyprlandAPI::getHyprlandVersion(PHANDLE).hash != GIT_COMMIT_HASH)
        throw std::runtime_error("[CDL] built for a different Hyprland version, rebuild it");

    g_renderMon = hookByName("renderMonitor", (void*)&hkRenderMonitor);
    g_beginCopy = g_renderMon ? hookByName("beginCopy", (void*)&hkBeginCopy) : nullptr;
    if (!g_renderMon || !g_beginCopy)
        throw std::runtime_error("[CDL] could not find functions to hook");

    return {"CDL", "no_screen_share windows are transparent in monitor capture", "sannder01", "0.1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {}
