// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "LayerList.hpp"
#include "LayerNames.hpp"
#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/utils/string.hpp>

static constexpr float ROW_WIDTH = 260.f;
static constexpr float ROW_HEIGHT = 30.f;
static constexpr float LIST_HEIGHT = 160.f;
static constexpr float LIST_Y = -22.f;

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

bool LayerListPopup::init(LevelEditorLayer* editor, geode::Function<void(int)> onSelect) {
    if (!PopupWithCorners::init(320.f, 270.f))
        return false;

    m_onSelect = std::move(onSelect);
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

        auto node = CCNode::create();
        node->setContentSize({ ROW_WIDTH, ROW_HEIGHT });
        node->setAnchorPoint({ .5f, .5f });

        auto isCurrent = layer == m_current;
        auto rowBg = CCScale9Sprite::create("square02c_001.png");
        rowBg->setColor(isCurrent ? ccColor3B { 60, 170, 60 } : ccColor3B { 25, 25, 25 });
        rowBg->setOpacity(isCurrent ? 200 : 90);
        rowBg->setScale(.5f);
        rowBg->setContentSize(node->getContentSize() / rowBg->getScale());
        node->addChildAtPosition(rowBg, Anchor::Center);

        auto number = CCLabelBMFont::create(fmt::format("{}", layer).c_str(), "bigFont.fnt");
        number->limitLabelWidth(40.f, .55f, .1f);
        node->addChildAtPosition(number, Anchor::Left, ccp(25, 0));

        if (!name.empty()) {
            auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
            nameLabel->setAnchorPoint({ 0, .5f });
            nameLabel->limitLabelWidth(130.f, .45f, .1f);
            node->addChildAtPosition(nameLabel, Anchor::Left, ccp(52, 0));
        }

        auto countLabel = CCLabelBMFont::create(
            fmt::format("{} {}", count, count == 1 ? "obj" : "objs").c_str(), "goldFont.fnt"
        );
        countLabel->setAnchorPoint({ 1, .5f });
        countLabel->limitLabelWidth(70.f, .5f, .1f);
        node->addChildAtPosition(countLabel, Anchor::Right, ccp(-8, 0));

        auto btn = CCMenuItemSpriteExtra::create(
            node, this, menu_selector(LayerListPopup::onSelectLayer)
        );
        btn->setTag(layer);
        btn->setID(fmt::format("layer-row-{}", layer));
        btn->m_scaleMultiplier = 1.03f;

        auto menu = CCMenu::create();
        menu->setContentSize(node->getContentSize());
        menu->ignoreAnchorPointForPosition(false);
        menu->addChildAtPosition(btn, Anchor::Center);
        content->addChild(menu);
        if (isCurrent) currentRow = menu;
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

void LayerListPopup::onSelectLayer(CCObject* sender) {
    auto layer = sender->getTag();
    // Close first, the callback may change the editor UI under us
    auto onSelect = std::move(m_onSelect);
    this->onClose(nullptr);
    if (onSelect) onSelect(layer);
}

LayerListPopup* LayerListPopup::create(LevelEditorLayer* editor, geode::Function<void(int)> onSelect) {
    auto ret = new LayerListPopup();
    if (ret->init(editor, std::move(onSelect))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
