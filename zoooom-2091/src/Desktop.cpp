// Desktop controls (Windows / macOS):
//  - Scroll wheel zooms toward the cursor
//  - Hold middle mouse to pan
//  - Toggle Pause Menu keybind (Home by default) hides/shows the pause menu
#include <Geode/Geode.hpp>

#ifdef GEODE_IS_DESKTOP

#include "ZoomView.hpp"

#include <Geode/modify/PauseLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/Keyboard.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    // Lives inside the PauseLayer, so it exists exactly as long as the game is
    // paused. Its event listeners are removed automatically when it's destroyed.
    class DesktopZoomController : public CCNode {
    protected:
        bool m_panning = false;
        CCPoint m_lastMouse;

        // Input events may arrive on another thread on some platforms, so work
        // is queued back to the main thread and looks the controller up again
        // there (it may have been removed in the meantime).
        static DesktopZoomController* find() {
            auto pause = zoom::findPauseLayer();
            if (!pause) return nullptr;
            return typeinfo_cast<DesktopZoomController*>(
                pause->getChildByID("zoom-controller"_spr)
            );
        }

        bool init() override {
            if (!CCNode::init()) return false;
            this->setID("zoom-controller"_spr);

            this->addEventListener(ScrollWheelEvent(), [this](double x, double y) -> bool {
                return this->onScroll(x, y);
            });

            this->addEventListener(MouseInputEvent(), [this](MouseInputData& data) -> bool {
                if (data.button == MouseInputData::Button::Middle) {
                    bool down = data.action == MouseInputData::Action::Press;
                    queueInMainThread([down] {
                        if (auto ctrl = find()) ctrl->setPanning(down);
                    });
                }
                return ListenerResult::Propagate;
            });

            this->addEventListener(
                KeybindSettingPressedEventV3(Mod::get(), "toggle-menu"),
                [this](Keybind const&, bool down, bool repeat, double) -> bool {
                    if (down && !repeat) {
                        queueInMainThread([] {
                            if (auto ctrl = find()) ctrl->toggleMenu();
                        });
                    }
                    return ListenerResult::Propagate;
                }
            );

            this->scheduleUpdate();
            return true;
        }

        void setPanning(bool panning) {
            m_panning = panning;
            m_lastMouse = getMousePos();
        }

        bool onScroll(double x, double y) {
            if (!this->isRunning()) return ListenerResult::Propagate;
            // A popup is open on top of the pause menu: let it scroll normally
            if (!zoom::isPauseLayerOnTop(this->getParent())) return ListenerResult::Propagate;

            // Mice with a tilt wheel / trackpads send sideways scrolls. Don't
            // treat those as zooming (fixes accidental zoom-ins while panning).
            if (y == 0.0) {
                return x != 0.0 && zoom::isActive() ? ListenerResult::Stop : ListenerResult::Propagate;
            }

            if (Mod::get()->getSettingValue<bool>("alt-disables-zoom")) {
                if (CCKeyboardDispatcher::get()->getAltKeyPressed()) {
                    return ListenerResult::Propagate;
                }
            }

            // Positive y = scroll up = zoom in. One wheel notch is about 1.0;
            // clamp so trackpads and fast flicks don't teleport the camera.
            float steps = std::clamp(static_cast<float>(y), -2.f, 2.f);

            queueInMainThread([steps] {
                if (auto ctrl = find()) ctrl->applyZoom(steps);
            });
            return ListenerResult::Stop;
        }

        void applyZoom(float steps) {
            float speed = static_cast<float>(Mod::get()->getSettingValue<double>("zoom-speed"));
            float factor = std::pow(1.f + 0.1f * speed, steps);
            zoom::zoomBy(factor, getMousePos());

            auto pause = typeinfo_cast<PauseLayer*>(this->getParent());
            if (!pause) return;

            if (steps > 0.f) {
                if (Mod::get()->getSettingValue<bool>("auto-hide-menu") && zoom::isActive()) {
                    pause->setVisible(false);
                }
            }
            else if (zoom::isAtBaseZoom()) {
                // Fully zoomed out: snap back to the exact original view
                zoom::restore();
                if (Mod::get()->getSettingValue<bool>("auto-show-menu")) {
                    pause->setVisible(true);
                }
            }
        }

        void toggleMenu() {
            if (!zoom::isPauseLayerOnTop(this->getParent())) return;
            if (auto pause = this->getParent()) {
                pause->setVisible(!pause->isVisible());
            }
        }

        void update(float) override {
            if (!m_panning) return;
            auto mouse = getMousePos();
            auto delta = mouse - m_lastMouse;
            m_lastMouse = mouse;
            if (delta.x != 0.f || delta.y != 0.f) {
                zoom::panBy(delta);
            }
        }

    public:
        static DesktopZoomController* create() {
            auto ret = new DesktopZoomController();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };
}

class $modify(DesktopZoomPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (auto ctrl = DesktopZoomController::create()) {
            this->addChild(ctrl);
        }
    }
};

#endif // GEODE_IS_DESKTOP
