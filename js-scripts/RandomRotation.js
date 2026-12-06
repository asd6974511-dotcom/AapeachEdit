// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
// @ts-check

/// @name Random Rotation
/// @by AapeachEdit

// Turns each selected object by a random angle

const objs = editor.getSelectedObjects();
if (objs.length === 0) {
    throw new Error("Select some objects first");
}

const options = await input({
    max: { type: "number", name: "Max Angle", description: "Turns between -max and +max", default: 15 },
});

for (const obj of objs) {
    obj.rotation += (Math.random() * 2 - 1) * options.max;
}
print(`Rotated ${objs.length} objects`);
