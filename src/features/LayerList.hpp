// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#pragma once

#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/utils/function.hpp>
#include <utils/PopupWithCorners.hpp>

using namespace geode::prelude;

// Lists the editor layers that have objects on them, with their names and
// object counts. Tapping a layer switches the editor to it. The search box
// filters by layer number or name. Each row also has buttons to hide and lock
// its layer (see LayerVisibility.hpp)
class LayerListPopup : public PopupWithCorners {
protected:
    ScrollLayer* m_scrollLayer = nullptr;
    TextInput* m_search = nullptr;
    CCLabelBMFont* m_emptyLabel = nullptr;
    geode::Function<void(int)> m_onSelect;
    geode::Function<void()> m_onLockChanged;
    LevelEditorLayer* m_editor = nullptr;
    std::map<int, int> m_counts;
    GJGameLevel* m_level = nullptr;
    int m_current = -1;

    bool init(LevelEditorLayer* editor, geode::Function<void(int)> onSelect, geode::Function<void()> onLockChanged);
    void updateList(std::string const& query);
    void updateRow(CCNode* row, int layer);
    void onSelectLayer(CCObject* sender);
    void onToggleHidden(CCObject* sender);
    void onToggleLocked(CCObject* sender);

public:
    // Number of objects on each layer that has any, sorted by layer. An
    // object with a second editor layer counts on both
    static std::map<int, int> countObjects(LevelEditorLayer* editor);
    // Whether a layer matches a search: its number starts with the query,
    // or its name contains it, ignoring case
    static bool matches(int layer, std::string const& name, std::string const& query);

    // onLockChanged runs when a layer is locked or unlocked from the popup
    static LayerListPopup* create(
        LevelEditorLayer* editor, geode::Function<void(int)> onSelect,
        geode::Function<void()> onLockChanged
    );
};
