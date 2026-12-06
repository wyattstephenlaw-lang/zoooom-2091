#include "MobileZoomLayer.hpp"

#ifdef GEODE_IS_MOBILE

#include "ZoomView.hpp"

#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

MobileZoomLayer* MobileZoomLayer::s_active = nullptr;

MobileZoomLayer* MobileZoomLayer::create() {
    auto ret = new MobileZoomLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

void MobileZoomLayer::open() {
    if (s_active) return;
    auto pause = zoom::findPauseLayer();
    if (!pause || !pause->getParent()) return;

    auto layer = MobileZoomLayer::create();
    if (!layer) return;

    pause->getParent()->addChild(layer, pause->getZOrder() + 1);
    pause->setVisible(false);
}

void MobileZoomLayer::closeActive() {
    if (s_active) s_active->close();
}

bool MobileZoomLayer::init() {
    if (!CCLayer::init()) return false;
    this->setID("zoom-layer"_spr);

    auto winSize = CCDirector::get()->getWinSize();

    // Back arrow, top-left (same spot as GD's own back buttons)
    auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
    arrow->setOpacity(150);
    arrow->setPosition({ 24.f, winSize.height - 23.f });
    arrow->setID("back-button");
    this->addChild(arrow);
    m_backButton = arrow;

    this->setTouchEnabled(true);
    this->setKeypadEnabled(true);

    s_active = this;
    return true;
}

void MobileZoomLayer::registerWithTouchDispatcher() {
    // Swallow everything so the (hidden) pause menu and level can't be touched
    CCTouchDispatcher::get()->addTargetedDelegate(this, -600, true);
}

void MobileZoomLayer::onExit() {
    if (s_active == this) s_active = nullptr;
    m_touches = {};
    m_backTouch = nullptr;
    CCLayer::onExit();
}

void MobileZoomLayer::close() {
    if (m_closing) return;
    m_closing = true;
    if (s_active == this) s_active = nullptr;

    zoom::restore();
    if (auto pause = zoom::findPauseLayer()) {
        pause->setVisible(true);
    }

    // Keep ourselves alive until the end of the frame, since we're usually
    // called from inside one of our own touch/key callbacks
    this->retain();
    this->removeFromParentAndCleanup(true);
    this->autorelease();
}

void MobileZoomLayer::keyBackClicked() {
    this->close();
}

bool MobileZoomLayer::hitsBackButton(CCPoint const& pos) const {
    if (!m_backButton) return false;
    auto box = m_backButton->boundingBox();
    // A little extra room so it's easy to hit with a thumb
    float pad = 10.f;
    box.origin = box.origin - CCPoint{ pad, pad };
    box.size = box.size + CCSize{ pad * 2, pad * 2 };
    return box.containsPoint(pos);
}

MobileZoomLayer::TrackedTouch* MobileZoomLayer::findTouch(CCTouch* touch) {
    for (auto& t : m_touches) {
        if (t.touch == touch) return &t;
    }
    return nullptr;
}

void MobileZoomLayer::releaseTouch(CCTouch* touch) {
    if (m_touches[0].touch == touch) {
        // Promote the second finger so one-finger panning keeps working
        m_touches[0] = m_touches[1];
        m_touches[1] = {};
    }
    else if (m_touches[1].touch == touch) {
        m_touches[1] = {};
    }
}

bool MobileZoomLayer::ccTouchBegan(CCTouch* touch, CCEvent*) {
    auto pos = touch->getLocation();

    if (!m_touches[0].touch && !m_backTouch && this->hitsBackButton(pos)) {
        m_backTouch = touch;
        return true;
    }

    for (auto& t : m_touches) {
        if (!t.touch) {
            t.touch = touch;
            t.lastPos = pos;
            break;
        }
    }
    // Extra fingers are ignored but still swallowed
    return true;
}

void MobileZoomLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (touch == m_backTouch) return;

    auto tracked = this->findTouch(touch);
    if (!tracked) return;

    auto newPos = touch->getLocation();
    auto& a = m_touches[0];
    auto& b = m_touches[1];

    if (a.touch && b.touch) {
        // Pinch: compare the two fingers before and after this finger moved
        auto oldMid = (a.lastPos + b.lastPos) / 2.f;
        float oldDist = a.lastPos.getDistance(b.lastPos);

        tracked->lastPos = newPos;

        auto newMid = (a.lastPos + b.lastPos) / 2.f;
        float newDist = a.lastPos.getDistance(b.lastPos);

        // Move with the fingers, then zoom around the point between them
        zoom::panBy(newMid - oldMid);
        if (oldDist > 1.f && newDist > 1.f) {
            zoom::zoomBy(newDist / oldDist, newMid);
        }
    }
    else {
        // One finger: drag to pan
        auto delta = newPos - tracked->lastPos;
        tracked->lastPos = newPos;
        zoom::panBy(delta);
    }
}

void MobileZoomLayer::ccTouchEnded(CCTouch* touch, CCEvent*) {
    if (touch == m_backTouch) {
        m_backTouch = nullptr;
        if (this->hitsBackButton(touch->getLocation())) {
            this->close();
        }
        return;
    }
    this->releaseTouch(touch);
}

void MobileZoomLayer::ccTouchCancelled(CCTouch* touch, CCEvent*) {
    if (touch == m_backTouch) {
        m_backTouch = nullptr;
        return;
    }
    this->releaseTouch(touch);
}

// Magnifying glass button in the pause menu's right-side column
class $modify(MobileZoomPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByIDRecursive("right-button-menu");
        if (!menu) return;

        auto sprite = CircleButtonSprite::createWithSprite(
            "zoom_button.png"_spr, 1.f, CircleBaseColor::Green, CircleBaseSize::MediumAlt
        );
        if (!sprite) return;
        sprite->setScale(0.6f);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(MobileZoomPauseLayer::onZoomButton)
        );
        button->setID("zoom-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
    }

    void onZoomButton(CCObject*) {
        MobileZoomLayer::open();
    }
};

#endif // GEODE_IS_MOBILE
