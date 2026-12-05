// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#include <unordered_map>
#include "QuickSave.hpp"
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/GManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/binding/FLAlertLayer.hpp>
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
#include <hjfod.gmd-api/include/GMD.hpp>
#include <utils/HolyUB.hpp>
#include <utils/GmdPath.hpp>
#include <utils/Editor.hpp>

using namespace geode::prelude;

static asp::fs::Path getQuickSaveDir() {
    return Mod::get()->getSaveDir() / "quicksave";
}

// Autosave is stored separately, as if you press Exit without saving in the 
// editor then that should discard autosaves too, but not quicksaves
static asp::fs::Path getAutoSaveDir() {
    return Mod::get()->getSaveDir() / "autosave";
}

static bool CREATING_AUTO_SAVE = false;
void createAutoSave(LevelEditorLayer* lel) {
    CREATING_AUTO_SAVE = true;
    fakeEditorPauseLayer(lel)->saveLevel();
    CREATING_AUTO_SAVE = false;
}

static bool SKIP_NEXT_LLM_SAVE = false;
static bool SAVING_QUICK_SAVE_FALLBACK = false;
class $modify(GManager) {
	$override
	bool save(bool async) {
        auto isLLM = static_cast<LocalLevelManager*>(static_cast<GManager*>(this)) == LocalLevelManager::get();
		if (isLLM && SKIP_NEXT_LLM_SAVE) {
            SKIP_NEXT_LLM_SAVE = false;
            return true;
		}
        bool ok = GManager::save(async);
        // If we have succesfully saved local levels, we can delete the temp quick save directory
        if (ok && isLLM && !SAVING_QUICK_SAVE_FALLBACK) {
            (void)asp::fs::removeDirAll(getQuickSaveDir(), false);
            (void)asp::fs::removeDirAll(getAutoSaveDir(), false);
        }
        return ok;
	}
};
class $modify(LevelEditorLayer) {
    $override
    bool saveLevel() {
        const bool autoSave = std::exchange(CREATING_AUTO_SAVE, false);
        const bool quickSave = Mod::get()->getSettingValue<bool>("quick-save");
        SKIP_NEXT_LLM_SAVE = quickSave || autoSave;
        const bool saved = LevelEditorLayer::saveLevel();
        SKIP_NEXT_LLM_SAVE = false;

        auto dir = autoSave ? getAutoSaveDir() : getQuickSaveDir();
        (void)file::createDirectoryAll(dir);
        auto backup = gmd::exportLevelAsGmd(
            m_level,
            be::gmdPath(dir / fmt::format("{}.gmd", EditorIDs::getID(m_level)))
        );
        if (backup) return saved;

        log::error("Unable to write recovery file for {}: {}", m_level->m_levelName, backup.unwrapErr());
        if (autoSave) return false;
        if (!quickSave || !saved) return saved;

        // Keep recovery files for other levels when this level falls back to a disk save.
        SAVING_QUICK_SAVE_FALLBACK = true;
        const bool fallbackSaved = LocalLevelManager::get()->save(false);
        SAVING_QUICK_SAVE_FALLBACK = false;
        return fallbackSaved;
    }
};
class $modify(EditorPauseLayer) {
    $override
    void FLAlert_Clicked(FLAlertLayer* fl, bool btn2) {
        if (be::isViewOnlyEditor(m_editorLayer)) {
            return EditorPauseLayer::FLAlert_Clicked(fl, btn2);
        }

        // Discard autosaves on exit without save
        if (fl->getTag() == 1 && btn2) {
            log::warn("Discarding autosaved changes");
            (void)asp::fs::removeFile(
                getAutoSaveDir() / fmt::format("{}.gmd", EditorIDs::getID(m_editorLayer->m_level))
            );
        }
        EditorPauseLayer::FLAlert_Clicked(fl, btn2);
    }

    $override
    void onExitNoSave(CCObject* sender) {
        if (be::isViewOnlyEditor(m_editorLayer)) {
            return EditorPauseLayer::onExitNoSave(sender);
        }

        auto fl = FLAlertLayer::create(
            this,
            "Exit",
            "<cy>Exit</c> without saving? All unsaved changes will be <cr>lost</c>!\n"
            "<co>All auto-saved changes will also be discarded!</c>",
            "Cancel", "Exit",
            300
        );
        fl->setTag(1);
        fl->show();
    }
};
class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;
        
        // Only check once on startup so deleting levels doesn't become impossible
        static bool CHECKED_CRASHDATA = false;
        if (CHECKED_CRASHDATA) {
            return true;
        }
        CHECKED_CRASHDATA = true;

        std::unordered_map<int, GJGameLevel*> restoredLevels;
        restoreCrashData(getAutoSaveDir(), restoredLevels);

        // Important: Load Quick Saved crash data *after* autosaved crash data, 
        // as quick saved data is always more up-to-date
        restoreCrashData(getQuickSaveDir(), restoredLevels);
        
        return true;
    }

    static void restoreCrashData(asp::fs::PathView path, std::unordered_map<int, GJGameLevel*>& restoredLevels) {
        for (auto file : file::readDirectory(path).unwrapOrDefault()) {
            auto data = gmd::importGmdAsLevel(be::gmdPath(file));
            if (!data) continue;
            auto imported = *data;

            auto num = numFromString<int>(std::string(file.stem().value_or("")));
            if (!num) continue;

            auto [entry, firstFile] = restoredLevels.try_emplace(*num, nullptr);
            if (firstFile) entry->second = EditorIDs::getLevelByID(*num);
            if (auto level = entry->second) {
                level->m_levelString = imported->m_levelString;
                log::info("Restored crash data for {}", level->m_levelName);
            }
            else {
                LocalLevelManager::get()->m_localLevels->insertObject(imported, 0);
                entry->second = imported;
                log::info("Restored crashed level {}", imported->m_levelName);
            }
        }
    }
};
