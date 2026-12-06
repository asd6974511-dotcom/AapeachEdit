// Added for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
// @ts-check

/// @name Number Groups
/// @by AapeachEdit

// Gives each selected object its own group, counting up from left to right:
// the first gets the start group, the next one start + 1, and so on

const objs = editor.getSelectedObjects();
if (objs.length === 0) {
    throw new Error("Select some objects first");
}

const options = await input({
    start: { type: "int", name: "Start Group", default: 1 },
    step: { type: "int", name: "Step", description: "How much to count up by", default: 1 },
});

objs.sort((a, b) => a.x - b.x || a.y - b.y);
let group = options.start;
let skipped = 0;
for (const obj of objs) {
    if (!obj.addGroup(group)) {
        skipped += 1;
    }
    group += options.step;
}
print(`Gave groups ${options.start} to ${group - options.step} to ${objs.length} objects`);
if (skipped > 0) {
    print(`${skipped} objects already had 10 groups or the group was not valid`);
}
