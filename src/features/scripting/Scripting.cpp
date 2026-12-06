// Modified for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "Scripting.hpp"
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <utils/Editor.hpp>

using namespace geode::prelude;

namespace qjs::detail {
    template <>
    struct JsTypeToCpp<GameObject*> {
        static Result<GameObject*> from(Context ctx, Value arg) {
            if (!arg.isClass(*ctx.getRuntime().getClassID("GameObject"))) {
                return Err("Expected GameObject, got {}", arg.getTypeName());
            }
            return Ok(arg.getOpaque<GameObject>());
        }
        static Value to(Context ctx, GameObject* value) {
            if (!value) {
                return ctx.createNull();
            }
            auto ret = ctx.createObject(*ctx.getRuntime().getClassID("GameObject"));
            value->retain();
            ret.setOpaque(value);
            return ret;
        }
    };
    static_assert(IsValidJsTypeToCpp<GameObject*>);

    template <>
    struct JsTypeToCpp<CCPoint> {
        static Result<CCPoint> from(Context ctx, Value arg) {
            // Either { x, y } or [x, y]
            if (arg.isObject() && !arg.isArray()) {
                auto x = arg.getProperty("x");
                auto y = arg.getProperty("y");
                if (!x || !y || !x->isNumber() || !y->isNumber()) {
                    return Err("Expected a point like {{ x: 0, y: 0 }}");
                }
                return Ok(ccp(*x->toNumber(), *y->toNumber()));
            }
            auto parsed = parseJsType<std::tuple<float, float>>(ctx, arg);
            if (!parsed) {
                return Err("{} (in point)", parsed.unwrapErr());
            }
            return Ok(ccp(std::get<0>(*parsed), std::get<1>(*parsed)));
        }
        static Value to(Context ctx, CCPoint value) {
            auto ret = ctx.createObject();
            ret.setProperty("x", ctx.createNumber(value.x));
            ret.setProperty("y", ctx.createNumber(value.y));
            return ret;
        }
    };
    static_assert(IsValidJsTypeToCpp<CCPoint>);
}

static std::string fileNameOf(asp::fs::Path const& path) {
    auto name = path.filename();
    return name ? std::string(name->string()) : std::string();
}

static Result<std::vector<ScriptInput>> parseInputs(qjs::Value const& arg) {
    if (!arg.isObject() || arg.isArray()) {
        return Err("input() expects an object, like input({{ count: {{ type: \"int\", name: \"Count\" }} }})");
    }
    std::vector<ScriptInput> result;
    // Property names come in the order the script wrote them
    for (auto const& key : arg.getPropertyNames()) {
        auto item = arg.getProperty(key);
        if (!item || !item->isObject()) {
            return Err("Input \"{}\" must be an object", key);
        }
        ScriptInput input;
        input.key = key;
        input.type = ScriptInput::Type::String;
        auto type = item->getProperty("type");
        if (!type || !type->isString()) {
            return Err("Input \"{}\" is missing \"type\" (\"int\", \"number\" or \"string\")", key);
        }
        auto typeName = type->toString();
        if (typeName == "int") input.type = ScriptInput::Type::Int;
        else if (typeName == "number") input.type = ScriptInput::Type::Number;
        else if (typeName == "string") input.type = ScriptInput::Type::String;
        else {
            return Err("Input \"{}\" has an invalid type \"{}\" (use \"int\", \"number\" or \"string\")", key, typeName);
        }
        auto name = item->getProperty("name");
        input.name = name && name->isString() ? name->toString() : key;
        auto desc = item->getProperty("description");
        if (desc && desc->isString()) {
            input.description = desc->toString();
        }
        auto def = item->getProperty("default");
        if (def && (def->isString() || def->isNumber())) {
            input.defaultValue = def->toString();
        }
        result.push_back(std::move(input));
    }
    return Ok(std::move(result));
}

std::shared_ptr<JsScript> JsScript::create(asp::fs::Path const& path, bool userScript) {
    auto ret = std::make_shared<JsScript>();
    ret->m_path = path;
    ret->m_userScript = userScript;

    // Funny hack to prevent the log() calls here from posting events
    ret->m_queuedLogEvent = true;

    if (auto data = file::readString(path)) {
        ret->m_data = *data;
    }
    else {
        ret->log(Log::Level::Error, data.unwrapErr().toString());
        ret->m_runnable = false;
    }
    ret->m_title = fileNameOf(path);
    ret->m_author = "[Unknown]";
    ret->m_version = VersionInfo(1, 0, 0);

    std::stringstream str(ret->m_data);
    std::string line;
    while (std::getline(str, line)) {
        if (!line.starts_with("///")) {
            continue;
        }
        std::stringstream data(line);

        // Consume the slashes
        data.get();
        data.get();
        data.get();

        // Eat any number of whitespace
        while (std::isspace(data.peek())) {
            data.get();
        }

        // Require a tag
        if (data.get() != '@') {
            continue;
        }

        // Get the name of the tag
        std::string tagName = "";
        while (std::isalnum(data.peek())) {
            tagName += data.get();
        }

        switch (hash(tagName)) {
            case hash("name"): {
                std::getline(data, ret->m_title);
                string::trimIP(ret->m_title);
                if (ret->m_title.empty()) {
                    ret->log(Log::Level::Error, "Script metadata `@name` requires a value");
                    ret->m_runnable = false;
                }
            } break;

            case hash("by"): {
                std::getline(data, ret->m_author);
                string::trimIP(ret->m_author);
                if (ret->m_author.empty()) {
                    ret->log(Log::Level::Error, "Script metadata `@by` requires a value");
                    ret->m_runnable = false;
                }
            } break;

            case hash("version"): {
                std::string ver;
                std::getline(data, ver);
                string::trimIP(ver);
                if (auto parsed = VersionInfo::parse(ver)) {
                    ret->m_version = *parsed;
                }
                else {
                    ret->log(
                        Log::Level::Error,
                        "Script metadata `@version` has invalid value: {}",
                        parsed.unwrapErr()
                    );
                    ret->m_runnable = false;
                }
            } break;

            default: {
                ret->log(Log::Level::Error, "Invalid metadata tag '{}'", tagName);
                ret->m_runnable = false;
            } break;
        }
    }

    if (ret->m_runnable) {
        ret->log(Log::Level::Status, "Ready to run script");
    }

    // OK stop the hack
    ret->m_queuedLogEvent = false;

    return ret;
}

asp::fs::Path JsScript::getPath() const {
    return m_path;
}
bool JsScript::isUserScript() const {
    return m_userScript;
}
std::string JsScript::getFileName() const {
    return fileNameOf(m_path);
}
std::string JsScript::getTitle() const {
    return m_title;
}
std::string JsScript::getAuthor() const {
    return m_author;
}
VersionInfo JsScript::getVersion() const {
    return m_version;
}
std::vector<JsScript::Log> JsScript::getLastRunLogs() const {
    return m_lastRunLogs;
}
bool JsScript::canRun() const {
    return m_runnable;
}
bool JsScript::isRunning() const {
    return !m_finished;
}
JsScript::Log::Level JsScript::getLastRunSeverity() const {
    Log::Level highest = Log::Level::Status;
    for (auto const& log : m_lastRunLogs) {
        if (int(log.level) > int(highest)) {
            highest = log.level;
        }
    }
    return highest;
}

void JsScript::log(Log::Level level, std::string_view message) {
    m_lastRunLogs.push_back(Log {
        .level = level,
        .message = std::string(message),
    });
    if (!m_queuedLogEvent) {
        m_queuedLogEvent = true;
        Loader::get()->queueInMainThread([weak = weak_from_this()] {
            if (auto ptr = weak.lock()) {
                ptr->m_queuedLogEvent = false;
                JsScriptLoggedEvent(ptr).send();
            }
        });
    }
}

void JsScript::logError(std::string const& error) {
    if (m_timedOut) {
        this->log(
            Log::Level::Error,
            "Script ran for over {} seconds without a break and was stopped",
            TIME_LIMIT
        );
    }
    else {
        this->log(Log::Level::Error, error);
    }
}

void JsScript::startDeadline() {
    m_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(TIME_LIMIT);
}

void JsScript::freeRuntime() {
    // Values must go before the context, and the context before the runtime
    m_pendingInput.reset();
    m_pendingInputItems.clear();
    m_module = qjs::Module::null();
    m_ctx = qjs::Context::null();
    m_runtime = qjs::Runtime::null();
}

void JsScript::stop(bool quiet) {
    auto wasRunning = !m_finished;
    m_finished = true;
    this->freeRuntime();
    if (wasRunning && !quiet) {
        this->log(Log::Level::Warning, "Script was stopped");
    }
}

// Scripts are stopped when the editor closes, so this is only a safeguard.
// Typed functions can't throw, so without an editor they do nothing
static EditorUI* scriptEditor(qjs::Context) {
    return EditorUI::get();
}

void JsScript::setupGlobals() {
    auto gameObjectClassID = m_runtime.createClass(
        "GameObject",
        +[](qjs::Runtime, qjs::Value const& value) {
            CC_SAFE_RELEASE(value.getOpaque<GameObject>());
        }
    );
    if (!gameObjectClassID) {
        this->log(Log::Level::Error, fmt::format(
            "Unable to setup GameObject class: {}",
            gameObjectClassID.unwrapErr()
        ));
        return;
    }

    auto proto = m_ctx.createObject();
    proto.setProperty(
        "id",
        [](qjs::Context, GameObject* self) {
            return self->m_objectID;
        }
    );
    proto.setProperty(
        "x",
        [](qjs::Context, GameObject* self) {
            return self->getPositionX();
        },
        [](qjs::Context ctx, GameObject* self, float x) {
            if (auto ui = scriptEditor(ctx)) {
                ui->moveObject(self, ccp(x - self->getPositionX(), 0));
            }
            return self->getPositionX();
        }
    );
    proto.setProperty(
        "y",
        [](qjs::Context, GameObject* self) {
            return self->getPositionY();
        },
        [](qjs::Context ctx, GameObject* self, float y) {
            if (auto ui = scriptEditor(ctx)) {
                ui->moveObject(self, ccp(0, y - self->getPositionY()));
            }
            return self->getPositionY();
        }
    );
    proto.setProperty(
        "selected",
        [](qjs::Context, GameObject* self) {
            return self->m_isSelected;
        },
        [](qjs::Context ctx, GameObject* self, bool selected) {
            auto ui = scriptEditor(ctx);
            if (!ui) return false;
            if (selected) {
                auto objs = CCArray::create();
                objs->addObject(self);
                ui->selectObjects(objs, false);
            }
            else {
                ui->deselectObject(self);
            }
            ui->updateButtons();
            return self->m_isSelected;
        }
    );
    proto.setProperty(
        "rotation",
        [](qjs::Context, GameObject* self) {
            return self->getRotation();
        },
        [](qjs::Context ctx, GameObject* self, float rotation) {
            if (auto ui = scriptEditor(ctx)) {
                auto objs = CCArray::create();
                objs->addObject(self);
                ui->rotateObjects(objs, rotation - self->getRotation(), self->getPosition(), false);
            }
            return self->getRotation();
        }
    );
    proto.setProperty(
        "layer",
        [](qjs::Context, GameObject* self) {
            return static_cast<int32_t>(self->m_editorLayer);
        },
        [](qjs::Context, GameObject* self, int32_t layer) {
            self->m_editorLayer = static_cast<short>(std::clamp(layer, 0, 9999));
            return static_cast<int32_t>(self->m_editorLayer);
        }
    );
    proto.setProperty(
        "layer2",
        [](qjs::Context, GameObject* self) {
            return static_cast<int32_t>(self->m_editorLayer2);
        },
        [](qjs::Context, GameObject* self, int32_t layer) {
            self->m_editorLayer2 = static_cast<short>(std::clamp(layer, 0, 9999));
            return static_cast<int32_t>(self->m_editorLayer2);
        }
    );
    proto.setProperty(
        "groups",
        [](qjs::Context, GameObject* self) {
            std::vector<int32_t> groups;
            if (self->m_groups) {
                for (short i = 0; i < self->m_groupCount && i < 10; i += 1) {
                    groups.push_back(self->m_groups->at(i));
                }
            }
            return groups;
        }
    );
    proto.setProperty("addGroup", m_ctx.createFunction(
        "<GameObject>.addGroup",
        [](qjs::Context, GameObject* self, int32_t group) {
            // Returns false if the group can't be added
            auto lel = LevelEditorLayer::get();
            if (!lel || group < 1 || group > 9999) {
                return false;
            }
            if (self->m_groups) {
                for (short i = 0; i < self->m_groupCount && i < 10; i += 1) {
                    if (self->m_groups->at(i) == group) return true;
                }
            }
            if (self->m_groupCount >= 10) {
                return false;
            }
            // Like the Edit Group popup: the object, then the editor's group lists
            self->addToGroup(group);
            lel->addToGroup(self, group, false);
            return true;
        }
    ));
    proto.setProperty("removeGroup", m_ctx.createFunction(
        "<GameObject>.removeGroup",
        [](qjs::Context, GameObject* self, int32_t group) {
            auto lel = LevelEditorLayer::get();
            if (!lel) {
                return false;
            }
            lel->removeFromGroup(self, group);
            self->removeFromGroup(group);
            return true;
        }
    ));
    proto.setProperty("delete", m_ctx.createFunction(
        "<GameObject>.delete",
        [](qjs::Context ctx, GameObject* self) {
            if (auto ui = scriptEditor(ctx)) {
                if (self->m_isSelected) {
                    ui->deselectObject(self);
                }
                ui->deleteObject(self, false);
                ui->updateButtons();
            }
            return nullptr;
        }
    ));
    m_ctx.setClassProto(*gameObjectClassID, proto);

    auto global = m_ctx.getGlobalObject();

    global.setProperty("print", m_ctx.createFunctionBare("print", [this](qjs::Context ctx, auto, std::vector<qjs::Value> const& args) {
        std::string log = "";
        for (size_t i = 0; i < args.size(); i += 1) {
            if (i > 0) {
                log += " ";
            }
            log += args.at(i).toString();
        }
        this->log(Log::Level::Info, log);
        return ctx.createUndefined();
    }));
    global.setProperty("point", m_ctx.createFunction(
        "point",
        [](qjs::Context, qjs::Value, float x, float y) {
            return ccp(x, y);
        }
    ));
    global.setProperty("input", m_ctx.createFunctionBare(
        "input",
        [this](qjs::Context ctx, auto, std::vector<qjs::Value> const& args) {
            if (args.size() != 1) {
                return ctx.throwTypeError("input() takes one object");
            }
            if (m_pendingInput) {
                return ctx.throwError("input() is already waiting for an answer");
            }
            auto items = parseInputs(args.front());
            if (!items) {
                return ctx.throwTypeError("{}", items.unwrapErr());
            }
            auto promise = ctx.createPromise();
            auto ret = promise.value;
            m_pendingInput = std::move(promise);
            m_pendingInputItems = *items;
            showScriptInputPopup(shared_from_this(), m_title, *items);
            return ret;
        }
    ));

    auto editor = m_ctx.createObject();
    editor.setProperty("createObject", m_ctx.createFunctionBare(
        "<Editor>.createObject",
        [](qjs::Context ctx, auto, std::vector<qjs::Value> const& args) {
            auto ui = scriptEditor(ctx);
            if (!ui) return ctx.throwError("The editor is not open");
            if (args.empty() || args.size() > 3 || !args[0].isNumber()) {
                return ctx.throwTypeError("createObject(id) or createObject(id, x, y)");
            }
            auto id = *args[0].toInt32();
            auto pos = LevelEditorLayer::get()->m_objectLayer->convertToNodeSpace(
                CCDirector::get()->getWinSize() / 2
            );
            if (args.size() == 3) {
                if (!args[1].isNumber() || !args[2].isNumber()) {
                    return ctx.throwTypeError("createObject(id, x, y) needs numbers for x and y");
                }
                pos = ccp(*args[1].toNumber(), *args[2].toNumber());
            }
            else if (args.size() == 2) {
                auto parsed = qjs::detail::parseJsType<CCPoint>(ctx, args[1]);
                if (!parsed) {
                    return ctx.throwTypeError("{} (in createObject)", parsed.unwrapErr());
                }
                pos = *parsed;
            }
            auto obj = ui->createObject(id, pos);
            if (obj) {
                // GD snaps new objects to the grid, so put it where asked
                ui->moveObject(obj, pos - obj->getPosition());
            }
            return qjs::detail::JsTypeToCpp<GameObject*>::to(ctx, obj);
        }
    ));
    editor.setProperty("moveObjectsBy", m_ctx.createFunction(
        "<Editor>.moveObjectsBy",
        [](qjs::Context ctx, qjs::Value, std::vector<GameObject*> const& objs, CCPoint const& by) {
            if (auto ui = scriptEditor(ctx)) {
                for (auto obj : objs) {
                    ui->moveObject(obj, by);
                }
            }
            return nullptr;
        }
    ));
    editor.setProperty("getSelectedObjects", m_ctx.createFunction(
        "<Editor>.getSelectedObjects",
        [](qjs::Context ctx, qjs::Value) {
            auto ui = scriptEditor(ctx);
            return ui ? be::getSelectedObjects(ui) : std::vector<GameObject*>();
        }
    ));
    editor.setProperty("getAllObjects", m_ctx.createFunction(
        "<Editor>.getAllObjects",
        [](qjs::Context, qjs::Value) {
            std::vector<GameObject*> objs;
            auto lel = LevelEditorLayer::get();
            if (!lel) {
                return objs;
            }
            for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) {
                objs.push_back(obj);
            }
            return objs;
        }
    ));
    editor.setProperty("selectObjects", m_ctx.createFunction(
        "<Editor>.selectObjects",
        [](qjs::Context ctx, qjs::Value, std::vector<GameObject*> const& objs) {
            if (auto ui = scriptEditor(ctx)) {
                auto arr = CCArray::create();
                for (auto obj : objs) arr->addObject(obj);
                ui->selectObjects(arr, false);
                ui->updateButtons();
                ui->updateObjectInfoLabel();
            }
            return nullptr;
        }
    ));
    editor.setProperty("deselectAll", m_ctx.createFunction(
        "<Editor>.deselectAll",
        [](qjs::Context ctx, qjs::Value) {
            if (auto ui = scriptEditor(ctx)) {
                ui->deselectAll();
                ui->updateButtons();
                ui->updateObjectInfoLabel();
            }
            return nullptr;
        }
    ));
    editor.setProperty("getViewCenter", m_ctx.createFunction(
        "<Editor>.getViewCenter",
        [](qjs::Context ctx, qjs::Value) {
            auto lel = LevelEditorLayer::get();
            if (!lel) {
                return CCPointZero;
            }
            return lel->m_objectLayer->convertToNodeSpace(
                CCDirector::get()->getWinSize() / 2
            );
        }
    ));
    editor.setProperty("getCurrentLayer", m_ctx.createFunction(
        "<Editor>.getCurrentLayer",
        [](qjs::Context ctx, qjs::Value) {
            auto lel = LevelEditorLayer::get();
            if (!lel) {
                return -1;
            }
            return static_cast<int>(lel->m_currentLayer);
        }
    ));
    global.setProperty("editor", editor);
}

bool JsScript::run() {
    if (!this->canRun()) {
        return false;
    }

    // Make sure all previous context is destroyed. This also stops the
    // script if it was still running
    m_lastRunLogs.clear();
    m_timedOut = false;
    m_finished = true;
    this->freeRuntime();
    m_finished = false;

    // Start up new runtime
    m_runtime = qjs::Runtime::create();
    JS_SetMemoryLimit(m_runtime.getRaw(), 256 * 1024 * 1024);
    JS_SetInterruptHandler(m_runtime.getRaw(), +[](JSRuntime*, void* opaque) -> int {
        auto self = static_cast<JsScript*>(opaque);
        if (std::chrono::steady_clock::now() > self->m_deadline) {
            self->m_timedOut = true;
            return 1;
        }
        return 0;
    }, this);
    m_ctx = qjs::Context::create(m_runtime);

    this->setupGlobals();

    this->log(Log::Level::Status, "Running script");
    this->startDeadline();
    auto value = m_ctx.eval(m_data, fileNameOf(m_path));
    if (!value) {
        this->logError(value.unwrapErr());
        this->stop(true);
        return false;
    }
    m_module = *value;
    // Run what can be run right away, so short scripts finish at once
    return this->tick();
}

bool JsScript::tick() {
    if (m_finished) {
        return true;
    }
    this->startDeadline();
    auto res = m_module.tick();
    if (!res) {
        this->logError(res.unwrapErr());
        this->stop(true);
        return false;
    }
    if (res.unwrap()) {
        this->log(Log::Level::Status, "Finished running script");
        this->stop(true);
        if (auto ui = EditorUI::get()) {
            ui->updateButtons();
            ui->updateObjectInfoLabel();
        }
    }
    return true;
}

void JsScript::submitInput(std::unordered_map<std::string, std::string> const& values) {
    if (!m_pendingInput || m_finished) return;
    auto promise = std::move(*m_pendingInput);
    m_pendingInput.reset();

    auto result = m_ctx.createObject();
    for (auto const& item : m_pendingInputItems) {
        auto it = values.find(item.key);
        auto text = it != values.end() ? it->second : item.defaultValue;
        switch (item.type) {
            case ScriptInput::Type::Int: {
                result.setProperty(item.key, m_ctx.createNumber(numFromString<int>(text).unwrapOr(0)));
            } break;

            case ScriptInput::Type::Number: {
                result.setProperty(item.key, m_ctx.createNumber(numFromString<double>(text).unwrapOr(0)));
            } break;

            case ScriptInput::Type::String: {
                result.setProperty(item.key, m_ctx.createString(text));
            } break;
        }
    }
    m_pendingInputItems.clear();
    promise.resolve.call(m_ctx.createUndefined(), { std::move(result) });
    this->tick();
}

void JsScript::cancelInput() {
    if (!m_pendingInput || m_finished) return;
    m_pendingInput.reset();
    m_pendingInputItems.clear();
    this->log(Log::Level::Warning, "Input was cancelled");
    this->stop(true);
}

ScriptManager* ScriptManager::get() {
    static auto ret = ScriptManager();
    return &ret;
}

std::vector<std::shared_ptr<JsScript>> ScriptManager::getScripts() const {
    return m_scripts;
}

static std::vector<std::string> getHiddenScripts() {
    return Mod::get()->getSavedValue<std::vector<std::string>>("hidden-scripts");
}

void ScriptManager::hideScript(std::string const& fileName) {
    auto hidden = getHiddenScripts();
    if (!ranges::contains(hidden, fileName)) {
        hidden.push_back(fileName);
    }
    Mod::get()->setSavedValue("hidden-scripts", hidden);
}

bool ScriptManager::hasHiddenScripts() const {
    return !getHiddenScripts().empty();
}

void ScriptManager::restoreHiddenScripts() {
    Mod::get()->setSavedValue("hidden-scripts", std::vector<std::string>());
}

void ScriptManager::reloadScripts() {
    this->stopAll();
    m_scripts.clear();
    auto userDir = Mod::get()->getConfigDir() / "scripts";
    (void)file::createDirectoryAll(userDir);
    auto hidden = getHiddenScripts();
    std::pair<asp::fs::Path, bool> dirs[] = { { Mod::get()->getResourcesDir(), false }, { userDir, true } };
    for (auto& [dir, userScripts] : dirs) {
        if (auto files = file::readDirectory(dir)) {
            auto list = files.unwrap();
            std::sort(list.begin(), list.end(), [](auto const& a, auto const& b) {
                return fileNameOf(a) < fileNameOf(b);
            });
            for (auto& file : list) {
                if (file.extension() != "js" && file.extension() != "mjs") {
                    continue;
                }
                if (!userScripts && ranges::contains(hidden, fileNameOf(file))) {
                    continue;
                }
                m_scripts.push_back(JsScript::create(file, userScripts));
            }
        }
    }
}

bool ScriptManager::tickAll() {
    bool success = true;
    for (auto script : m_scripts) {
        if (script->isRunning()) {
            success &= script->tick();
        }
    }
    return success;
}

void ScriptManager::stopAll() {
    for (auto script : m_scripts) {
        script->stop();
    }
}

class $modify(TickEditorLayer, LevelEditorLayer) {
    $override
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelEditorLayer::init(level, p1))
            return false;

        this->schedule(schedule_selector(TickEditorLayer::onTick));

        return true;
    }

    $override
    void onExit() {
        // Scripts work on the editor, so they can't outlive it
        ScriptManager::get()->stopAll();
        LevelEditorLayer::onExit();
    }

    void onTick(float) {
        ScriptManager::get()->tickAll();
    }
};
