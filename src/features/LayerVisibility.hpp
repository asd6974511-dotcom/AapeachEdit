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
// Locked layers are editor-only too: their objects cannot be selected from
// other layers or from All, but can be while the locked layer is the current
// layer. This lock is separate from GD's own layer locking (the lock button on
// the layer row) and works whether that is turned on or not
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
