// Puts the camera back to normal whenever the pause menu is left, the level
// restarts or ends, so nothing ever stays zoomed during gameplay.
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "ZoomView.hpp"

using namespace geode::prelude;

namespace {
    // Child of the PauseLayer: when the pause menu leaves the scene for any
    // reason we didn't catch below, put the camera back.
    // Only restores the view here: adding/removing nodes while cocos is in the
    // middle of an onExit pass over the scene can crash.
    class ZoomResetGuard : public CCNode {
    public:
        static ZoomResetGuard* create() {
            auto ret = new ZoomResetGuard();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        void onExit() override {
            zoom::restore();
            CCNode::onExit();
        }
    };
}

class $modify(ZoomResetPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto guard = ZoomResetGuard::create()) {
            guard->setID("reset-guard"_spr);
            this->addChild(guard);
        }
    }

    void onResume(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onResume(sender);
    }

    void onRestart(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onRestart(sender);
    }

    void onRestartFull(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onRestartFull(sender);
    }

    void onNormalMode(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onNormalMode(sender);
    }

    void onPracticeMode(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onPracticeMode(sender);
    }

    void onQuit(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onQuit(sender);
    }

    void onEdit(CCObject* sender) {
        zoom::resetAll();
        PauseLayer::onEdit(sender);
    }

    void keyBackClicked() {
        zoom::resetAll();
        PauseLayer::keyBackClicked();
    }
};

class $modify(ZoomResetPlayLayer, PlayLayer) {
    // Start position switchers and similar mods reset the level while paused
    void resetLevel() {
        zoom::resetAll();
        PlayLayer::resetLevel();
    }

    void levelComplete() {
        zoom::resetAll();
        PlayLayer::levelComplete();
    }

    void onQuit() {
        zoom::resetAll();
        PlayLayer::onQuit();
    }

    void onExit() {
        // View only: don't touch the scene's children during onExit
        zoom::restore();
        PlayLayer::onExit();
    }
};
