
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <utils/EditableBMLabelProxy.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/GameObject.hpp>
#include <utils/Editor.hpp>
#include <utils/NodeFinder.hpp>
#include "LayerNames.hpp"

using namespace geode::prelude;

class $modify(TypeInUI, EditorUI) {
    struct Fields {
        ListenerHandle onUIHide;
        Ref<CCMenu> extras;
        Ref<CCNode> layerMenu;
        Ref<CCMenuItemSpriteExtra> lockBtn;
        Ref<CCMenuItemSpriteExtra> nextFreeBtn;
        Ref<CCMenuItemSpriteExtra> nameBtn;
        Ref<CCLabelBMFont> nameLabel;
        int nameLayer = std::numeric_limits<int>::min();
        float appliedShift = 0.f;
        float shiftedMenuX = 0.f;
        float labelWidth = 0.f;
        bool labelWasVisible = false;
        bool uiShown = true;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;
        
        // The extra lock layer and next free layer buttons are placed on the 
        // layer row like in the original (see addLayerExtras)
        this->addLayerExtras();

        auto proxy = EditableBMLabelProxy::replace(
            m_currentLayerLabel, this, 34.f, "Z",
            [this](auto str) {
                m_editorLayer->m_currentLayer = numFromString<int>(str).unwrapOr(-1);
            },
            [this](auto) {
                this->updateLockBtn(true);
            }
        );
        m_currentLayerLabel = proxy;

        // Replace the vanilla lock overlay (it sits on top of the text) with 
        // our own lock button
        if (m_fields->lockBtn) {
            if (auto lock = this->getChildByIDRecursive("lock-layer-button")) {
                lock->removeFromParent();
            }
            // setVisible is used by GD but setOpacity is not :-)
            if (auto lockedSpr = typeinfo_cast<CCSprite*>(this->getChildByID("layer-locked-sprite"))) {
                lockedSpr->setOpacity(0);
            }
        }

        m_fields->onUIHide = UIShowEvent(this).listen([this](bool show) {
            m_fields->uiShown = show;
            m_currentLayerLabel->setVisible(show);
            this->updateLockBtn(show);
            this->syncLayerExtras(0.f);
        });
        
        return true;
    }

    void addLayerExtras() {
        auto layerMenu = be::findNode(this, { "layer-menu" }, "editor layer-menu");
        if (!layerMenu || !layerMenu->getParent()) return;

        // Like the original BetterEdit, the lock goes in front of the layer 
        // controls and the next free layer arrow goes after them, on the same 
        // row: [lock] [all] [<] [layer] [>] [next free]. They are not added to 
        // the layer menu's own layout (its row rescales its children when the 
        // label changes width), they follow the vanilla buttons instead
        auto extras = CCMenu::create();
        extras->setID("layer-extras-menu"_spr);
        extras->setPosition(CCPointZero);
        extras->setContentSize(CCSizeZero);

        auto lockSpr = CCSprite::createWithSpriteFrameName("GJ_lockGray_001.png");
        lockSpr->setScale(.75f);
        auto lockBtn = CCMenuItemSpriteExtra::create(
            lockSpr, this, menu_selector(TypeInUI::onLockLayer)
        );
        lockBtn->setID("lock-layer"_spr);
        extras->addChild(lockBtn);

        auto nextFreeSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
        nextFreeSpr->setScale(.54f);
        nextFreeSpr->setOpacity(175);
        nextFreeSpr->setFlipX(true);
        auto nextFreeBtn = CCMenuItemSpriteExtra::create(
            nextFreeSpr, this, menu_selector(TypeInUI::onNextFreeLayer)
        );
        nextFreeBtn->setID("next-free-layer-button"_spr);
        extras->addChild(nextFreeBtn);

        // Layer name, shown under the layer number. Tap it to rename the
        // layer. It is not part of the layer menu's layout either, so it
        // cannot change how the row is laid out
        auto nameLabel = CCLabelBMFont::create("", "bigFont.fnt");
        auto nameNode = CCNode::create();
        nameNode->setContentSize({ 80.f, 14.f });
        nameNode->setAnchorPoint({ .5f, .5f });
        nameNode->addChildAtPosition(nameLabel, Anchor::Center);
        auto nameBtn = CCMenuItemSpriteExtra::create(
            nameNode, this, menu_selector(TypeInUI::onRenameLayer)
        );
        nameBtn->setID("layer-name-button"_spr);
        nameBtn->m_scaleMultiplier = 1.1f;
        extras->addChild(nameBtn);

        layerMenu->getParent()->addChild(extras, layerMenu->getZOrder());

        m_fields->extras = extras;
        m_fields->layerMenu = layerMenu;
        m_fields->lockBtn = lockBtn;
        m_fields->nextFreeBtn = nextFreeBtn;
        m_fields->nameBtn = nameBtn;
        m_fields->nameLabel = nameLabel;

        this->syncLayerExtras(0.f);
        this->schedule(schedule_selector(TypeInUI::syncLayerExtras));
    }

    // Keeps the extra buttons next to the vanilla layer buttons, and shown 
    // only while the layer menu itself is shown
    void syncLayerExtras(float) {
        auto extras = m_fields->extras;
        auto layerMenu = m_fields->layerMenu;
        if (!extras || !layerMenu) return;
        extras->setVisible(m_fields->uiShown && layerMenu->isVisible());

        // The layer menu is laid out when GD shows the UI again, while the 
        // layer label is still hidden, and when the label changes width. Lay 
        // it out again whenever either changes so the arrows do not end up 
        // on top of the label
        if (auto label = m_currentLayerLabel) {
            auto visible = label->isVisible();
            auto width = label->getScaledContentSize().width;
            if (visible != m_fields->labelWasVisible || std::abs(width - m_fields->labelWidth) > .1f) {
                m_fields->labelWasVisible = visible;
                m_fields->labelWidth = width;
                layerMenu->updateLayout();
            }
        }

        auto prevBtn = layerMenu->getChildByID("prev-layer-button");
        auto nextBtn = layerMenu->getChildByID("next-layer-button");
        if (!prevBtn || !nextBtn) return;

        // Same gap as the layer menu's own row
        constexpr float gap = 7.f;
        auto nextFreeBtn = m_fields->nextFreeBtn.data();

        // The original moved the layer menu left so the next free arrow 
        // does not clip off the screen. Only move it as far as needed
        if (nextFreeBtn && layerMenu->getParent()) {
            if (layerMenu->getPositionX() != m_fields->shiftedMenuX) {
                // Something else repositioned the menu (e.g. UI scaling)
                m_fields->appliedShift = 0.f;
            }
            auto parent = layerMenu->getParent();
            auto scale = layerMenu->getScale();
            auto nextRight = nextBtn->boundingBox().getMaxX() * scale +
                (gap + nextFreeBtn->getScaledContentSize().width) * scale;
            auto rightEdge = layerMenu->boundingBox().getMinX() + nextRight;
            auto limit = parent->getContentSize().width - 6.f;
            auto overflow = rightEdge + m_fields->appliedShift - limit;
            auto needed = overflow > 0.f ? overflow : 0.f;
            if (std::abs(needed - m_fields->appliedShift) > .5f) {
                layerMenu->setPositionX(layerMenu->getPositionX() + m_fields->appliedShift - needed);
                m_fields->appliedShift = needed;
            }
            m_fields->shiftedMenuX = layerMenu->getPositionX();
        }

        extras->setScale(layerMenu->getScale());
        auto toExtras = [&](CCNode* btn, float x) {
            auto world = btn->getParent()->convertToWorldSpace(ccp(x, btn->getPositionY()));
            return extras->convertToNodeSpace(world);
        };

        if (nextFreeBtn) {
            auto pos = toExtras(nextBtn, nextBtn->boundingBox().getMaxX());
            nextFreeBtn->setPosition(pos + ccp(gap + nextFreeBtn->getScaledContentSize().width / 2, 0));
        }

        if (auto lockBtn = m_fields->lockBtn.data()) {
            CCNode* first = prevBtn;
            auto allBtn = layerMenu->getChildByID("all-layers-button");
            if (allBtn && allBtn->isVisible()) {
                first = allBtn;
            }
            auto pos = toExtras(first, first->boundingBox().getMinX());
            lockBtn->setPosition(pos - ccp(gap + lockBtn->getScaledContentSize().width / 2, 0));
        }

        this->syncLayerName(prevBtn, nextBtn);
    }

    void syncLayerName(CCNode* prevBtn, CCNode* nextBtn) {
        auto nameBtn = m_fields->nameBtn.data();
        auto nameLabel = m_fields->nameLabel.data();
        auto label = m_currentLayerLabel;
        if (!nameBtn || !nameLabel || !label) return;

        auto layer = m_editorLayer->m_currentLayer;
        nameBtn->setVisible(layer >= 0 && label->isVisible());
        if (!nameBtn->isVisible()) return;

        auto nameNode = nameBtn->getNormalImage();
        if (layer != m_fields->nameLayer) {
            m_fields->nameLayer = layer;
            auto name = layer_names::get(m_editorLayer->m_level, layer);
            nameLabel->setString(name.empty() ? "Name" : name.c_str());
            nameLabel->setOpacity(name.empty() ? 70 : 255);
            // As wide as the arrows reach, so the name stays on the row
            auto width = nextBtn->boundingBox().getMaxX() - prevBtn->boundingBox().getMinX();
            nameLabel->limitLabelWidth(width, .35f, .1f);
            nameNode->setContentSize({ width, 14.f });
            nameLabel->setPosition(ccp(width / 2, 7.f));
            nameBtn->setContentSize(nameNode->getContentSize());
            nameNode->setPosition(ccp(width / 2, 7.f));
        }
        nameLabel->setColor(label->getColor());

        // Centered under the layer number, just below the arrows
        auto extras = m_fields->extras.data();
        auto layerMenu = label->getParent();
        auto bottom = std::min(prevBtn->boundingBox().getMinY(), nextBtn->boundingBox().getMinY());
        auto world = layerMenu->convertToWorldSpace(ccp(label->getPositionX(), bottom));
        auto scale = extras->getScale();
        auto halfHeight = nameBtn->getContentSize().height / 2 * scale;
        // Keep it off the bottom toolbar, so its buttons still get the taps
        auto toolbarTop = this->convertToWorldSpace(ccp(0, m_toolbarHeight)).y;
        world.y = std::max(world.y - 2.f * scale - halfHeight, toolbarTop + 1.f + halfHeight);
        nameBtn->setPosition(extras->convertToNodeSpace(world));
    }

    void refreshLayerName() {
        m_fields->nameLayer = std::numeric_limits<int>::min();
        if (auto layerMenu = m_fields->layerMenu.data()) {
            auto prevBtn = layerMenu->getChildByID("prev-layer-button");
            auto nextBtn = layerMenu->getChildByID("next-layer-button");
            if (prevBtn && nextBtn) this->syncLayerName(prevBtn, nextBtn);
        }
    }

    void onRenameLayer(CCObject*) {
        auto layer = m_editorLayer->m_currentLayer;
        if (layer < 0) return;
        if (auto popup = LayerNamePopup::create(m_editorLayer->m_level, layer, [ui = WeakRef<EditorUI>(this)] {
            if (auto self = ui.lock()) {
                static_cast<TypeInUI*>(self.data())->refreshLayerName();
            }
        })) {
            popup->show();
        }
    }

    void updateLockBtn(bool show) {
        auto onAll = m_editorLayer->m_currentLayer == -1;
        auto layerLocked = !onAll && m_editorLayer->isLayerLocked(m_editorLayer->m_currentLayer);
        if (m_currentLayerLabel) {
            m_currentLayerLabel->setColor(layerLocked ? ccc3(255, 150, 0) : ccc3(255, 255, 255));
        }

        auto lockBtn = m_fields->lockBtn;
        if (!lockBtn) return;
        const char* sprite = "GJ_lock_open_001.png";
        
        if (onAll) {
            sprite = "GJ_lockGray_001.png";
        }
        else if (layerLocked) {
            sprite = "GJ_lock_001.png";
        }

        auto spr = CCSprite::createWithSpriteFrameName(sprite);
        spr->setScale((layerLocked || onAll) ? .68f : .7f);
        spr->setPosition(lockBtn->getNormalImage()->getPosition());
        if (m_editorLayer->m_currentLayer == -1) {
            spr->setOpacity(120);
        }
        lockBtn->setNormalImage(spr);
        spr->setAnchorPoint((layerLocked || onAll) ? ccp(.47f, .48f) : ccp(.5f, .2f));

        lockBtn->setVisible(show && m_editorLayer->m_layerLockingEnabled && !onAll);
        m_currentLayerLabel->setColor(layerLocked ? ccc3(255, 150, 0) : ccc3(255, 255, 255));
    }

    void onNextFreeLayer(CCObject*) {
        std::set<short> usedLayers;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            usedLayers.insert(obj->m_editorLayer);
            usedLayers.insert(obj->m_editorLayer2);
        }

        short nextFree  ;
        for (nextFree = 0; nextFree < std::numeric_limits<short>::max(); nextFree += 1) {
            if (!usedLayers.contains(nextFree)) {
                break;
            }
        }
        m_editorLayer->m_currentLayer = nextFree;
        m_currentLayerLabel->setString(fmt::format("{}", nextFree).c_str());

        if (auto btn = this->querySelector("all-layers-button")) {
            btn->setVisible(true);
        }
        this->updateLockBtn(true);
    }

    $override
    void onLockLayer(CCObject* sender) {
        EditorUI::onLockLayer(sender);
        this->updateLockBtn(true);
    }
};
