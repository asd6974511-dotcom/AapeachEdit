// Modified for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
// @ts-check

/// @name Deselect random
/// @by HJfod

const objs = editor.getSelectedObjects();
if (objs.length === 0) {
    throw new Error("Select some objects first");
}
print(`Selected objects: ${objs.length}`);
let count = 0;
for (const obj of objs) {
    if (Math.random() > 0.5) {
        obj.selected = false;
        count += 1;
    }
}
print(`Deselected ${count} objects`);
