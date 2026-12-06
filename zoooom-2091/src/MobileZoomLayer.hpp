#pragma once

#include <Geode/Geode.hpp>

#ifdef GEODE_IS_MOBILE

#include <array>

// Full-screen overlay used on Android / iOS ("Zoooom Mode").
// Hides the pause menu, then:
//  - drag with one finger to pan
//  - pinch with two fingers to zoom
//  - tap the arrow in the top-left (or press Back) to leave
class MobileZoomLayer : public cocos2d::CCLayer {
public:
    static MobileZoomLayer* create();
    // Opens the overlay over the current pause menu
    static void open();
    // Closes the overlay if it's open (restores the view and pause menu)
    static void closeActive();

    void close();

protected:
    struct TrackedTouch {
        cocos2d::CCTouch* touch = nullptr;
        cocos2d::CCPoint lastPos;
    };

    static MobileZoomLayer* s_active;

    std::array<TrackedTouch, 2> m_touches {};
    cocos2d::CCNode* m_backButton = nullptr;
    cocos2d::CCTouch* m_backTouch = nullptr;
    bool m_closing = false;

    bool init() override;
    void onExit() override;
    void registerWithTouchDispatcher() override;
    void keyBackClicked() override;

    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

    TrackedTouch* findTouch(cocos2d::CCTouch* touch);
    void releaseTouch(cocos2d::CCTouch* touch);
    bool hitsBackButton(cocos2d::CCPoint const& pos) const;
};

#endif // GEODE_IS_MOBILE
