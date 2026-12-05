// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "LayerNames.hpp"
#include <Geode/loader/Mod.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
// Header path of Level ID API differs between versions / CLI layouts, so try all known ones
#if __has_include(<cvolton.level-id-api/include/EditorIDs.hpp>)
    #include <cvolton.level-id-api/include/EditorIDs.hpp>
#elif __has_include(<cvolton.level-id-api/EditorIDs.hpp>)
    #include <cvolton.level-id-api/EditorIDs.hpp>
#elif __has_include(<cvolton.level-id-api/api/EditorIDs.hpp>)
    #include <cvolton.level-id-api/api/EditorIDs.hpp>
#elif __has_include(<EditorIDs.hpp>)
    #include <EditorIDs.hpp>
#else
    #error "EditorIDs.hpp not found: check build/geode-deps/cvolton.level-id-api in the CI log"
#endif

static constexpr auto SAVE_KEY = "layer-names";

static std::string levelKey(GJGameLevel* level, bool assign) {
    if (!level) return "";
    auto id = EditorIDs::getID(level, assign);
    if (id <= 0) return "";
    return std::to_string(id);
}

static std::string trim(std::string const& str) {
    auto start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

std::string layer_names::get(GJGameLevel* level, int layer) {
    if (layer < 0) return "";
    auto key = levelKey(level, false);
    if (key.empty()) return "";
    auto names = Mod::get()->getSavedValue<matjson::Value>(SAVE_KEY);
    if (!names.isObject() || !names.contains(key)) return "";
    auto const& level_names = names[key];
    auto layerKey = std::to_string(layer);
    if (!level_names.isObject() || !level_names.contains(layerKey)) return "";
    return level_names[layerKey].asString().unwrapOr("");
}

void layer_names::set(GJGameLevel* level, int layer, std::string const& rawName) {
    if (layer < 0) return;
    auto key = levelKey(level, true);
    if (key.empty()) return;
    auto name = trim(rawName);
    if (name.size() > MAX_LENGTH) name = name.substr(0, MAX_LENGTH);

    auto names = Mod::get()->getSavedValue<matjson::Value>(SAVE_KEY);
    if (!names.isObject()) names = matjson::makeObject({});
    auto levelNames = names.contains(key) ? names[key] : matjson::makeObject({});
    if (!levelNames.isObject()) levelNames = matjson::makeObject({});

    auto layerKey = std::to_string(layer);
    if (name.empty()) {
        levelNames.erase(layerKey);
    }
    else {
        levelNames.set(layerKey, name);
    }
    if (levelNames.size() == 0) {
        names.erase(key);
    }
    else {
        names.set(key, levelNames);
    }
    Mod::get()->setSavedValue(SAVE_KEY, names);
    // Write it out now so the name is not lost if the game is killed
    // (common on Android) instead of being closed
    (void)Mod::get()->saveData();
}

bool LayerNamePopup::init(GJGameLevel* level, int layer, geode::Function<void()> onChanged) {
    if (!Popup::init(260.f, 150.f))
        return false;

    m_level = level;
    m_layer = layer;
    m_onChanged = std::move(onChanged);

    this->setTitle(fmt::format("Layer {} Name", layer));

    m_input = TextInput::create(200.f, "Layer name");
    m_input->setCommonFilter(CommonFilter::Any);
    m_input->setMaxCharCount(layer_names::MAX_LENGTH);
    m_input->setString(layer_names::get(level, layer));
    m_mainLayer->addChildAtPosition(m_input, Anchor::Center, ccp(0, 5));

    auto clearSpr = ButtonSprite::create("Clear", "goldFont.fnt", "GJ_button_06.png", .8f);
    clearSpr->setScale(.8f);
    auto clearBtn = CCMenuItemSpriteExtra::create(
        clearSpr, this, menu_selector(LayerNamePopup::onClear)
    );
    clearBtn->setID("clear-button");
    m_buttonMenu->addChildAtPosition(clearBtn, Anchor::Bottom, ccp(-45, 25));

    auto saveSpr = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", .8f);
    saveSpr->setScale(.8f);
    auto saveBtn = CCMenuItemSpriteExtra::create(
        saveSpr, this, menu_selector(LayerNamePopup::onSave)
    );
    saveBtn->setID("save-button");
    m_buttonMenu->addChildAtPosition(saveBtn, Anchor::Bottom, ccp(45, 25));

    return true;
}

void LayerNamePopup::save(std::string const& name) {
    layer_names::set(m_level, m_layer, name);
    if (m_onChanged) m_onChanged();
    this->onClose(nullptr);
}

void LayerNamePopup::onSave(CCObject*) {
    this->save(m_input->getString());
}

void LayerNamePopup::onClear(CCObject*) {
    this->save("");
}

LayerNamePopup* LayerNamePopup::create(GJGameLevel* level, int layer, geode::Function<void()> onChanged) {
    auto ret = new LayerNamePopup();
    if (ret->init(level, layer, std::move(onChanged))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
