// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#include "LayerVisibility.hpp"
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <unordered_set>

class $modify(HiddenLayersLEL, LevelEditorLayer) {
public:
    struct Fields {
        std::unordered_set<int> hidden;
        // Layers locked while GD's own layer locking is turned off
        std::unordered_set<int> locked;
        bool wasPlaying = false;
    };

    bool hides(GameObject* obj) {
        auto& hidden = m_fields->hidden;
        if (hidden.empty() || !obj) return false;
        if (hidden.contains(obj->m_editorLayer)) return true;
        // A second layer of 0 means the object has no second layer
        return obj->m_editorLayer2 > 0 && hidden.contains(obj->m_editorLayer2);
    }

    // Shows or hides every object of the hidden layers. GD shows objects
    // again as they come into view, so this runs after every visibility
    // update while any layer is hidden
    void applyHidden(bool playing) {
        auto& hidden = m_fields->hidden;
        if (hidden.empty() || !m_objects) return;
        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            if (!this->hides(obj)) continue;
            if (playing) {
                if (!obj->isVisible()) obj->setVisible(true);
            }
            else if (obj->isVisible()) {
                obj->setVisible(false);
            }
        }
    }

    $override
    void updateVisibility(float dt) {
        LevelEditorLayer::updateVisibility(dt);
        if (m_fields->hidden.empty()) return;

        // Hiding is for editing only: show everything while playtesting
        auto playing = m_playbackMode == PlaybackMode::Playing;
        if (playing && m_fields->wasPlaying) return;
        m_fields->wasPlaying = playing;
        this->applyHidden(playing);
    }

    // GD checks this before letting an object be picked by a tap, a swipe
    // or select all
    // Whether the popup's own lock on a layer is in effect. GD's lock is
    // used instead when layer locking is on, except for layer 0, which GD
    // cannot lock
    bool ownLockActive(int layer) {
        return m_fields->locked.contains(layer) && (!m_layerLockingEnabled || layer == 0);
    }

    bool ownLocked(GameObject* obj) {
        if (m_fields->locked.empty() || !obj) return false;
        if (this->ownLockActive(obj->m_editorLayer)) return true;
        return obj->m_editorLayer2 > 0 && this->ownLockActive(obj->m_editorLayer2);
    }

    // Whether a tap, a swipe or select all should skip the object
    bool blocks(GameObject* obj) {
        if (m_playbackMode == PlaybackMode::Playing) return false;
        return this->hides(obj) || this->ownLocked(obj);
    }

    // GD already skips objects on locked layers when it works out what a tap
    // or a swipe picks, and then picks what is under them. So for the call,
    // lock the hidden layers (and the popup's own locked ones) with GD's own
    // lock, then put GD's locks back as they were
    template <class F>
    auto withBlockedLayersLocked(F&& call) {
        auto& fields = m_fields;
        auto ownLocks = false;
        for (auto layer : fields->locked) {
            if (this->ownLockActive(layer)) ownLocks = true;
        }
        if (m_playbackMode == PlaybackMode::Playing || (fields->hidden.empty() && !ownLocks)) {
            return call();
        }

        auto wasEnabled = m_layerLockingEnabled;
        auto oldCount = m_lockedLayerCount;
        auto size = m_lockedLayers.size();
        // Copied out bit by bit and written back the same way, so GD's
        // vector is never reallocated by the mod
        std::vector<char> saved(size);
        for (size_t i = 0; i < size; i += 1) saved[i] = m_lockedLayers[i];

        // With GD's locking off, its old locks must not count
        if (!wasEnabled) {
            for (size_t i = 0; i < size; i += 1) m_lockedLayers[i] = false;
            m_lockedLayerCount = 0;
        }
        auto lockLayer = [&](int layer) {
            if (layer < 0 || static_cast<size_t>(layer) >= size || m_lockedLayers[layer]) return;
            m_lockedLayers[layer] = true;
            m_lockedLayerCount += 1;
        };
        for (auto layer : fields->hidden) lockLayer(layer);
        if (ownLocks) {
            for (auto layer : fields->locked) {
                if (this->ownLockActive(layer)) lockLayer(layer);
            }
        }
        m_layerLockingEnabled = true;

        auto ret = call();

        for (size_t i = 0; i < size; i += 1) m_lockedLayers[i] = saved[i] != 0;
        m_lockedLayerCount = oldCount;
        m_layerLockingEnabled = wasEnabled;
        return ret;
    }

    $override
    GameObject* objectAtPosition(CCPoint position) {
        return this->withBlockedLayersLocked([&] {
            return LevelEditorLayer::objectAtPosition(position);
        });
    }

    $override
    CCArray* objectsAtPosition(CCPoint position) {
        return this->withBlockedLayersLocked([&] {
            return LevelEditorLayer::objectsAtPosition(position);
        });
    }

    $override
    CCArray* objectsInRect(CCRect rect, bool ignoreGroups) {
        return this->withBlockedLayersLocked([&] {
            return LevelEditorLayer::objectsInRect(rect, ignoreGroups);
        });
    }
};

// Select all and any other way of selecting that does not go through the
// functions above
class $modify(HiddenLayersUI, EditorUI) {
public:
    $override
    void selectObject(GameObject* obj, bool ignoreFilter) {
        if (static_cast<HiddenLayersLEL*>(m_editorLayer)->blocks(obj)) return;
        EditorUI::selectObject(obj, ignoreFilter);
    }

    $override
    void selectObjects(CCArray* objects, bool ignoreFilter) {
        if (objects && objects->count()) {
            auto lel = static_cast<HiddenLayersLEL*>(m_editorLayer);
            auto keep = CCArray::create();
            for (auto obj : CCArrayExt<GameObject*>(objects)) {
                if (!lel->blocks(obj)) keep->addObject(obj);
            }
            if (keep->count() != objects->count()) {
                return EditorUI::selectObjects(keep, ignoreFilter);
            }
        }
        EditorUI::selectObjects(objects, ignoreFilter);
    }
};

bool layer_visibility::isHidden(LevelEditorLayer* editor, int layer) {
    if (!editor) return false;
    return static_cast<HiddenLayersLEL*>(editor)->m_fields->hidden.contains(layer);
}

bool layer_visibility::isObjectHidden(LevelEditorLayer* editor, GameObject* obj) {
    if (!editor) return false;
    if (editor->m_playbackMode == PlaybackMode::Playing) return false;
    return static_cast<HiddenLayersLEL*>(editor)->hides(obj);
}

void layer_visibility::setHidden(LevelEditorLayer* editor, int layer, bool hide) {
    if (!editor || layer < 0) return;
    auto lel = static_cast<HiddenLayersLEL*>(editor);
    auto& hidden = lel->m_fields->hidden;
    if (hide == hidden.contains(layer)) return;

    if (hide) {
        hidden.insert(layer);
        lel->m_fields->wasPlaying = false;
        lel->applyHidden(false);

        // Drop hidden objects from the selection
        if (auto ui = editor->m_editorUI) {
            auto selected = ui->getSelectedObjects();
            if (selected && selected->count()) {
                auto keep = CCArray::create();
                auto changed = false;
                for (auto obj : CCArrayExt<GameObject*>(selected)) {
                    if (lel->hides(obj)) changed = true;
                    else keep->addObject(obj);
                }
                if (changed) {
                    ui->deselectAll();
                    if (keep->count()) ui->selectObjects(keep, true);
                    ui->updateButtons();
                    ui->updateObjectInfoLabel();
                }
            }
        }
    }
    else {
        // Show the layer's objects, unless another hidden layer keeps them
        // hidden. GD hides the ones out of view again on its own
        hidden.erase(layer);
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            auto onLayer = obj->m_editorLayer == layer || obj->m_editorLayer2 == layer;
            if (onLayer && !lel->hides(obj) && !obj->isVisible()) {
                obj->setVisible(true);
            }
        }
    }
}

// GD's own layer locking, when it is on, covers layers 1 to 9999
static bool usesGDLock(LevelEditorLayer* editor, int layer) {
    return editor->m_layerLockingEnabled && layer >= 1;
}

bool layer_visibility::canLock(LevelEditorLayer* editor, int layer) {
    return editor && layer >= 0 && layer <= 9999;
}

bool layer_visibility::isLocked(LevelEditorLayer* editor, int layer) {
    if (!canLock(editor, layer)) return false;
    if (usesGDLock(editor, layer)) return editor->isLayerLocked(layer);
    return static_cast<HiddenLayersLEL*>(editor)->m_fields->locked.contains(layer);
}

void layer_visibility::setLocked(LevelEditorLayer* editor, int layer, bool lock) {
    if (!canLock(editor, layer) || isLocked(editor, layer) == lock) return;
    auto lel = static_cast<HiddenLayersLEL*>(editor);
    if (usesGDLock(editor, layer)) {
        // GD's own lock, the same one the lock button on the layer row uses
        if (static_cast<size_t>(layer) >= editor->m_lockedLayers.size()) return;
        editor->m_lockedLayers[layer] = lock;
        editor->m_lockedLayerCount += lock ? 1 : -1;
    }
    else if (lock) {
        lel->m_fields->locked.insert(layer);
    }
    else {
        lel->m_fields->locked.erase(layer);
    }

    // Drop newly locked objects from the selection, like hiding does
    if (!lock) return;
    auto ui = editor->m_editorUI;
    auto selected = ui ? ui->getSelectedObjects() : nullptr;
    if (!selected || !selected->count()) return;
    auto keep = CCArray::create();
    auto changed = false;
    for (auto obj : CCArrayExt<GameObject*>(selected)) {
        auto onLayer = obj->m_editorLayer == layer || obj->m_editorLayer2 == layer;
        if (onLayer) changed = true;
        else keep->addObject(obj);
    }
    if (changed) {
        ui->deselectAll();
        if (keep->count()) ui->selectObjects(keep, true);
        ui->updateButtons();
        ui->updateObjectInfoLabel();
    }
}
