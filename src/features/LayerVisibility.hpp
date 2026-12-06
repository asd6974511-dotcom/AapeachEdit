// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
#pragma once

#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameObject.hpp>

using namespace geode::prelude;

// Hiding and locking editor layers from the layer list popup.
//
// Hidden layers are an editor-only view setting: their objects are not drawn
// and cannot be selected, until the layer is shown again or the editor is
// closed. Playtesting and the level itself are not affected.
//
// Locking works on layers 0 to 9999. When layer locking is turned on in the
// editor settings, layers 1 and up use GD's own lock, the same one the lock
// button on the layer row uses. Otherwise, and always for layer 0 (which GD
// cannot lock), the popup keeps its own editor-only lock, so locking works
// without changing the setting
namespace layer_visibility {
    bool isHidden(LevelEditorLayer* editor, int layer);
    void setHidden(LevelEditorLayer* editor, int layer, bool hidden);
    // Whether the object is on a hidden layer (either of its two layers)
    bool isObjectHidden(LevelEditorLayer* editor, GameObject* obj);

    // Whether the layer can be locked: 0 to 9999
    bool canLock(LevelEditorLayer* editor, int layer);
    bool isLocked(LevelEditorLayer* editor, int layer);
    void setLocked(LevelEditorLayer* editor, int layer, bool locked);
}
