// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/utils/function.hpp>

using namespace geode::prelude;

// Names for editor layers (Z layers), stored per level in the mod's saved
// values under the level's Level ID API editor ID
namespace layer_names {
    constexpr size_t MAX_LENGTH = 24;

    std::string get(GJGameLevel* level, int layer);
    void set(GJGameLevel* level, int layer, std::string const& name);
}

class LayerNamePopup : public Popup {
protected:
    Ref<GJGameLevel> m_level;
    int m_layer = 0;
    TextInput* m_input = nullptr;
    geode::Function<void()> m_onChanged;

    bool init(GJGameLevel* level, int layer, geode::Function<void()> onChanged);
    void save(std::string const& name);
    void onSave(CCObject*);
    void onClear(CCObject*);

public:
    static LayerNamePopup* create(GJGameLevel* level, int layer, geode::Function<void()> onChanged);
};
