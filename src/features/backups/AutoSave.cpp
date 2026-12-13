#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include "Backup.hpp"
#include "QuickSave.hpp"

using namespace geode::prelude;

static std::chrono::seconds getAutoSaveInterval() {
    if (!Mod::get()->getSettingValue<bool>("enable-auto-save")) {
        return std::chrono::seconds(0);
    }
    return std::chrono::minutes(Mod::get()->getSettingValue<int64_t>("auto-save-rate"));
}

class $modify(AutoSaveUI, EditorUI) {
    struct Fields {
        std::chrono::seconds timeSinceLastAutoSave = std::chrono::seconds(0);
        Ref<Notification> autoSaveCountdownNotification;
    };

    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor))
            return false;
        
        if (getAutoSaveInterval() > std::chrono::seconds(0)) {
            this->schedule(schedule_selector(AutoSaveUI::onAutoSaveTick), 1);
        }

        return true;
    }
    void onAutoSaveTick(float) {
        constexpr auto COUNTDOWN = std::chrono::seconds(5);

        auto interval = getAutoSaveInterval();

        m_fields->timeSinceLastAutoSave += std::chrono::seconds(1);

        // Never do autosaving when playtesting
        if (m_editorLayer->m_playbackMode != PlaybackMode::Not) {
            return;
        }

        if (m_fields->timeSinceLastAutoSave > interval - COUNTDOWN) {
            // Make sure the autosave notification exists
            if (!m_fields->autoSaveCountdownNotification) {
                m_fields->autoSaveCountdownNotification = Notification::create(
                    "", CCSprite::createWithSpriteFrameName("GJ_timeIcon_001.png"), COUNTDOWN.count()
                );
                m_fields->autoSaveCountdownNotification->show();
            }
            
            // The actual save
            if (m_fields->timeSinceLastAutoSave > interval) {
                m_fields->autoSaveCountdownNotification->setString("Saving...");
                m_fields->autoSaveCountdownNotification->setIcon(NotificationIcon::Loading);
                m_fields->timeSinceLastAutoSave = std::chrono::seconds(0);
                
                // Run on next frame to ensure this one gets rendered first
                // The editor may be closed by then
                Loader::get()->queueInMainThread([
                    weak = WeakRef<EditorUI>(this),
                    notification = m_fields->autoSaveCountdownNotification
                ] {
                    auto ui = weak.lock();
                    if (!ui || !ui->isRunning()) {
                        notification->hide();
                        return;
                    }
                    auto self = static_cast<AutoSaveUI*>(ui.data());
                    // Make sure to stop playtesting!!!!!!
                    if (self->m_editorLayer->m_playbackMode != PlaybackMode::Not) {
                        self->onStopPlaytest(nullptr);
                    }

                    // Save level
                    createAutoSave(self->m_editorLayer);

                    // Create backup
                    auto res = Backup::create(self->m_editorLayer->m_level, true);
                    
                    // Cleanup
                    auto clean = Backup::cleanAutomated(self->m_editorLayer->m_level);
                    if (!clean) {
                        log::error("Failed to clean up automated backups: {}", clean.unwrapErr());
                    }

                    // Show error / finished
                    if (!res) {
                        log::error("Backing level up failed: {}", res.unwrapErr());
                        notification->setString("Backing up failed!");
                        notification->setIcon(NotificationIcon::Error);
                    }
                    else {
                        notification->setString("Level saved & backed up!");
                        notification->setIcon(NotificationIcon::Success);
                    }

                    // Hide the notification
                    notification->hide();
                    self->m_fields->autoSaveCountdownNotification = nullptr;
                });
            }
            // Warning countdown
            else {
                m_fields->autoSaveCountdownNotification->setString(
                    fmt::format("Saving in {} seconds", (interval - m_fields->timeSinceLastAutoSave).count())
                );
            }
        }
    }
};
