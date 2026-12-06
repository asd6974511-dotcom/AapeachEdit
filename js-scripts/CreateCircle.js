// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
// @ts-check

/// @name Create Circle
/// @by AapeachEdit

// Places objects in a circle around the middle of the screen

const options = await input({
    objID: { type: "int", name: "Object ID", default: 1 },
    count: { type: "int", name: "Object Count", default: 12 },
    radius: { type: "number", name: "Radius", description: "30 = 1 block", default: 90 },
});

if (options.count < 1 || options.count > 1000) {
    throw new Error("Object Count must be between 1 and 1000");
}

const center = editor.getViewCenter();
const created = [];
for (let i = 0; i < options.count; i += 1) {
    const angle = (i / options.count) * Math.PI * 2;
    const obj = editor.createObject(
        options.objID,
        center.x + Math.cos(angle) * options.radius,
        center.y + Math.sin(angle) * options.radius,
    );
    // Turn each object to face along the circle
    obj.rotation = 90 - (angle * 180) / Math.PI;
    created.push(obj);
}
editor.deselectAll();
editor.selectObjects(created);
print(`Created ${created.length} objects`);
