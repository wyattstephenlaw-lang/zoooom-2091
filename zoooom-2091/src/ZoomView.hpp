#pragma once

#include <Geode/Geode.hpp>

// Shared zoom/pan state for the paused PlayLayer.
//
// The first time the player zooms during a pause we remember where the
// PlayLayer was (position, scale and on-screen bounds). Every zoom or pan after
// that is clamped so the level always covers at least that original area, and
// `restore()` puts everything back exactly as it was.
namespace zoom {
    // True while the PlayLayer is moved or scaled away from its normal view.
    bool isActive();

    // Multiplies the current zoom by `factor`, keeping the point `screenPos`
    // (cocos world coordinates) fixed under the cursor or fingers.
    void zoomBy(float factor, cocos2d::CCPoint const& screenPos);

    // Moves the view by `delta` (world coordinates).
    void panBy(cocos2d::CCPoint const& delta);

    // True if the view is at (or extremely close to) its normal zoom level.
    bool isAtBaseZoom();

    // Puts the PlayLayer back to its original position and scale.
    void restore();

    // Restores the view, shows the pause menu again and closes the
    // mobile zoom overlay if it is open. Safe to call at any time.
    void resetAll();

    // Finds the PauseLayer in the running scene, if there is one.
    PauseLayer* findPauseLayer();

    // False if a popup or other layer has been opened on top of the pause
    // menu (settings, mod menus, ...). We leave input alone in that case.
    bool isPauseLayerOnTop(cocos2d::CCNode* pauseLayer);
}
