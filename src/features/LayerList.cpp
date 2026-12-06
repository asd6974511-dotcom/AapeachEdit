// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "LayerList.hpp"
#include "LayerNames.hpp"
#include "LayerVisibility.hpp"
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/utils/string.hpp>

static constexpr float ROW_WIDTH = 260.f;
static constexpr float ROW_HEIGHT = 30.f;
static constexpr float LIST_HEIGHT = 160.f;
static constexpr float LIST_Y = -22.f;
// Width of the tappable number and name part of a row
static constexpr float SELECT_WIDTH = 158.f;

std::map<int, int> LayerListPopup::countObjects(LevelEditorLayer* editor) {
    std::map<int, int> counts;
    if (!editor || !editor->m_objects) return counts;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        int first = obj->m_editorLayer;
        int second = obj->m_editorLayer2;
        counts[first] += 1;
        // A second layer of 0 means the object has no second layer
        if (second > 0 && second != first) {
            counts[second] += 1;
        }
    }
    return counts;
}

bool LayerListPopup::matches(int layer, std::string const& name, std::string const& query) {
    auto q = string::trim(string::toLower(query));
    if (q.empty()) return true;
    if (fmt::format("{}", layer).starts_with(q)) return true;
    return string::toLower(name).find(q) != std::string::npos;
}

bool LayerListPopup::init(
    LevelEditorLayer* editor, geode::Function<void(int)> onSelect,
    geode::Function<void()> onLockChanged
) {
    if (!PopupWithCorners::init(320.f, 270.f))
        return false;

    m_onSelect = std::move(onSelect);
    m_onLockChanged = std::move(onLockChanged);
    m_editor = editor;
    m_level = editor->m_level;
    m_current = editor->m_currentLayer;
    m_counts = countObjects(editor);
    this->setTitle("Layers");

    m_search = TextInput::create(250.f, "Search number or name");
    m_search->setID("layer-search");
    m_search->setCommonFilter(CommonFilter::Any);
    m_search->setMaxCharCount(24);
    m_search->setScale(.8f);
    m_search->setCallback([this](std::string const& query) {
        this->updateList(query);
    });
    m_mainLayer->addChildAtPosition(m_search, Anchor::Center, ccp(0, 78));

    auto bg = CCLayerColor::create({ 130, 64, 32, 255 });
    bg->ignoreAnchorPointForPosition(false);
    m_mainLayer->addChildAtPosition(bg, Anchor::Center, ccp(0, LIST_Y));

    m_scrollLayer = ScrollLayer::create({ ROW_WIDTH, LIST_HEIGHT });
    m_scrollLayer->setID("layer-list"_spr);
    m_scrollLayer->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setGap(2)
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(m_scrollLayer->getContentHeight())
    );
    // ScrollLayer is anchored at its center
    m_mainLayer->addChildAtPosition(m_scrollLayer, Anchor::Center, ccp(0, LIST_Y));
    bg->setContentSize(m_scrollLayer->getContentSize() + ccp(10, 10));

    auto borders = ListBorders::create();
    borders->setContentSize(m_scrollLayer->getContentSize() + ccp(10, 10));
    m_mainLayer->addChildAtPosition(borders, Anchor::Center, ccp(0, LIST_Y));

    auto scrollbar = Scrollbar::create(m_scrollLayer);
    m_mainLayer->addChildAtPosition(
        scrollbar, Anchor::Center, ccp(m_scrollLayer->getContentWidth() / 2 + 15, LIST_Y)
    );

    m_emptyLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_emptyLabel->setScale(.45f);
    m_emptyLabel->setOpacity(205);
    m_emptyLabel->setID("empty-label");
    m_mainLayer->addChildAtPosition(m_emptyLabel, Anchor::Center, ccp(0, LIST_Y));

    this->updateList("");

    this->addCorners(Corner::Brown, Corner::Gold);
    return true;
}

void LayerListPopup::updateList(std::string const& query) {
    auto content = m_scrollLayer->m_contentLayer;
    content->removeAllChildren();
    CCNode* currentRow = nullptr;

    for (auto [layer, count] : m_counts) {
        auto name = layer_names::get(m_level, layer);
        if (!matches(layer, name, query)) continue;

        auto isCurrent = layer == m_current;
        auto row = CCNode::create();
        row->setContentSize({ ROW_WIDTH, ROW_HEIGHT });
        row->setAnchorPoint({ .5f, .5f });
        row->setID(fmt::format("layer-{}", layer));

        auto rowBg = CCScale9Sprite::create("square02c_001.png");
        rowBg->setColor(isCurrent ? ccColor3B { 60, 170, 60 } : ccColor3B { 25, 25, 25 });
        rowBg->setOpacity(isCurrent ? 200 : 90);
        rowBg->setScale(.5f);
        rowBg->setContentSize(row->getContentSize() / rowBg->getScale());
        row->addChildAtPosition(rowBg, Anchor::Center);

        auto menu = CCMenu::create();
        menu->setContentSize(row->getContentSize());
        menu->ignoreAnchorPointForPosition(false);
        row->addChildAtPosition(menu, Anchor::Center);

        // Number and name: tap to go to the layer
        auto node = CCNode::create();
        node->setContentSize({ SELECT_WIDTH, ROW_HEIGHT });
        node->setAnchorPoint({ .5f, .5f });

        auto number = CCLabelBMFont::create(fmt::format("{}", layer).c_str(), "bigFont.fnt");
        number->limitLabelWidth(40.f, .55f, .1f);
        number->setID("number-label");
        node->addChildAtPosition(number, Anchor::Left, ccp(25, 0));

        if (!name.empty()) {
            auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
            nameLabel->setAnchorPoint({ 0, .5f });
            nameLabel->limitLabelWidth(SELECT_WIDTH - 58.f, .45f, .1f);
            nameLabel->setID("name-label");
            node->addChildAtPosition(nameLabel, Anchor::Left, ccp(52, 0));
        }

        auto btn = CCMenuItemSpriteExtra::create(
            node, this, menu_selector(LayerListPopup::onSelectLayer)
        );
        btn->setTag(layer);
        btn->setID(fmt::format("layer-row-{}", layer));
        btn->m_scaleMultiplier = 1.03f;
        menu->addChildAtPosition(btn, Anchor::Left, ccp(SELECT_WIDTH / 2, 0));

        // Hide and lock buttons. Their icons are set in updateRow
        auto addToggle = [&](char const* id, SEL_MenuHandler callback, float x) {
            auto icon = CCNode::create();
            icon->setContentSize({ 22.f, 22.f });
            icon->setAnchorPoint({ .5f, .5f });
            auto toggle = CCMenuItemSpriteExtra::create(icon, this, callback);
            toggle->setTag(layer);
            toggle->setID(id);
            menu->addChildAtPosition(toggle, Anchor::Left, ccp(x, 0));
        };
        addToggle("hide-button", menu_selector(LayerListPopup::onToggleHidden), SELECT_WIDTH + 14.f);
        addToggle("lock-button", menu_selector(LayerListPopup::onToggleLocked), SELECT_WIDTH + 40.f);

        auto countLabel = CCLabelBMFont::create(
            fmt::format("{} {}", count, count == 1 ? "obj" : "objs").c_str(), "goldFont.fnt"
        );
        countLabel->setAnchorPoint({ 1, .5f });
        countLabel->limitLabelWidth(ROW_WIDTH - SELECT_WIDTH - 62.f, .5f, .1f);
        row->addChildAtPosition(countLabel, Anchor::Right, ccp(-8, 0));

        this->updateRow(row, layer);
        content->addChild(row);
        if (isCurrent) currentRow = row;
    }
    content->updateLayout();

    auto empty = content->getChildrenCount() == 0;
    m_emptyLabel->setString(m_counts.empty() ? "No objects in this level" : "No matching layers");
    m_emptyLabel->setVisible(empty);

    // Scroll so the current layer is in view, centered if it can be
    m_scrollLayer->scrollToTop();
    if (currentRow) {
        auto viewHeight = m_scrollLayer->getContentHeight();
        auto minY = viewHeight - content->getContentHeight();
        auto y = viewHeight / 2 - currentRow->getPositionY();
        content->setPositionY(std::clamp(y, minY, 0.f));
    }
}

void LayerListPopup::updateRow(CCNode* row, int layer) {
    auto menu = row->getChildByType<CCMenu>(0);
    if (!menu) return;
    auto hidden = layer_visibility::isHidden(m_editor, layer);
    auto locked = layer_visibility::isLocked(m_editor, layer);

    // Hidden layers are dimmed, locked ones get GD's orange layer number
    // The number and name button is the row's first button
    if (auto btn = menu->getChildByType<CCMenuItemSpriteExtra>(0)) {
        auto node = btn->getNormalImage();
        if (auto number = static_cast<CCLabelBMFont*>(node->getChildByID("number-label"))) {
            number->setColor(locked ? ccColor3B { 255, 150, 0 } : ccColor3B { 255, 255, 255 });
            number->setOpacity(hidden ? 110 : 255);
        }
        if (auto name = static_cast<CCLabelBMFont*>(node->getChildByID("name-label"))) {
            name->setOpacity(hidden ? 110 : 255);
        }
    }

    auto setIcon = [](CCNode* btn, char const* frame, float scale, GLubyte opacity) {
        if (!btn) return;
        auto icon = static_cast<CCMenuItemSpriteExtra*>(btn)->getNormalImage();
        icon->removeAllChildren();
        auto spr = CCSprite::createWithSpriteFrameName(frame);
        if (!spr) return;
        spr->setScale(scale);
        spr->setOpacity(opacity);
        icon->addChildAtPosition(spr, Anchor::Center);
    };

    // Crossed out eye: faint while shown, solid while hidden
    setIcon(menu->getChildByID("hide-button"), "hideBtn_001.png", .62f, hidden ? 255 : 70);

    auto lockBtn = menu->getChildByID("lock-button");
    if (lockBtn) {
        // GD cannot lock layer 0
        lockBtn->setVisible(layer_visibility::canLock(m_editor, layer));
        if (locked) {
            setIcon(lockBtn, "GJ_lock_001.png", .5f, 255);
        }
        else {
            setIcon(lockBtn, "GJ_lock_open_001.png", .5f, 110);
        }
    }
}

void LayerListPopup::onToggleHidden(CCObject* sender) {
    auto layer = sender->getTag();
    layer_visibility::setHidden(m_editor, layer, !layer_visibility::isHidden(m_editor, layer));
    if (auto row = static_cast<CCNode*>(sender)->getParent()->getParent()) {
        this->updateRow(row, layer);
    }
}

void LayerListPopup::onToggleLocked(CCObject* sender) {
    auto layer = sender->getTag();
    if (!layer_visibility::canLock(m_editor, layer)) return;
    layer_visibility::setLocked(m_editor, layer, !layer_visibility::isLocked(m_editor, layer));
    if (auto row = static_cast<CCNode*>(sender)->getParent()->getParent()) {
        this->updateRow(row, layer);
    }
    if (m_onLockChanged) m_onLockChanged();
}

void LayerListPopup::onSelectLayer(CCObject* sender) {
    auto layer = sender->getTag();
    // Close first, the callback may change the editor UI under us
    auto onSelect = std::move(m_onSelect);
    this->onClose(nullptr);
    if (onSelect) onSelect(layer);
}

LayerListPopup* LayerListPopup::create(
    LevelEditorLayer* editor, geode::Function<void(int)> onSelect,
    geode::Function<void()> onLockChanged
) {
    auto ret = new LayerListPopup();
    if (ret->init(editor, std::move(onSelect), std::move(onLockChanged))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
