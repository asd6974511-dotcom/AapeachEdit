// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#include <Geode/modify/SetGroupIDLayer.hpp>
#include <utils/NextFreeOffsetInput.hpp>
#include <utils/Warn.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/EffectGameObject.hpp>

using namespace geode::prelude;

struct GroupIDSource final {
    using ValueType = short;

    static constexpr short MIN_VALUE = 1;
    static constexpr short MAX_VALUE = 9999;

    static void getUsedIDs(GameObject* obj, std::unordered_set<short>& used) {
        for (short i = 0; i < obj->m_groupCount; i += 1) {
            used.insert(obj->m_groups->at(i));
        }
        for (short i = 0; i < obj->m_colorGroupCount; i += 1) {
            used.insert(obj->m_colorGroups->at(i));
        }
        for (short i = 0; i < obj->m_opacityGroupCount; i += 1) {
            used.insert(obj->m_opacityGroups->at(i));
        }
        if (auto eobj = typeinfo_cast<EffectGameObject*>(obj)) {
            used.insert(eobj->m_centerGroupID);
            used.insert(eobj->m_targetGroupID);
        }
    }
};

class $modify(MySetGroupIDLayer, SetGroupIDLayer) {
    $override
    bool init(GameObject* obj, CCArray* objs) {
        if (!SetGroupIDLayer::init(obj, objs))
            return false;
        
        auto nextFreeMenu = m_mainLayer->getChildByID("next-free-menu");
        if (nextFreeMenu) {
            if (auto nextFreeBtn = typeinfo_cast<CCMenuItemSpriteExtra*>(nextFreeMenu->getChildByID("next-free-button"))) {
                nextFreeBtn->setTarget(this, menu_selector(MySetGroupIDLayer::onCustomNextGroupID1));
            }

            auto nextFreeOffset = NextFreeOffsetInput<GroupIDSource>::create();
            nextFreeOffset->setID("next-free-offset-input"_spr);
            nextFreeMenu->addChild(nextFreeOffset);
            nextFreeMenu->updateLayout();
        }

        return true;
    }

    void onCustomNextGroupID1(CCObject*) {
        m_groupIDValue = NextFreeOffsetInput<GroupIDSource>::getNextFreeID();
        this->updateGroupIDLabel();
    }
};
