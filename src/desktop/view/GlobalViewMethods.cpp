#include "GlobalViewMethods.hpp"
#include "../../Compositor.hpp"

#include "LayerSurface.hpp"
#include "window/Window.hpp"
#include "Popup.hpp"
#include "Subsurface.hpp"
#include "SessionLock.hpp"

#include "../../protocols/core/Compositor.hpp"
#include "../../protocols/core/Subcompositor.hpp"
#include "../../protocols/SessionLock.hpp"

using namespace Desktop;
using namespace Desktop::View;

static std::vector<SP<IView>> collectWorkspaceViews(PHLWORKSPACE ws, bool callbacksOnly) {
    std::vector<SP<IView>> views;

    if (!ws)
        return views;

    const auto include = [callbacksOnly](const SP<CWLSurfaceResource>& surface) { return !callbacksOnly || (surface && !surface->m_current.callbacks.empty()); };

    const auto addPopup = [&](SP<CPopup> popup, void*) {
        const auto surface  = popup->wlSurface();
        const auto resource = surface ? surface->resource() : nullptr;
        if (resource && include(resource) && popup->mapped() && popup->acceptsInput() && popup->alphaNonZero())
            views.emplace_back(surface->view());
    };

    for (const auto& w : Desktop::windowState()->windows()) {
        if (w->m_workspace != ws || !w->mapped() || !w->acceptsInput() || !w->alphaNonZero())
            continue;

        const auto root = w->resource();
        if (!root)
            continue;

        if (include(root))
            views.emplace_back(w);

        // The root was handled above. Children can need progress even when their parent has no callbacks.
        if (!root->m_subsurfaces.empty())
            root->breadthfirst(
                [&](SP<CWLSurfaceResource> s, const Vector2D& pos, void* data) {
                    if (s == root || !include(s))
                        return;

                    auto surf = CWLSurface::fromResource(s);
                    if (!surf || !s->m_mapped)
                        return;

                    const auto view = surf->view();
                    if (!view || !view->mapped() || !view->acceptsInput())
                        return;

                    const auto alphaModifier = dynamicPointerCast<IAlphaModifiable>(view);
                    if (alphaModifier && !alphaModifier->alphaNonZero())
                        return;

                    views.emplace_back(view);
                },
                nullptr);

        // xwl windows dont have this
        if (w->popupHead())
            w->popupHead()->breadthfirst(addPopup, nullptr);
    }

    for (const auto& l : Desktop::layerState()->layers()) {
        if (l->m_monitor != ws->m_monitor || !l->mapped() || !l->acceptsInput() || !l->alphaNonZero())
            continue;

        if (include(l->resource()))
            views.emplace_back(l);

        l->popupHead()->breadthfirst(addPopup, nullptr);
    }

    for (const auto& vr : Desktop::otherViewState()->views()) {
        const auto v = vr.lock();

        if (!v || v->type() != VIEW_TYPE_LOCK_SCREEN)
            continue;

        const auto surface = v->resource();
        if (!surface || !include(surface) || !v->mapped() || !v->acceptsInput() || !v->desktopComponent())
            continue;

        const auto alphaModifier = dynamicPointerCast<IAlphaModifiable>(v);
        if (alphaModifier && !alphaModifier->alphaNonZero())
            continue;

        const auto LOCK = Desktop::View::CSessionLock::fromView(v);
        if (LOCK->monitor() == ws->m_monitor)
            views.emplace_back(LOCK);
    }

    return views;
}

std::vector<SP<IView>> View::getViewsForWorkspace(PHLWORKSPACE ws) {
    return collectWorkspaceViews(ws, false);
}

std::vector<SP<IView>> View::getViewsWithFrameCallbacks(PHLWORKSPACE ws) {
    return collectWorkspaceViews(ws, true);
}
