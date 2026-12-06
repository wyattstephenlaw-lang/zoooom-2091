#include "ZoomView.hpp"

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PauseLayer.hpp>

#ifdef GEODE_IS_MOBILE
#include "MobileZoomLayer.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <optional>

using namespace geode::prelude;

namespace {
    struct Session {
        WeakRef<PlayLayer> layer;
        CCPoint basePos;
        float baseScale = 1.f;
        // Area (in world space) that the layer covered before zooming.
        // We never let the zoomed layer stop covering it.
        CCRect baseBox;
    };

    std::optional<Session> s_session;

    // Returns the PlayLayer we're zooming, starting a new session if needed.
    PlayLayer* sessionLayer(bool create) {
        if (s_session) {
            // The running scene keeps the layer alive, so a raw pointer is fine here
            PlayLayer* layer = s_session->layer.lock().data();
            if (layer && layer == PlayLayer::get()) return layer;
            // The level we were zooming is gone (or a different one is running)
            s_session.reset();
        }
        if (!create) return nullptr;

        auto layer = PlayLayer::get();
        if (!layer) return nullptr;

        s_session = Session{
            .layer = WeakRef<PlayLayer>(layer),
            .basePos = layer->getPosition(),
            .baseScale = layer->getScale(),
            .baseBox = layer->boundingBox(),
        };
        return layer;
    }

    float maxZoom() {
        return std::max(1.f, static_cast<float>(Mod::get()->getSettingValue<double>("max-zoom")));
    }

    // Keep the layer covering the area it originally covered
    void clampLayer(PlayLayer* layer) {
        if (!s_session) return;
        auto const& base = s_session->baseBox;
        auto box = layer->boundingBox();
        auto pos = layer->getPosition();

        if (box.getMinX() > base.getMinX()) pos.x -= box.getMinX() - base.getMinX();
        else if (box.getMaxX() < base.getMaxX()) pos.x += base.getMaxX() - box.getMaxX();

        if (box.getMinY() > base.getMinY()) pos.y -= box.getMinY() - base.getMinY();
        else if (box.getMaxY() < base.getMaxY()) pos.y += base.getMaxY() - box.getMaxY();

        layer->setPosition(pos);
    }
}

bool zoom::isActive() {
    return sessionLayer(false) != nullptr;
}

void zoom::zoomBy(float factor, CCPoint const& screenPos) {
    if (!std::isfinite(factor) || factor <= 0.f) return;
    auto layer = sessionLayer(true);
    if (!layer) return;

    float minScale = s_session->baseScale;
    float maxScale = s_session->baseScale * maxZoom();
    float oldScale = layer->getScale();
    float newScale = std::clamp(oldScale * factor, minScale, maxScale);
    if (newScale == oldScale) return;

    // Keep the point under the cursor in place while scaling.
    // Works no matter what anchor point the layer uses.
    auto parent = layer->getParent();
    auto anchorInParent = parent ? parent->convertToNodeSpace(screenPos) : screenPos;
    auto local = layer->convertToNodeSpace(screenPos);

    layer->setScale(newScale);

    auto moved = layer->convertToWorldSpace(local);
    auto movedInParent = parent ? parent->convertToNodeSpace(moved) : moved;
    layer->setPosition(layer->getPosition() + (anchorInParent - movedInParent));

    clampLayer(layer);
}

void zoom::panBy(CCPoint const& delta) {
    auto layer = sessionLayer(false);
    if (!layer) return;
    layer->setPosition(layer->getPosition() + delta);
    clampLayer(layer);
}

bool zoom::isAtBaseZoom() {
    auto layer = sessionLayer(false);
    if (!layer) return true;
    return layer->getScale() <= s_session->baseScale * 1.01f;
}

void zoom::restore() {
    if (!s_session) return;
    auto session = std::move(*s_session);
    s_session.reset();
    if (auto layer = session.layer.lock()) {
        layer->setScale(session.baseScale);
        layer->setPosition(session.basePos);
    }
}

void zoom::resetAll() {
#ifdef GEODE_IS_MOBILE
    MobileZoomLayer::closeActive();
#endif
    zoom::restore();
    if (auto pause = findPauseLayer()) {
        pause->setVisible(true);
    }
}

bool zoom::isPauseLayerOnTop(CCNode* pauseLayer) {
    if (!pauseLayer) return false;
    auto scene = pauseLayer->getParent();
    if (!scene) return false;

    scene->sortAllChildren();
    bool seenPause = false;
    for (auto child : scene->getChildrenExt()) {
        if (child == pauseLayer) {
            seenPause = true;
            continue;
        }
        // Any visible layer drawn above the pause menu (popups, settings, etc.)
        if (seenPause && child->isVisible() && typeinfo_cast<CCLayer*>(child)) {
            return false;
        }
    }
    return seenPause;
}

PauseLayer* zoom::findPauseLayer() {
    auto scene = CCScene::get();
    if (!scene) return nullptr;
    return scene->getChildByType<PauseLayer>(0);
}
