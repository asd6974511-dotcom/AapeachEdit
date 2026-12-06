// Modified for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "ScriptingUI.hpp"
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextArea.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/ColorProvider.hpp>
#include <asp/fs/fs.hpp>
#include <utils/Editor.hpp>

using namespace geode::prelude;

$execute {
    ColorProvider::get()->define("script-log-error"_spr,   ccc4(245, 60,  35,  60));
    ColorProvider::get()->define("script-log-warning"_spr, ccc4(245, 207, 35,  90));
    ColorProvider::get()->define("script-log-info"_spr,    ccc4(255, 255, 255, 30));
    ColorProvider::get()->define("script-log-status"_spr,  ccc4(131, 107, 235, 60));
}

class RunScriptPopup;

bool ScriptNode::init(RunScriptPopup* popup, std::shared_ptr<JsScript> script, float width) {
    if (!CCNode::init())
        return false;
    
    m_popup = popup;
    m_script = script;
    this->setContentSize(ccp(width, 35));

    m_bg = CCScale9Sprite::create("square02b_small.png");
    m_bg->setContentSize(m_obContentSize - ccp(3, 3));
    this->addChildAtPosition(m_bg, Anchor::Center);

    auto title = CCLabelBMFont::create("", "bigFont.fnt");
    this->addChildAtPosition(title, Anchor::Left, ccp(5, 7), ccp(0, .5f));

    auto creator = CCLabelBMFont::create("", "goldFont.fnt");
    this->addChildAtPosition(creator, Anchor::Left, ccp(5, -7), ccp(0, .5f));

    auto menu = CCMenu::create();

    m_runSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
    m_runSpr->setScale(.2f);
    m_runBtn = CCMenuItemSpriteExtra::create(m_runSpr, this, menu_selector(ScriptNode::onRun));
    menu->addChild(m_runBtn);

    auto logsSprOff = CircleButtonSprite::createWithSpriteFrameName(
        "eye-on.png"_spr, 1.f, CircleBaseColor::Green
    );
    logsSprOff->setScale(.35f);

    auto logsSprOn = CircleButtonSprite::createWithSpriteFrameName(
        "eye-on.png"_spr, 1.f, CircleBaseColor::Cyan
    );
    logsSprOn->setScale(.35f);

    m_logsToggle = CCMenuItemToggler::create(
        logsSprOff, logsSprOn, this, menu_selector(ScriptNode::onLogs)
    );
    m_logsToggle->m_notClickable = true;
    menu->addChild(m_logsToggle);

    auto deleteSpr = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
    deleteSpr->setScale(.5f);
    auto deleteBtn = CCMenuItemSpriteExtra::create(deleteSpr, this, menu_selector(ScriptNode::onDelete));
    deleteBtn->setID("delete-button");
    menu->addChild(deleteBtn);

    menu->setLayout(RowLayout::create()->setAxisReverse(true)->setAxisAlignment(AxisAlignment::End));
    this->addChildAtPosition(menu, Anchor::Right, ccp(-10, 0), ccp(1, .5f));

    m_logsLabel = CCLabelBMFont::create("0 Logs", "chatFont.fnt");
    m_logsLabel->setScale(.25f);
    m_logsLabel->setColor(ccBLACK);
    this->addChildAtPosition(m_logsLabel, Anchor::Bottom, ccp(0, 5));

    title->setString(m_script->getTitle().c_str());
    // The labels stop before the buttons, however many there are, so a long
    // name shrinks instead of going under them
    float buttonsWidth = 0;
    for (auto button : CCArrayExt<CCNode*>(menu->getChildren())) {
        buttonsWidth += button->getScaledContentWidth() + 5;
    }
    auto labelWidth = width - 5 - 10 - buttonsWidth - 8;
    title->limitLabelWidth(labelWidth, .4f, .1f);

    creator->setString(m_script->getAuthor().c_str());
    creator->limitLabelWidth(labelWidth, .4f, .1f);

    m_selectionSprite = CCScale9Sprite::create("GJ_square07.png");
    m_selectionSprite->setContentSize(m_obContentSize / .7f - ccp(1, 1));
    m_selectionSprite->setColor(ccc3(0, 255, 255));
    m_selectionSprite->setScale(.7f);
    this->addChildAtPosition(m_selectionSprite, Anchor::Center, ccp(0, 0));

    m_logListener = JsScriptLoggedEvent(m_script).listen([this]() {
        this->updateState();
    });

    this->updateState();

    return true;
}

void ScriptNode::onRun(CCObject*) {
    m_popup->view(m_script);
    m_script->run();
}
void ScriptNode::onLogs(CCObject*) {
    m_popup->view(m_script);
}
void ScriptNode::onDelete(CCObject*) {
    auto script = m_script;
    Ref<RunScriptPopup> popup = m_popup;
    auto message = script->isUserScript() ?
        fmt::format(
            "Delete <cy>{}</c>?\nThe file is removed from the scripts folder. <cr>This can't be undone.</c>",
            script->getTitle()
        ) :
        fmt::format(
            "Remove <cy>{}</c>?\nIt comes with AapeachEdit, so it can be brought back with the <cg>Restore</c> button.",
            script->getTitle()
        );
    auto alert = createQuickPopup(
        "Delete Script",
        message,
        "Cancel", "Delete",
        [script, popup](FLAlertLayer*, bool btn2) {
            if (!btn2) return;
            script->stop(true);
            if (!script->isUserScript()) {
                ScriptManager::get()->hideScript(script->getFileName());
                popup->onScriptDeleted();
                Notification::create("Removed script", NotificationIcon::Success)->show();
                return;
            }
            auto res = asp::fs::removeFile(script->getPath());
            if (res.isErr()) {
                std::string error = res.unwrapErr();
                Notification::create(fmt::format("Could not delete script: {}", error), NotificationIcon::Error)->show();
                return;
            }
            popup->onScriptDeleted();
            Notification::create("Deleted script", NotificationIcon::Success)->show();
        }
    );
    alert->setID("delete-script-popup"_spr);
}

ScriptNode* ScriptNode::create(RunScriptPopup* popup, std::shared_ptr<JsScript> script, float width) {
    auto ret = new ScriptNode();
    if (ret && ret->init(popup, script, width)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

void ScriptNode::updateState() {
    bool selected = m_popup->s_selected.lock() == m_script;

    bool canRun = m_script->canRun();
    m_runSpr->setColor(canRun ? ccWHITE : ccGRAY);
    m_runSpr->setOpacity(canRun ? 255 : 155);
    m_runBtn->setEnabled(canRun);

    m_selectionSprite->setVisible(selected);

    ccColor4B color;
    switch (m_script->getLastRunSeverity()) {
        case JsScript::Log::Level::Warning: {
            color = "script-log-warning"_cc4b;
        } break;

        case JsScript::Log::Level::Error: {
            color = "script-log-error"_cc4b;
        } break;

        default: {
            color = to4B(ccBLACK, 90);
        } break;
    }
    m_bg->setColor(to3B(color));
    m_bg->setOpacity(color.a);

    m_logsToggle->toggle(selected);
    m_logsLabel->setString(fmt::format("{} Logs", m_script->getLastRunLogs().size()).c_str());
}

std::weak_ptr<JsScript> RunScriptPopup::s_selected = std::weak_ptr<JsScript>();

bool RunScriptPopup::init() {
    if (!Popup::init(380, 280))
        return false;

    m_noElasticity = true;
    this->setTitle("Run Script");

    m_list = ScrollLayer::create(ccp(175, 205));

    auto listBG = CCScale9Sprite::create("square02b_small.png");
    listBG->setContentSize(m_list->getContentSize() + ccp(5, 5));
    listBG->setColor(ccBLACK);
    listBG->setOpacity(150);
    m_mainLayer->addChildAtPosition(listBG, Anchor::Left, ccp(m_list->getContentWidth() / 2 + 10, 0));

    m_list->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAutoGrowAxis(m_list->getContentHeight())
            ->setAxisAlignment(AxisAlignment::End)
            ->setAxisReverse(true)
            ->setGap(2.5f)
    );
    // ScrollLayer is anchored at its center, so it goes where its background is
    m_mainLayer->addChildAtPosition(m_list, Anchor::Left, ccp(m_list->getContentWidth() / 2 + 10, 0));

    m_logsList = ScrollLayer::create(ccp(170, 200));

    auto logsBG = CCScale9Sprite::create("square02b_small.png");
    logsBG->setContentSize(m_logsList->getContentSize() + ccp(10, 10));
    logsBG->setColor(ccBLACK);
    logsBG->setOpacity(150);
    m_mainLayer->addChildAtPosition(logsBG, Anchor::Right, ccp(-m_logsList->getContentWidth() / 2 - 10, 0));

    m_logsList->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAutoGrowAxis(m_logsList->getContentHeight())
            ->setAxisAlignment(AxisAlignment::End)
            ->setAxisReverse(true)
    );
    m_mainLayer->addChildAtPosition(
        m_logsList, Anchor::Right, ccp(-m_logsList->getContentWidth() / 2 - 10, 0)
    );

    auto reloadSpr = CCSprite::createWithSpriteFrameName("GJ_replayBtn_001.png");
    reloadSpr->setScale(.35f);
    auto reloadBtn = CCMenuItemSpriteExtra::create(
        reloadSpr, this, menu_selector(RunScriptPopup::onReload)
    );
    reloadBtn->setID("reload-button");
    m_buttonMenu->addChildAtPosition(reloadBtn, Anchor::BottomLeft, ccp(20, 20));

    // Where to put your own scripts
    auto folderSpr = CCSprite::createWithSpriteFrameName("gj_folderBtn_001.png");
    folderSpr->setScale(.55f);
    auto folderBtn = CCMenuItemSpriteExtra::create(
        folderSpr, this, menu_selector(RunScriptPopup::onFolder)
    );
    folderBtn->setID("folder-button");
    m_buttonMenu->addChildAtPosition(folderBtn, Anchor::BottomLeft, ccp(48, 20));

    // Brings back bundled scripts that were removed from the list
    auto restoreSpr = ButtonSprite::create("Restore", "goldFont.fnt", "GJ_button_04.png", .8f);
    restoreSpr->setScale(.5f);
    m_restoreBtn = CCMenuItemSpriteExtra::create(
        restoreSpr, this, menu_selector(RunScriptPopup::onRestore)
    );
    m_restoreBtn->setID("restore-button");
    m_buttonMenu->addChildAtPosition(m_restoreBtn, Anchor::BottomLeft, ccp(68 + restoreSpr->getScaledContentWidth() / 2, 20));

    // On first boot try reloading scripts fully
    static bool LOADED_SCRIPTS = false;
    if (!LOADED_SCRIPTS) {
        LOADED_SCRIPTS = true;
        this->runAction(CallFuncExt::create([this] {
            this->onReload(nullptr);
        }));
    }
    // Otherwise just setup the list
    else {
        this->reloadList();
    }

    return true;
}

void RunScriptPopup::reloadList() {
    m_restoreBtn->setVisible(ScriptManager::get()->hasHiddenScripts());
    m_list->m_contentLayer->removeAllChildren();
    auto scripts = ScriptManager::get()->getScripts();
    for (auto script : scripts) {
        m_list->m_contentLayer->addChild(ScriptNode::create(this, script, m_list->getContentWidth()));
    }
    if (auto selected = s_selected.lock()) {
        this->view(selected);
    }
    else if (scripts.size()) {
        this->view(scripts.front());
    }
    m_list->m_contentLayer->updateLayout();
}
void RunScriptPopup::updateLogs() {
    m_logsList->m_contentLayer->removeAllChildren();
    auto selected = s_selected.lock();
    if (!selected) {
        auto label = CCLabelBMFont::create("Select a script to run", "bigFont.fnt");
        label->setLayoutOptions(AxisLayoutOptions::create()->setScaleLimits(.1f, .5f));
        m_logsList->m_contentLayer->addChild(label);
    }
    else for (auto& log : selected->getLastRunLogs()) {
        auto bg = CCScale9Sprite::create("square02b_small.png");
        bg->setContentWidth(m_logsList->getContentWidth() - 5);

        auto label = SimpleTextArea::create(log.message, "chatFont.fnt", .5f);
        label->setWidth(bg->getContentWidth() - 10);
        label->setAlignment(kCCTextAlignmentLeft);
        label->setAnchorPoint({ 0, .5f });
        bg->setContentHeight(label->getContentHeight() + 10);
        bg->addChildAtPosition(label, Anchor::Left, ccp(5, 0));
        
        ccColor4B color;
        switch (log.level) {
            case JsScript::Log::Level::Status: {
                color = "script-log-status"_cc4b;
            } break;

            case JsScript::Log::Level::Info: {
                color = "script-log-info"_cc4b;
            } break;

            case JsScript::Log::Level::Warning: {
                color = "script-log-warning"_cc4b;
            } break;

            case JsScript::Log::Level::Error: {
                color = "script-log-error"_cc4b;
            } break;
        }
        bg->setColor(to3B(color));
        bg->setOpacity(color.a);
        m_logsList->m_contentLayer->addChild(bg);
    }
    m_logsList->m_contentLayer->updateLayout();
}

void RunScriptPopup::onFolder(CCObject*) {
    auto dir = Mod::get()->getConfigDir() / "scripts";
    (void)file::createDirectoryAll(dir);
    if (!file::openFolder(dir)) {
        FLAlertLayer::create(
            "Scripts Folder",
            fmt::format("Put your own <cj>.js</c> scripts in:\n<cy>{}</c>", dir.string()),
            "OK"
        )->show();
    }
}

void RunScriptPopup::onScriptDeleted() {
    s_selected.reset();
    ScriptManager::get()->reloadScripts();
    this->reloadList();
}

void RunScriptPopup::onRestore(CCObject*) {
    ScriptManager::get()->restoreHiddenScripts();
    this->onScriptDeleted();
    Notification::create("Restored built-in scripts", NotificationIcon::Success)->show();
}

void RunScriptPopup::onReload(CCObject* sender) {
    s_selected.reset();
    ScriptManager::get()->reloadScripts();
    this->reloadList();
    if (sender) {
        Notification::create("Reloaded scripts", NotificationIcon::Success)->show();
    }
}

RunScriptPopup* RunScriptPopup::create() {
    auto ret = new RunScriptPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

void RunScriptPopup::view(std::shared_ptr<JsScript> script) {
    s_selected = script;
    this->updateLogs();
    m_logListener = JsScriptLoggedEvent(script).listen([this] {
        this->updateLogs();
    });
    for (auto node : CCArrayExt<ScriptNode*>(m_list->m_contentLayer->getChildren())) {
        node->updateState();
    }
}

class $modify(ScriptingUI, EditorUI) {
    struct Fields final {
        ListenerHandle onUIHide;
    };

    $override
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel))
            return false;

        if (!Mod::get()->getSettingValue<bool>("run-script-button")) {
            return true;
        }

        if (auto menu = this->querySelector("editor-buttons-menu")) {
            auto spr = EditorButtonSprite::createWithSpriteFrameName("script.png"_spr, .85f, EditorBaseColor::LightBlue);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ScriptingUI::onScripts));
            btn->setID("run-script-button"_spr);
            btn->setContentSize(ccp(40, 40));
            menu->addChild(btn);
            menu->updateLayout();

            m_fields->onUIHide = UIShowEvent(this).listen([btn](bool show) {
                btn->setVisible(show);
            });
        }
        
        return true;
    }

    void onScripts(CCObject*) {
        RunScriptPopup::create()->show();
    }
};

// The popup for a script's input() call
class ScriptInputPopup : public Popup {
protected:
    std::weak_ptr<JsScript> m_script;
    std::vector<ScriptInput> m_items;
    std::vector<TextInput*> m_inputs;
    bool m_answered = false;

    bool init(std::shared_ptr<JsScript> script, std::string const& title, std::vector<ScriptInput> const& items) {
        constexpr float ROW_HEIGHT = 42.f;
        auto height = 85.f + ROW_HEIGHT * items.size();
        if (!Popup::init(300, std::min(height, 300.f)))
            return false;

        m_script = script;
        m_items = items;
        this->setTitle(title);

        auto rows = CCNode::create();
        rows->setContentSize(ccp(270, ROW_HEIGHT * items.size()));
        rows->setID("inputs");
        float y = rows->getContentHeight();
        for (auto const& item : items) {
            y -= ROW_HEIGHT;
            auto row = CCNode::create();
            row->setContentSize(ccp(270, ROW_HEIGHT));
            row->setID(fmt::format("input-{}", item.key));

            auto name = CCLabelBMFont::create(item.name.c_str(), "bigFont.fnt");
            name->setAnchorPoint(ccp(0, .5f));
            name->limitLabelWidth(140, .45f, .1f);
            row->addChildAtPosition(name, Anchor::Left, ccp(0, item.description ? 7 : 0));

            if (item.description) {
                auto desc = CCLabelBMFont::create(item.description->c_str(), "chatFont.fnt");
                desc->setAnchorPoint(ccp(0, .5f));
                desc->limitLabelWidth(140, .5f, .1f);
                desc->setColor(ccc3(200, 200, 200));
                row->addChildAtPosition(desc, Anchor::Left, ccp(0, -9));
            }

            auto input = TextInput::create(115, item.type == ScriptInput::Type::String ? "Text" : "Num");
            switch (item.type) {
                case ScriptInput::Type::Int: input->setCommonFilter(CommonFilter::Int); break;
                case ScriptInput::Type::Number: input->setCommonFilter(CommonFilter::Float); break;
                case ScriptInput::Type::String: input->setCommonFilter(CommonFilter::Any); break;
            }
            input->setString(item.defaultValue);
            row->addChildAtPosition(input, Anchor::Right, ccp(-57.5f, 0));
            m_inputs.push_back(input);

            rows->addChildAtPosition(row, Anchor::BottomLeft, ccp(0, y), ccp(0, 0));
        }
        rows->setAnchorPoint(ccp(.5f, .5f));
        auto scale = std::min(1.f, (m_mainLayer->getContentHeight() - 85.f) / std::max(rows->getContentHeight(), 1.f));
        rows->setScale(scale);
        m_mainLayer->addChildAtPosition(rows, Anchor::Center, ccp(0, 2));

        auto okSpr = ButtonSprite::create("Run", "goldFont.fnt", "GJ_button_01.png", .8f);
        okSpr->setScale(.8f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(ScriptInputPopup::onOK));
        okBtn->setID("run-button");
        m_buttonMenu->addChildAtPosition(okBtn, Anchor::Bottom, ccp(0, 22));

        return true;
    }

    void onOK(CCObject*) {
        std::unordered_map<std::string, std::string> values;
        for (size_t i = 0; i < m_items.size(); i += 1) {
            auto const& item = m_items[i];
            auto text = m_inputs[i]->getString();
            bool valid = true;
            switch (item.type) {
                case ScriptInput::Type::Int: valid = numFromString<int>(text).isOk(); break;
                case ScriptInput::Type::Number: valid = numFromString<double>(text).isOk(); break;
                case ScriptInput::Type::String: break;
            }
            if (!valid) {
                Notification::create(fmt::format("\"{}\" needs a number", item.name), NotificationIcon::Error)->show();
                return;
            }
            values[item.key] = text;
        }
        m_answered = true;
        auto script = m_script.lock();
        this->onClose(nullptr);
        if (script) {
            script->submitInput(values);
        }
    }

    void onClose(CCObject* sender) override {
        if (!m_answered) {
            m_answered = true;
            if (auto script = m_script.lock()) {
                script->cancelInput();
            }
        }
        Popup::onClose(sender);
    }

public:
    static ScriptInputPopup* create(std::shared_ptr<JsScript> script, std::string const& title, std::vector<ScriptInput> const& items) {
        auto ret = new ScriptInputPopup();
        if (ret->init(script, title, items)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

void showScriptInputPopup(std::shared_ptr<JsScript> script, std::string const& title, std::vector<ScriptInput> const& items) {
    if (auto popup = ScriptInputPopup::create(script, title, items)) {
        popup->setID("script-input-popup"_spr);
        popup->show();
    }
}
