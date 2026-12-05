// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/DrawGridLayer.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GJGroundLayer.hpp>
#include <Geode/utils/cocos.hpp>
#include <utils/BEMenuItemToggler.hpp>
#include <utils/Editor.hpp>
#include <utils/HolyUB.hpp>
#include <features/supporters/Pro.hpp>
#include <alphalaneous.editortab_api/API.hpp>

using namespace geode::prelude;

class $modify(GameObjectExtra, GameObject) {
    struct Fields {
        std::optional<bool> visibilityBeforeLdm;
    };

    void refreshLdmVisibility() {
        auto& previous = m_fields->visibilityBeforeLdm;
        if (this->shouldHide()) {
            this->setVisible(previous.value_or(this->isVisible()));
        } else if (previous) {
            this->setVisible(*previous);
        }
    }

    $override
    void setVisible(bool visible) {
        auto& previous = m_fields->visibilityBeforeLdm;
        if (this->shouldHide()) {
            previous = visible;
            GameObject::setVisible(false);
        } else {
            previous.reset();
            GameObject::setVisible(visible);
        }
    }

    bool shouldHide() const {
        return
            m_isHighDetail &&
            // Only in the editor
            EditorUI::get() && 
            Mod::get()->template getSavedValue<bool>("hide-ldm", false);
    }
};

struct $modify(ViewTabUI, EditorUI) {
    static void onModify(auto& self) {
        (void)self.setHookPriority("EditorUI::selectObject", Priority::VeryLate);
        (void)self.setHookPriority("EditorUI::selectObjects", Priority::VeryLate);
    }

    ButtonSprite* createViewToggleSpr(const char* frame, bool selected) {
        auto top = CCSprite::createWithSpriteFrameName(frame);
        return ButtonSprite::create(
            top, 50, true, 50.f, (selected ? "GJ_button_02.png" : "GJ_button_01.png"), .8f
        );
    }
    BEMenuItemToggler* createViewToggle(
        const char* frame,
        std::function<bool()> get,
        std::function<void(bool)> set,
        std::function<bool()> shouldEnable = nullptr
    ) {
        auto off = createViewToggleSpr(frame, false);
        auto on  = createViewToggleSpr(frame, true);
        auto toggler = BEMenuItemToggler::create(off, on, get, set, shouldEnable);
        return toggler;
    }
    BEMenuItemToggler* createViewToggleGV(
        const char* frame, const char* gv,
        std::function<bool()> shouldEnable = nullptr
    ) {
        return this->createViewToggle(
            frame,
            [gv]() { return GameManager::get()->getGameVariable(gv); },
            [this, gv](bool enabled) {
                GameManager::get()->setGameVariable(gv, enabled);
                m_editorLayer->updateOptions();
                static_cast<ViewTabUI*>(EditorUI::get())->updateViewTab();
            },
            shouldEnable
        );
    }
    BEMenuItemToggler* createViewToggleMSV(
        const char* frame, const char* modSavedValue,
        bool defaultValue = false, std::function<bool()> shouldEnable = nullptr
    ) {
        return this->createViewToggle(
            frame,
            [modSavedValue, defaultValue]() {
                return Mod::get()->template getSavedValue<bool>(modSavedValue, defaultValue);
            },
            [modSavedValue](bool enabled) {
                Mod::get()->setSavedValue(modSavedValue, enabled);
                static_cast<ViewTabUI*>(EditorUI::get())->updateViewTab();
            },
            shouldEnable
        );
    }
    BEMenuItemToggler* createViewToggleMS(
        const char* frame, const char* modSettingKey,
        std::function<bool()> shouldEnable = nullptr
    ) {
        return this->createViewToggle(
            frame,
            [modSettingKey]() { return Mod::get()->getSettingValue<bool>(modSettingKey); },
            [modSettingKey](bool enabled) {
                Mod::get()->setSettingValue(modSettingKey, enabled);
                static_cast<ViewTabUI*>(EditorUI::get())->updateViewTab();
            },
            shouldEnable
        );
    }

    void updateViewTab() {
        if (auto mode = alpha::editor_tabs::getMode(alpha::editor_tabs::View)) {
            if (auto tab = mode->getTab("view"_spr)) {
                if (auto editorTab = tab->getNode()) {
                    for (auto item : CCArrayExt<CCNode*>(editorTab->getItems())) {
                        if (auto toggle = typeinfo_cast<BEMenuItemToggler*>(item)) {
                            toggle->updateState();
                        }
                    }
                }
            }
        }
    }



    $override
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;
        
        if (!Mod::get()->template getSettingValue<bool>("view-menu")) {
            return true;
        }

        auto viewMode = alpha::editor_tabs::getMode(alpha::editor_tabs::View);
        if (!viewMode) {
            log::warn("EditorUI::init: Editor Tab API View mode is unavailable");
            return true;
        }

        auto tabNode = alpha::editor_tabs::EditorTab::create(CCArray::create());
        if (!tabNode) return true;

        // For some reason using a class that inherits from CCMenuItemToggler 
        // for the view toggles was causing super weird crashes, so will have 
        // to make due with this :/

        tabNode->addItem(this->createViewToggle(
            "v-rotation.png"_spr,
            [] { return GameManager::get()->getGameVariable("0118"); },
            [this](bool) {
                fakeEditorPauseLayer(m_editorLayer)->togglePreviewAnim(nullptr);
            }
        ));
        tabNode->addItem(this->createViewToggle(
            "v-particles.png"_spr,
            [] { return GameManager::get()->getGameVariable("0117"); },
            [this](bool enabled) {
                GameManager::get()->setGameVariable("0117", enabled);
                m_editorLayer->updatePreviewParticles();
            }
        ));
        tabNode->addItem(this->createViewToggleGV("v-shaders.png"_spr, "0158"));
        auto ldmToggle = this->createViewToggle(
            "v-ldm.png"_spr,
            [] { return Mod::get()->getSavedValue("hide-ldm", false); },
            [this](bool enabled) {
                Mod::get()->setSavedValue("hide-ldm", enabled);
                for (auto obj : CCArrayExt<GameObjectExtra*>(m_editorLayer->m_objects)) {
                    if (obj->m_isHighDetail) obj->refreshLdmVisibility();
                }
            }
        );
        ldmToggle->setID("hide-ldm-button"_spr);
        tabNode->addItem(ldmToggle);
        tabNode->addItem(this->createViewToggle(
            "v-preview-mode.png"_spr,
            [] { return GameManager::get()->getGameVariable("0036"); },
            [this](bool enabled) {
                GameManager::get()->setGameVariable("0036", enabled);
                // Let's not be funny and ruin everyone's levels
                if (m_editorLayer->m_playbackMode != PlaybackMode::Not) {
                    // Why was this being called separately? `onStopPlaytest` already calls it
                    // m_editorLayer->resetMovingObjects();
                    this->onStopPlaytest(m_playtestBtn);
                }
                m_editorLayer->updateEditorMode();
            }
        ));
        tabNode->addItem(this->createViewToggle(
            "v-bpm-lines.png"_spr,
            [] { return GameManager::get()->m_showSongMarkers; },
            [](bool enable) {
                GameManager::get()->m_showSongMarkers = enable;
            }
        ));
        tabNode->addItem(this->createViewToggleMSV("v-position-line.png"_spr, "pos-line"));
        tabNode->addItem(this->createViewToggleGV("v-duration-lines.png"_spr, "0058"));
        tabNode->addItem(this->createViewToggleGV("v-effect-lines.png"_spr, "0043"));
        tabNode->addItem(this->createViewToggle(
            "v-ground.png"_spr,
            [] { return GameManager::get()->getGameVariable("0037"); },
            [this](bool enable) {
                GameManager::get()->setGameVariable("0037", enable);
                if (auto ground = m_editorLayer->m_groundLayer) ground->setVisible(enable);
            }
        ));
        tabNode->addItem(this->createViewToggleGV("v-grid.png"_spr, "0038"));
        tabNode->addItem(this->createViewToggleMSV("v-dash-lines.png"_spr, "show-dash-lines"));
        tabNode->addItem(this->createViewToggleGV("v-hitboxes.png"_spr, "0045"));

        // todo: toggling any of these currently does not update the rest of the buttons
        auto indToggle = this->createViewToggleMS("v-indicators.png"_spr, "trigger-indicators");
        tabNode->addItem(indToggle);
        tabNode->addItem(this->createViewToggleMSV(
            "v-indicators-trigger-to-trigger.png"_spr,
            "trigger-indicators-trigger-to-trigger",
            false,
            [indToggle] { return indToggle->isToggled(); }
        ));
        // todo: show this one as disabled if there are too many objects
        auto showAll = this->createViewToggleMSV(
            "v-indicators-all.png"_spr,
            "trigger-indicators-show-all",
            false,
            [indToggle] { return indToggle->isToggled(); }
        );
        tabNode->addItem(showAll);
        tabNode->addItem(this->createViewToggleMSV(
            "v-indicators-cluster-outline.png"_spr,
            "trigger-indicators-cluster-outlines",
            false,
            [indToggle, showAll] { return indToggle->isToggled() && showAll->isToggled(); }
        ));
        tabNode->addItem(this->createViewToggleMSV(
            "v-indicators-blocky.png"_spr,
            "trigger-indicators-blocky",
            false,
            [indToggle] { return indToggle->isToggled(); }
        ));

        auto viewTab = viewMode->createTab(
            "view"_spr,
            tabNode,
            CCSprite::createWithSpriteFrameName("tab-view.png"_spr)
        );
        if (!viewTab) return true;
        viewMode->removeTab("view");
        viewMode->switchTab(viewTab);

        tabNode->addEventListener(
            alpha::editor_tabs::Tab::SwitchTabEvent(viewTab),
            [this](bool shown) {
                if (shown) {
                    this->updateViewTab();
                }
            }
        );

        log::info("EditorUI::init: registered AapeachEdit View tab with {} controls", tabNode->getItems()->count());

        this->addEventListener(
            KeybindSettingPressedEventV3(Mod::get(), "keybind-view-mode"),
            [=, this](Keybind const&, bool down, bool, double) {
                if (down && m_editorLayer->m_playbackMode == PlaybackMode::Not) {
                    this->onToggleView(nullptr);
                }
            }
        );

        this->updateViewTab();

        return true;
    }


    void onToggleView(CCObject*) {
        alpha::editor_tabs::switchMode(alpha::editor_tabs::View);
    }

    $override
    void selectObject(GameObject* obj, bool filter) {
        if (!static_cast<GameObjectExtra*>(obj)->shouldHide()) {
            EditorUI::selectObject(obj, filter);
        }
    }
    $override
    void selectObjects(CCArray* objs, bool ignoreFilters) {
        // filter out LDM objects
        if (objs) {
            unsigned int objCount = objs->count();
            for (unsigned int i = 0; i < objCount; i++) {
                auto obj = static_cast<GameObjectExtra*>(objs->objectAtIndex(i));
                if (obj->shouldHide()) {
                    objs->removeObjectAtIndex(i--, false);
                    --objCount;
                }
            }
        }
        EditorUI::selectObjects(objs, ignoreFilters);
    }
};

class $modify(DrawGridLayer) {
    $override
    void draw() {
        bool origBool = m_editorLayer->m_previewMode;
        m_editorLayer->m_previewMode = Mod::get()->template getSavedValue<bool>("pos-line");
        DrawGridLayer::draw();
        m_editorLayer->m_previewMode = origBool;
    }
};

class $modify(LevelEditorLayer) {
    void updateOptions() {
        LevelEditorLayer::updateOptions();
        if (m_editorUI) static_cast<ViewTabUI*>(m_editorUI)->updateViewTab();
    }
};
