// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#include <utils/UIDiagnostics.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/binding/GameToolbox.hpp>
#include "AboutBEPopup.hpp"

using namespace geode::prelude;

// "guidelines-menu" does not exist in every GD / Node IDs version; fall back to 
// our own menu so the pause layer never crashes
static CCNode* getAboutMenu(CCNode* pauseLayer) {
    if (auto menu = pauseLayer->getChildByID("guidelines-menu")) {
        return menu;
    }
    if (auto menu = pauseLayer->getChildByID("about-menu"_spr)) {
        return menu;
    }
    auto winSize = CCDirector::get()->getWinSize();
    auto menu = CCMenu::create();
    menu->setID("about-menu"_spr);
    menu->setPosition(winSize.width - 30.f, 30.f);
    menu->setContentSize(ccp(40.f, 40.f));
    menu->setZOrder(10);
    pauseLayer->addChild(menu);
    return menu;
}

class $modify(AboutBEPauseLayer, EditorPauseLayer) {
    $override
    bool init(LevelEditorLayer* lel) {
        if (!EditorPauseLayer::init(lel))
            return false;

        auto menu = getAboutMenu(this);
        if (!menu) return true;

        auto spr = CCSprite::createWithSpriteFrameName("ae-button.png"_spr);
        spr->setScale(.92f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(AboutBEPauseLayer::onAbout)
        );
        btn->setID("about"_spr);
        menu->addChild(btn);
        menu->updateLayout();

        if (!Mod::get()->template getSavedValue<bool>("highlighted-be-button")) {
            auto overlay = CCLayerColor::create({ 0, 0, 0, 150 });
            overlay->setOpacity(0);
            overlay->runAction(CCFadeTo::create(.25f, 185));
            overlay->setZOrder(500);
            overlay->setID("be-highlight-overlay"_spr);
            this->addChild(overlay);

            btn->setPosition(btn->getParent()->convertToWorldSpace(btn->getPosition()));
            {
                auto ref = Ref(btn);
                btn->removeFromParent();
                overlay->addChild(btn);
            }

            btn->runAction(CCSequence::create(
                CCDelayTime::create(.1f),
                CCEaseElasticOut::create(CCScaleTo::create(.75f, 2.f), 2.f),
                CCTintTo::create(.15f, 0, 155, 255),
                CCTintTo::create(.15f, 255, 255, 255),
                CCDelayTime::create(.1f),
                CCTintTo::create(.15f, 0, 155, 255),
                CCTintTo::create(.15f, 255, 255, 255),
                CCEaseElasticIn::create(CCScaleTo::create(.75f, .92f), 2.f),
                CCCallFunc::create(this, callfunc_selector(AboutBEPauseLayer::markButtonAsHighlighted)),
                nullptr
            ));
        }
        
        this->scheduleOnce(schedule_selector(AboutBEPauseLayer::tracePauseUI), 0.f);
        return true;
    }

    void tracePauseUI(float) {
        be::traceUI(this, "AboutBEPauseLayer::init / pause post-init");
    }

    void markButtonAsHighlighted() {
        Mod::get()->setSavedValue("highlighted-be-button", true);
        auto overlay = this->getChildByID("be-highlight-overlay"_spr);
        if (!overlay) return;
        {
            auto btn = overlay->getChildByID("about"_spr);
            auto menu = getAboutMenu(this);
            if (btn && menu) {
                auto ref = Ref(btn);
                btn->removeFromParent();
                menu->addChild(btn);
                menu->updateLayout();
            }
        }
        overlay->runAction(CCSequence::create(
            CCFadeTo::create(.25f, 0),
            CCRemoveSelf::create(),
            nullptr
        ));
    }

    void onAbout(CCObject*) {
        AboutBEPopup::create()->show();
    }
};

#include <alphalaneous.editortab_api/API.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <cvolton.level-id-api/EditorIDs.hpp>
#include <hjfod.gmd-api/include/GMD.hpp>
#include <utils/BEMenuItemToggler.hpp>
#include <utils/GmdPath.hpp>
#include "../LayerNames.hpp"
#include "../LayerList.hpp"
#include "../LayerVisibility.hpp"
#include "../scripting/Scripting.hpp"
#include "../scripting/ScriptingUI.hpp"
#include <Geode/ui/TextInput.hpp>

class $modify(AapeachEditUITestMenu, MenuLayer) {
    $override
    bool init() {
        if (!MenuLayer::init()) return false;
        static bool started = false;
        if (!started && Loader::get()->getLaunchFlag("aapeachedit-ui-test")) {
            started = true;
            this->scheduleOnce(schedule_selector(AapeachEditUITestMenu::openTestEditor), 1.f);
        }
        return true;
    }

    static void testLdmToggle(EditorUI* ui) {
        auto mode = alpha::editor_tabs::getMode(alpha::editor_tabs::View);
        auto tab = mode ? mode->getTab("view"_spr) : nullptr;
        auto node = tab ? tab->getNode() : nullptr;
        if (!node) return;
        mode->switchTab(tab);

        CCMenuItemSpriteExtra* button = nullptr;
        for (auto item : CCArrayExt<CCNode*>(node->getItems())) {
            if (item->getID() == "hide-ldm-button"_spr) {
                button = typeinfo_cast<CCMenuItemSpriteExtra*>(item);
                break;
            }
        }
        if (!button) return;

        auto editor = ui->m_editorLayer;
        auto visible = editor->createObject(1, {30, 30}, true);
        auto hidden = editor->createObject(1, {60, 30}, true);
        auto regular = editor->createObject(1, {90, 30}, true);
        if (!visible || !hidden || !regular) return;
        visible->m_isHighDetail = true;
        hidden->m_isHighDetail = true;

        auto mod = Mod::get();
        auto original = mod->getSavedValue("hide-ldm", false);
        if (original) button->activate();
        visible->setVisible(true);
        hidden->setVisible(false);
        regular->setVisible(true);

        button->activate();
        const bool enabled = mod->getSavedValue("hide-ldm", false) &&
            !visible->isVisible() && !hidden->isVisible() && regular->isVisible();
        button->activate();
        const bool restored = !mod->getSavedValue("hide-ldm", false) &&
            visible->isVisible() && !hidden->isVisible() && regular->isVisible();
        if (original) button->activate();
        log::info("[ldm-test] hide={}, restore={}, original setting restored={}",
            enabled, restored, mod->getSavedValue("hide-ldm", false) == original);
    }

    static void auditEditorControls(EditorUI* ui) {
        auto view = alpha::editor_tabs::getMode(alpha::editor_tabs::View);
        auto tab = view ? view->getTab("view"_spr) : nullptr;
        if (!tab || !tab->getNode()) return;
        view->switchTab(tab);
        unsigned index = 0;
        for (auto item : CCArrayExt<CCNode*>(tab->getNode()->getItems())) {
            auto toggle = typeinfo_cast<BEMenuItemToggler*>(item);
            if (!toggle) continue;
            toggle->updateState();
            const bool before = toggle->m_getter();
            toggle->activate();
            const bool changed = toggle->m_getter() != before;
            toggle->activate();
            const bool restored = toggle->m_getter() == before;
            toggle->updateState();
            log::info("[control-audit] view {} changed={} restored={}", ++index, changed, restored);
        }

        alpha::editor_tabs::switchMode(alpha::editor_tabs::Edit);
        auto object = ui->m_editorLayer->createObject(1, {150, 150}, true);
        auto panel = ui->getChildByID("custom-move-menu"_spr);
        if (!object || !panel) return;
        ui->selectObject(object, false);
        for (auto size : {"half", "quarter", "eighth", "unit", "small", "grid", "large", "tiny"}) {
            for (auto direction : {"up", "down", "left", "right"}) {
                auto id = fmt::format("{}/move-{}-{}-button", Mod::get()->getID(), direction, size);
                auto button = typeinfo_cast<CCMenuItemSpriteExtra*>(panel->getChildByIDRecursive(id));
                auto before = object->getPosition();
                if (button) button->activate();
                auto delta = object->getPosition() - before;
                log::info("[control-audit] {} {} found={} delta=({}, {})", size, direction, button != nullptr, delta.x, delta.y);
            }
        }
    }

    static void logLayerRow(EditorUI* ui, char const* step) {
        auto menu = ui->getChildByID("layer-menu");
        if (!menu) return;
        std::string row;
        for (auto child : CCArrayExt<CCNode*>(menu->getChildren())) {
            if (!child->isVisible()) continue;
            row += fmt::format(" {}@{:.1f}w{:.1f}", child->getID(), child->getPositionX(), child->getScaledContentSize().width);
        }
        auto label = ui->m_currentLayerLabel;
        log::info("[layer-audit] {}: layer={} menu visible={} x={:.1f} scale={:.2f} label='{}' scale={:.2f} size={:.1f} |{}",
            step, ui->m_editorLayer->m_currentLayer, menu->isVisible(), menu->getPositionX(), menu->getScale(),
            label ? label->getString() : "", label ? label->getScale() : 0.f,
            label ? label->getContentSize().width : 0.f, row);

        // Layer name: where it is on screen, and whether it overlaps the
        // arrows or the bottom toolbar
        auto nameBtn = ui->getChildByIDRecursive("layer-name-button"_spr);
        if (!nameBtn) return;
        auto worldRect = [](CCNode* node) {
            auto box = node->boundingBox();
            auto parent = node->getParent();
            auto min = parent->convertToWorldSpace(ccp(box.getMinX(), box.getMinY()));
            auto max = parent->convertToWorldSpace(ccp(box.getMaxX(), box.getMaxY()));
            return CCRect(min.x, min.y, max.x - min.x, max.y - min.y);
        };
        auto shown = nameBtn->isVisible() && nameBtn->getParent()->isVisible();
        auto rect = worldRect(nameBtn);
        bool overlaps = false;
        for (auto id : { "prev-layer-button", "next-layer-button", "all-layers-button" }) {
            auto btn = menu->getChildByID(id);
            if (btn && btn->isVisible() && worldRect(btn).intersectsRect(rect)) overlaps = true;
        }
        std::string text;
        if (auto nameLabel = nameBtn->getChildByType<CCNode>(0)) {
            if (auto bm = nameLabel->getChildByType<CCLabelBMFont>(0)) text = bm->getString();
        }
        log::info("[layer-audit] {}: name shown={} text='{}' rect=({:.1f},{:.1f} {:.1f}x{:.1f}) toolbar={:.1f} overlaps-row={} clear-of-toolbar={} saved='{}'",
            step, shown, text, rect.origin.x, rect.origin.y, rect.size.width, rect.size.height,
            ui->m_toolbarHeight, overlaps, rect.getMinY() >= ui->m_toolbarHeight,
            layer_names::get(ui->m_editorLayer->m_level, ui->m_editorLayer->m_currentLayer));

        // Layer list button: on screen, and clear of everything around it
        auto listBtn = ui->getChildByIDRecursive("layer-list-button"_spr);
        if (!listBtn) {
            log::warn("[layer-audit] {}: list button not found", step);
            return;
        }
        auto listShown = listBtn->isVisible() && listBtn->getParent()->isVisible();
        auto listRect = worldRect(listBtn);
        std::string hits;
        auto check = [&](CCNode* node) {
            if (!node || node == listBtn || !node->isVisible()) return;
            if (worldRect(node).intersectsRect(listRect)) hits += " " + node->getID();
        };
        for (auto child : CCArrayExt<CCNode*>(menu->getChildren())) check(child);
        for (auto child : CCArrayExt<CCNode*>(listBtn->getParent()->getChildren())) check(child);
        if (auto editorBtns = ui->getChildByID("editor-buttons-menu"); editorBtns && editorBtns->isVisible()) {
            for (auto child : CCArrayExt<CCNode*>(editorBtns->getChildren())) check(child);
        }
        auto winSize = CCDirector::get()->getWinSize();
        auto onScreen = listRect.getMinX() >= 0 && listRect.getMaxX() <= winSize.width &&
            listRect.getMinY() >= 0 && listRect.getMaxY() <= winSize.height;
        log::info("[layer-audit] {}: list shown={} rect=({:.1f},{:.1f} {:.1f}x{:.1f}) on-screen={} clear-of-toolbar={} overlaps='{}'",
            step, listShown, listRect.origin.x, listRect.origin.y, listRect.size.width, listRect.size.height,
            onScreen, listRect.getMinY() >= ui->m_toolbarHeight, hits);
    }

    static LayerListPopup* findLayerListPopup() {
        auto scene = CCDirector::get()->getRunningScene();
        for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
            if (auto popup = typeinfo_cast<LayerListPopup*>(child)) return popup;
        }
        return nullptr;
    }

    static void logLayerList(char const* step) {
        auto popup = findLayerListPopup();
        log::info("[layer-audit] {}: list popup open={}", step, popup != nullptr);
        if (!popup) return;
        auto scroll = popup->getChildByIDRecursive("layer-list"_spr);
        auto scrollLayer = typeinfo_cast<ScrollLayer*>(scroll);
        if (!scrollLayer) return;
        auto content = scrollLayer->m_contentLayer;
        log::info("[layer-audit] {}: list view={:.1f} content={:.1f} scrolled-y={:.1f}",
            step, scrollLayer->getContentHeight(), content->getContentHeight(), content->getPositionY());
        auto editor = LevelEditorLayer::get();
        for (auto rowNode : CCArrayExt<CCNode*>(content->getChildren())) {
            auto rowMenu = rowNode->getChildByType<CCMenu>(0);
            auto row = rowMenu ? rowMenu->getChildByType<CCMenuItemSpriteExtra>(0) : nullptr;
            if (!row) continue;
            auto node = row->getNormalImage();
            std::string text;
            for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
                if (auto label = typeinfo_cast<CCLabelBMFont*>(child)) text += fmt::format(" '{}'", label->getString());
            }
            bool highlighted = false;
            if (auto bg = rowNode->getChildByType<CCScale9Sprite>(0)) highlighted = bg->getColor().g > 100;
            // Whether the row is inside the visible part of the list
            auto y = rowNode->getPositionY() + content->getPositionY();
            auto inView = y >= 0 && y <= scrollLayer->getContentHeight();
            auto layer = row->getTag();
            auto lockBtn = rowMenu->getChildByID("lock-button");
            log::info("[layer-audit] {}:   {} tag={} y={:.1f} in-view={} current={} hidden={} locked={} lock-shown={}{}",
                step, row->getID(), layer, y, inView, highlighted,
                layer_visibility::isHidden(editor, layer), layer_visibility::isLocked(editor, layer),
                lockBtn && lockBtn->isVisible(), text);
        }
    }

    // Two objects on top of each other: hiding or locking the layer of the
    // one a tap picks should make the tap pick the other one
    static void auditOverlap(EditorUI* ui) {
        auto editor = ui->m_editorLayer;
        editor->m_currentLayer = -1;
        ui->updateGroupIDLabel();
        auto wasEnabled = editor->m_layerLockingEnabled;
        auto pos = ccp(330.f, 150.f);
        for (auto layer : { 30, 31 }) {
            if (auto obj = editor->createObject(1, pos, true)) obj->m_editorLayer = layer;
        }
        auto tap = [&] {
            auto obj = editor->objectAtPosition(pos);
            return obj ? static_cast<int>(obj->m_editorLayer) : -1;
        };
        auto swipe = [&] {
            std::string layers;
            auto objs = editor->objectsInRect(CCRect(pos.x - 5, pos.y - 5, 10, 10), false);
            for (auto obj : CCArrayExt<GameObject*>(objs)) layers += fmt::format(" {}", obj->m_editorLayer);
            return layers;
        };
        auto top = tap();
        auto other = top == 30 ? 31 : 30;
        auto before = swipe();

        layer_visibility::setHidden(editor, top, true);
        auto hiddenTap = tap();
        auto hiddenSwipe = swipe();
        layer_visibility::setHidden(editor, top, false);

        editor->m_layerLockingEnabled = false;
        layer_visibility::setLocked(editor, top, true);
        auto ownLockTap = tap();
        auto ownLockSwipe = swipe();
        layer_visibility::setLocked(editor, top, false);

        editor->m_layerLockingEnabled = true;
        layer_visibility::setLocked(editor, top, true);
        auto nativeLockTap = tap();
        layer_visibility::setLocked(editor, top, false);
        auto afterTap = tap();
        editor->m_layerLockingEnabled = wasEnabled;

        log::info("[layer-audit] overlap: top={} other={} swipe=[{}] | hidden: tap={} swipe=[{}] | own lock: tap={} swipe=[{}] | GD lock: tap={} | after: tap={} locks-left={}",
            top, other, before, hiddenTap, hiddenSwipe, ownLockTap, ownLockSwipe, nativeLockTap, afterTap,
            editor->m_lockedLayerCount);
    }

    static void toggleInList(int layer, char const* id) {
        auto popup = findLayerListPopup();
        auto row = popup ? popup->getChildByIDRecursive(fmt::format("layer-{}", layer)) : nullptr;
        if (!row) {
            log::warn("[layer-audit] no list row for layer {}", layer);
            return;
        }
        activateIn(row, id);
    }

    // Which test objects are drawn and which ones select all picks
    static void logLayerVisibility(EditorUI* ui, char const* step) {
        auto editor = ui->m_editorLayer;
        std::string shown, hidden;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            auto tag = fmt::format(" {}/{}", obj->m_editorLayer, obj->m_editorLayer2);
            (obj->isVisible() ? shown : hidden) += tag;
        }
        // Select all on All layers, so it is not limited to the current layer
        auto current = editor->m_currentLayer;
        editor->m_currentLayer = -1;
        ui->selectAll();
        editor->m_currentLayer = current;
        std::string selected;
        bool selectedHidden = false;
        for (auto obj : CCArrayExt<GameObject*>(ui->getSelectedObjects())) {
            if (!obj->isVisible()) selectedHidden = true;
            if (obj->m_editorLayer == 2 || obj->m_editorLayer == 5 || obj->m_editorLayer == 7 || obj->m_editorLayer2 == 7) {
                selected += fmt::format(" {}/{}", obj->m_editorLayer, obj->m_editorLayer2);
            }
        }
        auto selectedCount = ui->getSelectedObjects()->count();
        ui->deselectAll();
        // A tap on the layer 2 object and on the layer 5 object
        auto tapped = [&](float x) {
            auto obj = editor->objectAtPosition(ccp(x, 90.f));
            return obj ? fmt::format("{}/{}", obj->m_editorLayer, obj->m_editorLayer2) : std::string("none");
        };
        log::info("[layer-audit] {}: hidden objects:{} | select all picked {} (layers 2/5/7:{}) picked-hidden={} | tap 2 -> {} tap 5 -> {} | native locking={} | shown {}",
            step, hidden, selectedCount, selected, selectedHidden, tapped(90.f), tapped(150.f),
            editor->m_layerLockingEnabled, shown.size() > 120 ? shown.substr(0, 120) + "..." : shown);
    }

    static void searchList(char const* query) {
        auto popup = findLayerListPopup();
        auto input = popup ? typeinfo_cast<TextInput*>(popup->getChildByIDRecursive("layer-search")) : nullptr;
        if (!input) {
            log::warn("[layer-audit] no list search box");
            return;
        }
        input->setString(query, true);
        auto empty = popup->getChildByIDRecursive("empty-label");
        log::info("[layer-audit] search '{}': empty label shown={}", query, empty && empty->isVisible());
        logLayerList(fmt::format("search '{}'", query).c_str());
    }

    static void pickFromList(EditorUI* ui, int layer) {
        auto popup = findLayerListPopup();
        if (!popup) {
            log::warn("[layer-audit] no list popup to pick from");
            return;
        }
        activateIn(popup, fmt::format("layer-row-{}", layer));
        log::info("[layer-audit] picked layer {}: current={} label='{}' popup closed={}",
            layer, ui->m_editorLayer->m_currentLayer,
            ui->m_currentLayerLabel ? ui->m_currentLayerLabel->getString() : "",
            findLayerListPopup() == nullptr);
    }

    static void addLayerObjects(LevelEditorLayer* editor) {
        // A few layers with objects, one object on two layers, and enough
        // layers that the list has to scroll
        auto add = [&](int layer, int layer2, float x) {
            auto obj = editor->createObject(1, { x, 90.f }, true);
            if (!obj) return;
            obj->m_editorLayer = layer;
            obj->m_editorLayer2 = layer2;
        };
        float x = 30.f;
        for (auto layer : { 0, 2, 2, 5, 7 }) add(layer, 0, x += 30.f);
        add(2, 7, x += 30.f);
        for (int layer = 10; layer <= 24; layer++) add(layer, 0, x += 30.f);
        std::string counts;
        for (auto [layer, count] : LayerListPopup::countObjects(editor)) counts += fmt::format(" {}:{}", layer, count);
        log::info("[layer-audit] layer object counts:{}", counts);
    }

    static LayerNamePopup* findLayerNamePopup() {
        auto scene = CCDirector::get()->getRunningScene();
        for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
            if (auto popup = typeinfo_cast<LayerNamePopup*>(child)) return popup;
        }
        return nullptr;
    }

    static void activateIn(CCNode* parent, std::string const& id) {
        if (!parent) return;
        if (auto btn = typeinfo_cast<CCMenuItemSpriteExtra*>(parent->getChildByIDRecursive(id))) {
            btn->activate();
        }
        else {
            log::warn("[layer-audit] button {} not found", id);
        }
    }

    static void renameWithPopup(EditorUI* ui, char const* name) {
        activateIn(ui, "layer-name-button"_spr);
        auto popup = findLayerNamePopup();
        log::info("[layer-audit] rename popup open={}", popup != nullptr);
        if (!popup) return;
        if (auto input = findFirstChildRecursive<TextInput>(popup, [](TextInput*) { return true; })) {
            log::info("[layer-audit] rename popup prefilled='{}'", input->getString());
            input->setString(name);
        }
        activateIn(popup, name[0] ? "save-button" : "clear-button");
        log::info("[layer-audit] rename popup closed={}", findLayerNamePopup() == nullptr);
    }

    static void auditLayerRow(EditorUI* ui) {
        // Steps run a few frames apart, like a player tapping the buttons
        auto steps = std::vector<std::pair<char const*, std::function<void()>>> {
            { "start", [] {
                // Names saved by earlier runs, to check they survive restarts
                auto saved = Mod::get()->getSavedValue<matjson::Value>("layer-names");
                log::info("[layer-audit] saved layer names at start: {}", saved.isObject() ? saved.size() : 0);
            } },
            { "objects", [ui] { addLayerObjects(ui->m_editorLayer); } },
            { "all layers", [ui] {
                ui->m_editorLayer->m_currentLayer = -1;
                ui->updateGroupIDLabel();
            } },
            { "ui hidden", [ui] { ui->showUI(false); } },
            { "ui shown", [ui] { ui->showUI(true); } },
            { "build tab", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Build); } },
            { "edit tab", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Edit); } },
            { "layer 0", [ui] {
                ui->m_editorLayer->m_currentLayer = 0;
                ui->updateGroupIDLabel();
            } },
            { "ui hidden 0", [ui] { ui->showUI(false); } },
            { "ui shown 0", [ui] { ui->showUI(true); } },
            { "name layer 0", [ui] { renameWithPopup(ui, "Background"); } },
            { "ui hidden named", [ui] { ui->showUI(false); } },
            { "ui shown named", [ui] { ui->showUI(true); } },
            { "build tab named", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Build); } },
            { "edit tab named", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Edit); } },
            { "all layers named", [ui] {
                ui->m_editorLayer->m_currentLayer = -1;
                ui->updateGroupIDLabel();
            } },
            { "layer 1 unnamed", [ui] {
                ui->m_editorLayer->m_currentLayer = 1;
                ui->updateGroupIDLabel();
            } },
            { "name layer 1 long", [ui] { renameWithPopup(ui, "Very Long Background Decor"); } },
            { "layer 0 named", [ui] {
                ui->m_editorLayer->m_currentLayer = 0;
                ui->updateGroupIDLabel();
            } },
            { "clear layer 0", [ui] { renameWithPopup(ui, ""); } },
            { "layer 1 kept", [ui] {
                ui->m_editorLayer->m_currentLayer = 1;
                ui->updateGroupIDLabel();
            } },
            { "name layer 7", [ui] {
                ui->m_editorLayer->m_currentLayer = 7;
                ui->updateGroupIDLabel();
                renameWithPopup(ui, "Deco");
            } },
            { "layer 5", [ui] {
                ui->m_editorLayer->m_currentLayer = 5;
                ui->updateGroupIDLabel();
            } },
            { "open list on 5", [ui] {
                activateIn(ui, "layer-list-button"_spr);
                logLayerList("open list on 5");
            } },
            { "pick 7", [ui] { pickFromList(ui, 7); } },
            { "open list on 7", [ui] {
                activateIn(ui, "layer-list-button"_spr);
                logLayerList("open list on 7");
            } },
            { "pick 22", [ui] { pickFromList(ui, 22); } },
            { "all layers list", [ui] {
                ui->m_editorLayer->m_currentLayer = -1;
                ui->updateGroupIDLabel();
            } },
            { "open list on all", [ui] {
                activateIn(ui, "layer-list-button"_spr);
                logLayerList("open list on all");
            } },
            { "pick 0", [ui] { pickFromList(ui, 0); } },
            { "ui hidden list", [ui] { ui->showUI(false); } },
            { "ui shown list", [ui] { ui->showUI(true); } },
            { "build tab list", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Build); } },
            { "edit tab list", [] { alpha::editor_tabs::switchMode(alpha::editor_tabs::Edit); } },
            { "open list for shot", [ui] {
                ui->m_editorLayer->m_currentLayer = 2;
                ui->updateGroupIDLabel();
                activateIn(ui, "layer-list-button"_spr);
                logLayerList("open list for shot");
            } },
            { "search 1", [] { searchList("1"); } },
            { "search DEC", [] { searchList("DEC"); } },
            { "search none", [] { searchList("zzz"); } },
            { "search cleared", [] { searchList(""); } },
            { "hide 2", [ui] {
                toggleInList(2, "hide-button");
                logLayerList("hide 2");
            } },
            { "after hide 2", [ui] { logLayerVisibility(ui, "after hide 2"); } },
            { "lock 5", [ui] {
                // With GD's layer locking setting off, the popup's own lock
                ui->m_editorLayer->m_layerLockingEnabled = false;
                toggleInList(5, "lock-button");
                logLayerList("lock 5");
            } },
            { "after lock 5", [ui] { logLayerVisibility(ui, "after lock 5"); } },
            { "close list", [ui] {
                if (auto popup = findLayerListPopup()) popup->onClose(nullptr);
                ui->m_editorLayer->m_currentLayer = 5;
                ui->updateGroupIDLabel();
                activateIn(ui, "layer-list-button"_spr);
                logLayerList("reopen list");
            } },
            { "show 2", [ui] {
                toggleInList(2, "hide-button");
                toggleInList(5, "lock-button");
            } },
            { "after show 2", [ui] { logLayerVisibility(ui, "after show 2"); } },
            { "lock 5 on 5", [ui] {
                // A locked layer can be selected while it is the current
                // layer, and not from other layers or All. GD's own lock is
                // left alone, with its setting on
                auto editor = ui->m_editorLayer;
                editor->m_layerLockingEnabled = true;
                editor->m_currentLayer = 5;
                ui->updateGroupIDLabel();
                toggleInList(5, "lock-button");
                auto tap5 = [&] {
                    auto obj = editor->objectAtPosition(ccp(150.f, 90.f));
                    return obj ? fmt::format("{}/{}", obj->m_editorLayer, obj->m_editorLayer2) : std::string("none");
                };
                auto selectAllCount = [&] {
                    ui->selectAll();
                    auto count = ui->getSelectedObjects()->count();
                    ui->deselectAll();
                    return count;
                };
                auto onFive = tap5();
                auto allOnFive = selectAllCount();
                editor->m_currentLayer = -1;
                auto onAll = tap5();
                editor->m_currentLayer = 7;
                auto allOnSeven = selectAllCount();
                editor->m_currentLayer = 5;
                log::info("[layer-audit] lock 5 on 5: locked={} GD locked={} | on 5: tap={} select all={} | on All: tap={} | on 7: select all={}",
                    layer_visibility::isLocked(editor, 5), editor->isLayerLocked(5),
                    onFive, allOnFive, onAll, allOnSeven);
            } },
            { "unlock 5", [ui] {
                toggleInList(5, "lock-button");
                log::info("[layer-audit] unlock 5: locked={}", layer_visibility::isLocked(ui->m_editorLayer, 5));
            } },
            { "overlap", [ui] { auditOverlap(ui); } },
            { "lock 0", [ui] {
                // Layer 0 can be locked too, with GD's layer locking on or off
                auto editor = ui->m_editorLayer;
                editor->m_currentLayer = -1;
                ui->updateGroupIDLabel();
                auto tap0 = [&] {
                    auto obj = editor->objectAtPosition(ccp(60.f, 90.f));
                    return obj ? fmt::format("{}/{}", obj->m_editorLayer, obj->m_editorLayer2) : std::string("none");
                };
                auto before = tap0();
                std::string results;
                for (auto native : { true, false }) {
                    editor->m_layerLockingEnabled = native;
                    toggleInList(0, "lock-button");
                    auto row = findLayerListPopup() ? findLayerListPopup()->getChildByIDRecursive("layer-0") : nullptr;
                    auto lockBtn = row ? row->getChildByIDRecursive("lock-button") : nullptr;
                    ui->selectAll();
                    auto picked0 = false;
                    for (auto obj : CCArrayExt<GameObject*>(ui->getSelectedObjects())) {
                        if (obj->m_editorLayer == 0) picked0 = true;
                    }
                    ui->deselectAll();
                    results += fmt::format(" | GD locking={}: lock shown={} locked={} GD locked 0={} tap={} select all picks 0={}",
                        native, lockBtn && lockBtn->isVisible(), layer_visibility::isLocked(editor, 0),
                        editor->isLayerLocked(0), tap0(), picked0);
                    toggleInList(0, "lock-button");
                    results += fmt::format(" unlocked tap={}", tap0());
                }
                log::info("[layer-audit] lock 0: before tap={}{}", before, results);
            } },
            { "hide for shot", [ui] {
                ui->m_editorLayer->m_currentLayer = 5;
                ui->updateGroupIDLabel();
                toggleInList(2, "hide-button");
                toggleInList(7, "lock-button");
                logLayerList("hide for shot");
            } },
        };
        auto actions = CCArray::create();
        for (auto& [name, step] : steps) {
            actions->addObject(CallFuncExt::create([ui, name, step] {
                step();
            }));
            actions->addObject(CCDelayTime::create(.3f));
            actions->addObject(CallFuncExt::create([ui, name] { logLayerRow(ui, name); }));
        }
        ui->runAction(CCSequence::create(actions));
    }

    static std::shared_ptr<JsScript> findScript(std::string const& title) {
        for (auto script : ScriptManager::get()->getScripts()) {
            if (script->getTitle() == title) return script;
        }
        log::warn("[script-audit] no script '{}'", title);
        return nullptr;
    }

    static void logScript(char const* step, std::shared_ptr<JsScript> script) {
        if (!script) return;
        std::string logs;
        for (auto const& entry : script->getLastRunLogs()) {
            logs += fmt::format(" | [{}] {}", static_cast<int>(entry.level), entry.message);
        }
        log::info("[script-audit] {}: running={}{}", step, script->isRunning(), logs);
    }

    static CCNode* findInputPopup() {
        auto scene = CCDirector::get()->getRunningScene();
        return scene ? scene->getChildByID("script-input-popup"_spr) : nullptr;
    }

    static void collectInputs(CCNode* node, std::vector<TextInput*>& out) {
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            if (auto input = typeinfo_cast<TextInput*>(child)) out.push_back(input);
            else collectInputs(child, out);
        }
    }

    // Fills the input popup (empty strings keep the default) and presses Run
    static void answerInput(char const* step, std::vector<std::string> const& values) {
        auto popup = findInputPopup();
        if (!popup) {
            log::warn("[script-audit] {}: no input popup", step);
            return;
        }
        std::vector<TextInput*> inputs;
        collectInputs(popup, inputs);
        std::string shown;
        for (size_t i = 0; i < inputs.size(); i += 1) {
            shown += fmt::format(" '{}'", inputs[i]->getString());
            if (i < values.size() && !values[i].empty()) inputs[i]->setString(values[i]);
        }
        log::info("[script-audit] {}: input popup with {} inputs, defaults{}", step, inputs.size(), shown);
        activateIn(popup, "run-button");
        log::info("[script-audit] {}: input popup closed={}", step, findInputPopup() == nullptr);
    }

    static std::string describeSelected(EditorUI* ui) {
        std::string out;
        for (auto obj : CCArrayExt<GameObject*>(ui->getSelectedObjects())) {
            std::string groups;
            if (obj->m_groups) {
                for (short i = 0; i < obj->m_groupCount; i += 1) groups += fmt::format("{},", obj->m_groups->at(i));
            }
            out += fmt::format(" ({:.0f},{:.0f} r{:.0f} g{})", obj->getPositionX(), obj->getPositionY(), obj->getRotation(), groups);
        }
        return out;
    }

    // Saves what is on screen, since screenshots from outside the game can
    // come out stale
    static void saveShot(char const* name) {
        auto size = CCDirector::get()->getWinSize();
        auto tex = CCRenderTexture::create(size.width, size.height);
        tex->begin();
        CCDirector::get()->getRunningScene()->visit();
        tex->end();
        auto path = Mod::get()->getSaveDir() / fmt::format("{}.png", name);
        auto image = tex->newCCImage(true);
        auto saved = image && image->saveToFile(path.string().c_str(), false);
        CC_SAFE_RELEASE(image);
        log::info("[script-audit] saved shot {} = {}", path.string(), saved);
    }

    static void auditScripts(EditorUI* ui) {
        // Test scripts in the user scripts folder
        auto dir = Mod::get()->getConfigDir() / "scripts";
        (void)file::createDirectoryAll(dir);
        (void)file::writeString(dir / "zz-audit.js",
            "/// @name Audit\n"
            "const a = editor.createObject(1, 300, 300);\n"
            "print(`created id=${a.id} x=${a.x} y=${a.y}`);\n"
            "a.x = 330; a.y = 345;\n"
            "print(`moved x=${a.x} y=${a.y}`);\n"
            "a.rotation = 45; print(`rotation=${a.rotation}`);\n"
            "a.layer = 4; print(`layer=${a.layer}`);\n"
            "print(`addGroup=${a.addGroup(77)} groups=${a.groups}`);\n"
            "a.removeGroup(77); print(`after remove groups=${a.groups.length}`);\n"
            "const before = editor.getAllObjects().length;\n"
            "a.delete();\n"
            "print(`all before=${before} after=${editor.getAllObjects().length}`);\n"
            "print(`layer=${editor.getCurrentLayer()} center=${JSON.stringify(editor.getViewCenter())}`);\n"
        );
        (void)file::writeString(dir / "zz-error.js", "/// @name Error Test\nprint('before');\nnotAFunction();\n");
        (void)file::writeString(dir / "zz-loop.js", "/// @name Loop Test\nwhile (true) {}\n");
        (void)file::writeString(dir / "zz-badtag.js", "/// @name Bad Tag\n/// @nope x\nprint('x');\n");

        auto steps = std::vector<std::pair<char const*, std::function<void()>>> {
            { "open popup", [ui] {
                auto btn = ui->getChildByIDRecursive("run-script-button"_spr);
                log::info("[script-audit] run script button found={} visible={}", btn != nullptr, btn && btn->isVisible());
                if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(btn)) item->activate();
            } },
            { "list", [] {
                std::string list;
                for (auto script : ScriptManager::get()->getScripts()) {
                    list += fmt::format(" | {} by {} runnable={}", script->getTitle(), script->getAuthor(), script->canRun());
                }
                log::info("[script-audit] scripts:{}", list);
                logScript("bad tag", findScript("Bad Tag"));
            } },
            { "audit", [] {
                auto script = findScript("Audit");
                if (script) script->run();
                logScript("audit", script);
            } },
            { "error", [] {
                auto script = findScript("Error Test");
                if (script) script->run();
                logScript("error", script);
            } },
            { "circle", [] {
                if (auto script = findScript("Create Circle")) script->run();
            } },
            { "circle input", [ui] {
                answerInput("circle", { "", "8", "60" });
                logScript("circle", findScript("Create Circle"));
                log::info("[script-audit] circle selected {}:{}", ui->getSelectedObjects()->count(), describeSelected(ui));
            } },
            { "groups", [] {
                if (auto script = findScript("Number Groups")) script->run();
            } },
            { "groups input", [ui] {
                answerInput("groups", { "100", "2" });
                logScript("groups", findScript("Number Groups"));
                log::info("[script-audit] groups selected:{}", describeSelected(ui));
            } },
            { "rotation", [] {
                if (auto script = findScript("Random Rotation")) script->run();
            } },
            { "rotation input", [ui] {
                answerInput("rotation", { "30" });
                logScript("rotation", findScript("Random Rotation"));
                log::info("[script-audit] rotation selected:{}", describeSelected(ui));
            } },
            { "deselect random", [ui] {
                auto script = findScript("Deselect random");
                if (script) script->run();
                logScript("deselect random", script);
                log::info("[script-audit] after deselect random: {} selected", ui->getSelectedObjects()->count());
            } },
            { "cancel", [] {
                if (auto script = findScript("Number Groups")) script->run();
            } },
            { "cancel input", [] {
                if (auto popup = typeinfo_cast<FLAlertLayer*>(findInputPopup())) popup->keyBackClicked();
                logScript("cancel", findScript("Number Groups"));
                log::info("[script-audit] cancel: input popup closed={}", findInputPopup() == nullptr);
            } },
            { "loop", [] {
                auto script = findScript("Loop Test");
                auto start = std::chrono::steady_clock::now();
                if (script) script->run();
                auto secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                log::info("[script-audit] loop stopped after {:.1f}s", secs);
                logScript("loop", script);
            } },
            { "pending on exit", [] {
                // Left waiting for input: must be stopped when the editor closes
                if (auto script = findScript("Create Circle")) script->run();
                log::info("[script-audit] waiting script running={}", findScript("Create Circle")->isRunning());
            } },
            { "close input", [] {
                if (auto popup = typeinfo_cast<FLAlertLayer*>(findInputPopup())) popup->keyBackClicked();
            } },
            { "delete", [] {
                auto scene = CCDirector::get()->getRunningScene();
                std::vector<CCNode*> buttons;
                std::function<void(CCNode*)> collect = [&](CCNode* node) {
                    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
                        if (child->getID() == "delete-button") buttons.push_back(child);
                        collect(child);
                    }
                };
                for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
                    if (typeinfo_cast<RunScriptPopup*>(child)) collect(child);
                }
                size_t user = 0;
                for (auto script : ScriptManager::get()->getScripts()) user += script->isUserScript();
                log::info("[script-audit] delete buttons={} user scripts={} all={}", buttons.size(), user, ScriptManager::get()->getScripts().size());
                // Delete the Audit script, a user script
                for (auto btn : buttons) {
                    auto row = btn->getParent() ? btn->getParent()->getParent() : nullptr;
                    auto node = typeinfo_cast<ScriptNode*>(row);
                    if (node && node->getScript()->getTitle() == "Audit") {
                        if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(btn)) item->activate();
                    }
                }
            } },
            { "delete confirm", [] {
                auto scene = CCDirector::get()->getRunningScene();
                auto alert = typeinfo_cast<FLAlertLayer*>(scene->getChildByID("delete-script-popup"_spr));
                log::info("[script-audit] delete popup found={}", alert != nullptr);
                if (alert && alert->m_alertProtocol) {
                    alert->m_alertProtocol->FLAlert_Clicked(alert, true);
                    alert->keyBackClicked();
                }
                auto dir = Mod::get()->getConfigDir() / "scripts";
                std::string list;
                for (auto script : ScriptManager::get()->getScripts()) list += " | " + script->getTitle();
                log::info("[script-audit] after delete: zz-audit exists={} scripts:{}", asp::fs::exists(dir / "zz-audit.js"), list);
                // A bundled script is hidden, not deleted
                if (auto script = findScript("Create Circle")) {
                    std::vector<CCNode*> found;
                    std::function<void(CCNode*)> collect = [&](CCNode* node) {
                        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
                            if (auto row = typeinfo_cast<ScriptNode*>(child)) {
                                if (auto btn = row->querySelector("delete-button")) found.push_back(btn);
                                return;
                            }
                            collect(child);
                        }
                    };
                    for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
                        if (typeinfo_cast<RunScriptPopup*>(child)) collect(child);
                    }
                    if (auto item = found.empty() ? nullptr : typeinfo_cast<CCMenuItemSpriteExtra*>(found.front())) item->activate();
                }
            } },
            { "hide confirm", [] {
                auto scene = CCDirector::get()->getRunningScene();
                auto alert = typeinfo_cast<FLAlertLayer*>(scene->getChildByID("delete-script-popup"_spr));
                if (alert && alert->m_alertProtocol) {
                    alert->m_alertProtocol->FLAlert_Clicked(alert, true);
                    alert->keyBackClicked();
                }
                std::string list;
                for (auto script : ScriptManager::get()->getScripts()) list += " | " + script->getTitle();
                auto restore = scene->getChildByIDRecursive("restore-button");
                log::info("[script-audit] after hide: restore visible={} scripts:{}", restore && restore->isVisible(), list);
                if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(restore)) item->activate();
                list.clear();
                for (auto script : ScriptManager::get()->getScripts()) list += " | " + script->getTitle();
                log::info("[script-audit] after restore: restore visible={} scripts:{}", restore && restore->isVisible(), list);
            } },
            { "show logs", [ui] {
                auto popups = CCDirector::get()->getRunningScene()->getChildrenCount();
                log::info("[script-audit] scene children={}", popups);
                if (auto script = findScript("Create Circle")) script->run();
                answerInput("shot", { "", "16", "120" });
            } },
            { "wait", [] { saveShot("script-popup"); } },
            { "wait 2", [] {} },
            { "wait 3", [] {} },
            { "wait 4", [] {} },
            { "wait 5", [] {} },
            { "wait 6", [] {} },
            { "wait 7", [] {} },
            { "wait 8", [] {} },
            { "wait 9", [] {} },
            { "wait 10", [] {} },
            { "wait 11", [] {} },
            { "wait 12", [] {} },
            { "wait 13", [] {} },
            { "wait 14", [] {} },
            { "wait 15", [] {} },
            { "input for shot", [] {
                // Left open for a screenshot of the input popup
                if (auto script = findScript("Number Groups")) script->run();
            } },
            { "input wait", [] {} },
            { "input wait 2", [] {} },
            { "input shot", [] { saveShot("script-input"); } },
        };
        auto actions = CCArray::create();
        for (auto& [name, step] : steps) {
            actions->addObject(CallFuncExt::create([name, step] {
                log::info("[script-audit] step {}", name);
                step();
            }));
            actions->addObject(CCDelayTime::create(.4f));
        }
        ui->runAction(CCSequence::create(actions));
    }

    static void auditQuickSave(LevelEditorLayer* editor) {
        auto level = editor->m_level;
        if (!Mod::get()->getSettingValue<bool>("quick-save")) {
            log::warn("[save-audit] quick save is disabled");
            return;
        }
        auto path = Mod::get()->getSaveDir() / "quicksave" /
            fmt::format("{}.gmd", EditorIDs::getID(level));
        editor->createObject(1, {210.f, 150.f}, true);
        const bool saved = editor->saveLevel();
        auto imported = gmd::importGmdAsLevel(be::gmdPath(path));
        const bool contentMatched = imported &&
            !level->m_levelString.empty() && (*imported)->m_levelString == level->m_levelString;
        log::info("[save-audit] saved={} imported={} content-matched={}", saved, imported.isOk(), contentMatched);
        if (imported) (void)asp::fs::removeFile(path);
    }

    void openTestEditor(float) {
        auto level = GJGameLevel::create();
        level->m_levelType = GJLevelType::Editor;
        level->m_levelName = "AapeachEdit UI Test";
        if (Loader::get()->getLaunchFlag("aapeachedit-script-audit")) {
            Mod::get()->setSettingValue("run-script-button", true);
        }
        if (auto scene = LevelEditorLayer::scene(level, false)) {
            CCDirector::get()->replaceScene(scene);
            Loader::get()->queueInMainThread([] {
                if (auto ui = EditorUI::get()) {
                    for (auto id : {alpha::editor_tabs::Edit, alpha::editor_tabs::View}) {
                        alpha::editor_tabs::switchMode(id);
                        auto menu = ui->getChildByID("custom-move-menu"_spr);
                        log::info("[ui-hook] test mode {}: movement panel visible={}", id, menu && menu->isVisible());
                        be::traceUI(ui, "test mode switch");
                    }
                    if (Loader::get()->getLaunchFlag("aapeachedit-ldm-test")) {
                        testLdmToggle(ui);
                    }
                    if (Loader::get()->getLaunchFlag("aapeachedit-control-audit")) {
                        auditEditorControls(ui);
                    }
                    if (Loader::get()->getLaunchFlag("aapeachedit-save-test")) {
                        auditQuickSave(ui->m_editorLayer);
                    }
                    if (Loader::get()->getLaunchFlag("aapeachedit-layer-audit")) {
                        auditLayerRow(ui);
                    }
                    if (Loader::get()->getLaunchFlag("aapeachedit-script-audit")) {
                        auditScripts(ui);
                    }
                }
            });
        }
    }
};
