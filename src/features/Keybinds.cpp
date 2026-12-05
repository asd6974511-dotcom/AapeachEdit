// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#include <Geode/DefaultInclude.hpp>

#ifdef GEODE_IS_DESKTOP

#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/ui/Notification.hpp>
#include <utils/Editor.hpp>
#include <utils/HolyUB.hpp>
#include "GridScaling.hpp"
#include <features/GroupSummaryPopup.hpp>

using namespace geode::prelude;

struct $modify(EditorUI) {
    $override
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;

        this->defineKeybind("keybind-rotate-45-ccw", [this]() {
            this->transformObjectCall(EditCommand::RotateCCW45);
        });
        this->defineKeybind("keybind-rotate-45-cw", [this]() {
            this->transformObjectCall(EditCommand::RotateCW45);
        });
        this->defineKeybind("keybind-rotate-snap", [this]() {
            this->transformObjectCall(EditCommand::RotateSnap);
        });
        this->defineKeybind("keybind-show-scale", [this]() {
            if (auto scaleBtn = this->querySelector("scale-button")) {
                this->activateScaleControl(scaleBtn);
            }
        });
        this->defineKeybind("keybind-show-scale-xy", [this]() {
            if (auto scaleBtn = this->querySelector("scale-xy-button")) {
                this->activateScaleControl(scaleBtn);
            }
        });
        this->defineKeybind("keybind-show-warp", [this]() {
            if (auto btn = this->querySelector("warp-button")) {
                this->activateTransformControl(btn);
            }
        });
        this->defineKeybind("keybind-toggle-link-controls", [this]() {
            GameManager::get()->toggleGameVariable("0097");
            m_editorLayer->updateOptions();
        });
        this->defineKeybind("keybind-show-ui", [this]() {
            this->showUI(true);
        });
        this->defineKeybind("keybind-hide-ui", [this]() {
            this->showUI(false);
        });

        this->defineKeybind("keybind-open-edit-object", [this]() {
            this->editObject(nullptr);
        });
        this->defineKeybind("keybind-open-edit-group", [this]() {
            this->editGroup(nullptr);
        });
        this->defineKeybind("keybind-open-edit-special", [this]() {
            this->editObjectSpecial(0);
        });
        this->defineKeybind("keybind-copy-values", [this]() {
            this->onCopyState(nullptr);
        });
        this->defineKeybind("keybind-paste-state", [this]() {
            this->onPasteState(nullptr);
        });
        this->defineKeybind("keybind-paste-color", [this]() {
            this->onPasteColor(nullptr);
        });

        this->defineKeybind("keybind-enlarge-grid-size", [this]() {
            incrementGridSize(this);
        });
        this->defineKeybind("keybind-ensmallen-grid-size", [this]() {
            decrementGridSize(this);
        });

        this->defineKeybind("keybind-save-level", [this]() {
            using Clock = std::chrono::steady_clock;
            static std::optional<Clock::time_point> lastAttempt;
            const auto now = Clock::now();
            if (lastAttempt && now - *lastAttempt < std::chrono::seconds(2)) return;
            lastAttempt = now;

            if (m_editorLayer->m_playbackMode != PlaybackMode::Not) {
                this->onStopPlaytest(nullptr);
            }
            LocalLevelManager::get()->waitForSave(30.0);
            const bool saved = m_editorLayer->saveLevel();
            Notification::create(saved ? "Level saved" : "Level save failed",
                saved ? NotificationIcon::Success : NotificationIcon::Error)->show();
        });
        this->defineKeybind("keybind-pause-resume-playtest", [this]() {
            // LevelEditorLayer::onPausePlaytest is inlined at least on Windows 
            // but this does the job better probably anyway sooo
            if (m_editorLayer->m_playbackMode != PlaybackMode::Not) {
                this->onPlaytest(nullptr);
            }
        });

        this->defineKeybind("keybind-build-helper", [this]() {
            if (auto pause = EditorPauseLayer::create(m_editorLayer)) {
                if (auto btn = typeinfo_cast<CCMenuItem*>(pause->querySelector("build-helper-button"))) {
                    btn->activate();
                }
            }
        });
        this->defineKeybind("keybind-create-loop", [this]() {
            if (auto pause = EditorPauseLayer::create(m_editorLayer)) {
                if (auto btn = typeinfo_cast<CCMenuItem*>(pause->querySelector("create-loop-button"))) {
                    btn->activate();
                }
            }
        });
        this->defineKeybind("keybind-align-x", [this]() {
            this->alignObjects(this->getSelectedObjects(), false);
        });
        this->defineKeybind("keybind-align-y", [this]() {
            this->alignObjects(this->getSelectedObjects(), true);
        });
        this->defineKeybind("keybind-select-all", [this]() {
            this->selectAll();
        });
        this->defineKeybind("keybind-select-all-left", [this]() {
            this->selectAllWithDirection(true);
        });
        this->defineKeybind("keybind-select-all-right", [this]() {
            this->selectAllWithDirection(false);
        });

        this->defineKeybind("keybind-move-obj-half-left", [this] {
            this->moveObjectCall(EditCommand::HalfLeft);
        });
        this->defineKeybind("keybind-move-obj-half-right", [this] {
            this->moveObjectCall(EditCommand::HalfRight);
        });
        this->defineKeybind("keybind-move-obj-half-up", [this] {
            this->moveObjectCall(EditCommand::HalfUp);
        });
        this->defineKeybind("keybind-move-obj-half-down", [this] {
            this->moveObjectCall(EditCommand::HalfDown);
        });
        this->defineKeybind("keybind-move-obj-quarter-left", [this] {
            this->moveObjectCall(EditCommandExt::QuarterLeft);
        });
        this->defineKeybind("keybind-move-obj-quarter-right", [this] {
            this->moveObjectCall(EditCommandExt::QuarterRight);
        });
        this->defineKeybind("keybind-move-obj-quarter-up", [this] {
            this->moveObjectCall(EditCommandExt::QuarterUp);
        });
        this->defineKeybind("keybind-move-obj-quarter-down", [this] {
            this->moveObjectCall(EditCommandExt::QuarterDown);
        });
        this->defineKeybind("keybind-move-obj-eighth-left", [this] {
            this->moveObjectCall(EditCommandExt::EighthLeft);
        });
        this->defineKeybind("keybind-move-obj-eighth-right", [this] {
            this->moveObjectCall(EditCommandExt::EighthRight);
        });
        this->defineKeybind("keybind-move-obj-eighth-up", [this] {
            this->moveObjectCall(EditCommandExt::EighthUp);
        });
        this->defineKeybind("keybind-move-obj-eighth-down", [this] {
            this->moveObjectCall(EditCommandExt::EighthDown);
        });
        this->defineKeybind("keybind-move-obj-big-left", [this] {
            this->moveObjectCall(EditCommand::BigLeft);
        });
        this->defineKeybind("keybind-move-obj-big-right", [this] {
            this->moveObjectCall(EditCommand::BigRight);
        });
        this->defineKeybind("keybind-move-obj-big-up", [this] {
            this->moveObjectCall(EditCommand::BigUp);
        });
        this->defineKeybind("keybind-move-obj-big-down", [this] {
            this->moveObjectCall(EditCommand::BigDown);
        });

        this->defineKeybind("keybind-group-summary", [this] {
            GroupSummaryPopup::create(this)->show();
        });

        return true;
    }

    void defineKeybind(const char* key, std::function<void()> callback) {
        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), key),
            [=](Keybind const&, bool down, bool, double) {
                if (down) {
                    callback();
                }
            }
        );
    }
};

#endif
