// Modified for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#pragma once

#include <asp/fs/Path.hpp>
#include <chrono>
#include <Geode/binding/GameObject.hpp>
#include <Geode/utils/VersionInfo.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/loader/Event.hpp>
#include "QJS.hpp"

using namespace geode::prelude;

// One value asked for by a script's input() call
struct ScriptInput final {
    enum class Type {
        Int,
        Number,
        String,
    };

    // The key of the value in the object input() gives back
    std::string key;
    Type type;
    std::string name;
    std::optional<std::string> description;
    std::string defaultValue;
};

class JsScript final : public std::enable_shared_from_this<JsScript> {
public:
    struct Log final {
        enum class Level {
            Status,
            Info,
            Warning,
            Error,
        };
        Level level;
        std::string message;
    };

private:
    asp::fs::Path m_path;
    std::string m_data;
    std::string m_title;
    std::string m_author;
    VersionInfo m_version;
    std::vector<Log> m_lastRunLogs;
    bool m_queuedLogEvent = false;
    bool m_runnable = true;
    bool m_finished = true;
    // Scripts from the scripts folder can be deleted, bundled ones can not
    bool m_userScript = false;
    // Scripts are stopped if they run for too long without a break, so an
    // endless loop can not freeze the game
    std::chrono::steady_clock::time_point m_deadline;
    bool m_timedOut = false;
    qjs::Runtime m_runtime = qjs::Runtime::null();
    qjs::Context m_ctx = qjs::Context::null();
    qjs::Module m_module = qjs::Module::null();
    // The promise of an input() call that is waiting for the input popup
    std::optional<qjs::Promise> m_pendingInput;
    std::vector<ScriptInput> m_pendingInputItems;
    // Promises of nextFrame() calls, resolved on the next editor tick
    std::vector<qjs::Promise> m_pendingFrames;

    void log(Log::Level level, std::string_view message);

    template <class... Args>
    void log(Log::Level level, fmt::format_string<Args...> fmt, Args&&... args) {
        this->log(level, fmt::format(fmt, std::forward<Args>(args)...));
    }

    void startDeadline();
    void setupGlobals();
    void freeRuntime();
    void logError(std::string const& error);

public:
    static std::shared_ptr<JsScript> create(asp::fs::Path const& path, bool userScript = false);

    asp::fs::Path getPath() const;
    std::string getTitle() const;
    std::string getAuthor() const;
    VersionInfo getVersion() const;
    std::vector<Log> getLastRunLogs() const;
    Log::Level getLastRunSeverity() const;
    bool canRun() const;
    bool isRunning() const;
    bool isUserScript() const;
    std::string getFileName() const;

    bool run();
    bool tick();
    // Called once every editor frame: resolves nextFrame() calls, then ticks
    bool frameTick();
    // Stops the script if it is running, for example when the editor closes
    void stop(bool quiet = false);

    // Answers to a pending input() call
    void submitInput(std::unordered_map<std::string, std::string> const& values);
    void cancelInput();

    // Seconds a script may run without waiting on anything
    // Seconds a script may run without a break (await)
    static constexpr int TIME_LIMIT = 600;
};

struct JsScriptLoggedEvent : public Event<JsScriptLoggedEvent, bool(), std::shared_ptr<JsScript>> {
    using Event::Event;
};

class ScriptManager final {
private:
    std::vector<std::shared_ptr<JsScript>> m_scripts;

public:
    static ScriptManager* get();

    std::vector<std::shared_ptr<JsScript>> getScripts() const;

    void reloadScripts();

    bool tickAll();
    void stopAll();

    // Bundled scripts can not be deleted from the mod, so removing one hides
    // it from the list until it is restored
    void hideScript(std::string const& fileName);
    bool hasHiddenScripts() const;
    void restoreHiddenScripts();
};

// Opens the popup for a script's input() call. Defined in ScriptingUI.cpp
void showScriptInputPopup(std::shared_ptr<JsScript> script, std::string const& title, std::vector<ScriptInput> const& items);
