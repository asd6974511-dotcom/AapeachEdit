// Modified for AapeachEdit by Aapeach on 2026-12-06. See MODIFICATIONS.md.
//
// Type definitions for AapeachEdit scripts. Scripts are JavaScript modules
// run inside the editor; put this file next to your scripts to get
// autocompletion in editors like VS Code.
//
// A script starts with metadata comments:
//
//     /// @name My Script
//     /// @by Your Name
//     /// @version 1.0.0
//
// Scripts are stopped if they run for over 10 minutes without waiting on
// anything, so an endless loop can not freeze the game forever. The game
// does not draw while a script runs, so for long jobs `await nextFrame()`
// now and then to keep the editor responsive.

declare type Point = { x: number, y: number };

/**
 * Make a point from X and Y coordinates
 */
declare function point(x: number, y: number): Point;

/**
 * Represents an object in the editor
 */
declare class GameObject {
    /**
     * The ID of the object. See [Colon's level](https://gdbrowser.com/99784974)
     * for a list of all object IDs. This property is not modifiable; if you
     * want to convert an object to a different type, use {@link Editor.createObject}
     * and transfer the properties you want over to the new one
     */
    readonly id: number;
    /**
     * The X-coordinate of the object (30 units = 1 block). Setting this
     * moves the object there. For moving large amounts of objects,
     * {@link Editor.moveObjectsBy} is faster
     */
    x: number;
    /**
     * The Y-coordinate of the object (30 units = 1 block). Setting this
     * moves the object there
     */
    y: number;
    /**
     * Whether this object is selected or not. Modifying this property will
     * select/deselect the object
     */
    selected: boolean;
    /**
     * The current rotation of the object, in degrees
     */
    rotation: number;
    /**
     * The editor layer of the object (0 to 9999)
     */
    layer: number;
    /**
     * The second editor layer of the object (0 means none)
     */
    layer2: number;
    /**
     * The size of the object (1 is normal, 0.01 to 100). Setting this sets
     * both the width and the height
     */
    scale: number;
    /**
     * The width scale of the object (1 is normal)
     */
    scaleX: number;
    /**
     * The height scale of the object (1 is normal)
     */
    scaleY: number;
    /**
     * The main color channel of the object (1 to 999 for normal channels,
     * 1000+ for special ones such as 1010 Black). 0 if the object has no
     * main color
     */
    color: number;
    /**
     * The detail (second) color channel of the object
     */
    detailColor: number;
    /**
     * The HSV change of the main color. Change it with {@link setHsv}
     */
    readonly hsv: { h: number, s: number, v: number, absoluteSaturation: boolean, absoluteBrightness: boolean };
    /**
     * The HSV change of the detail color. Change it with {@link setDetailHsv}
     */
    readonly detailHsv: { h: number, s: number, v: number, absoluteSaturation: boolean, absoluteBrightness: boolean };
    /**
     * Change the HSV of the main color, like the editor's HSV popup
     * @param h Hue shift, -180 to 180
     * @param s Saturation multiplier, 0 to 2 (1 = no change)
     * @param v Brightness multiplier, 0 to 2 (1 = no change)
     */
    setHsv(h: number, s: number, v: number): void;
    /**
     * Change the HSV of the detail color
     */
    setDetailHsv(h: number, s: number, v: number): void;
    /**
     * The Z layer: "B5" to "B1", "T1" to "T4", or "Default"
     */
    zLayer: "B5" | "B4" | "B3" | "B2" | "B1" | "T1" | "T2" | "T3" | "T4" | "Default";
    /**
     * The Z order within the Z layer (-100 to 100). Higher is drawn on top
     */
    zOrder: number;
    /**
     * The No Glow option
     */
    noGlow: boolean;
    /**
     * The Don't Fade option
     */
    dontFade: boolean;
    /**
     * The Don't Enter option
     */
    dontEnter: boolean;
    /**
     * The No Effects option
     */
    noEffects: boolean;
    /**
     * The group IDs of the object
     */
    readonly groups: number[];
    /**
     * Add a group ID (1 to 9999). Returns false if the object already has
     * 10 groups or the ID is not valid
     */
    addGroup(group: number): boolean;
    /**
     * Remove a group ID
     */
    removeGroup(group: number): boolean;
    /**
     * Delete the object from the level
     */
    delete(): void;
}

/**
 * Interface for interacting with the level editor
 */
declare class Editor {
    /**
     * Get the currently selected objects
     */
    getSelectedObjects(): GameObject[];
    /**
     * Get every object in the level
     */
    getAllObjects(): GameObject[];
    /**
     * Select the objects, in addition to the ones already selected
     */
    selectObjects(objs: GameObject[]): void;
    /**
     * Deselect every object
     */
    deselectAll(): void;
    /**
     * Move the specified objects by the specified amount of units relative to
     * their current position
     * @param objs Objects to move
     * @param by Amount to move relative to the objects' current position
     */
    moveObjectsBy(objs: GameObject[], by: Point): void;
    /**
     * Create a new object in the editor. Without a position, it is placed at
     * the middle of the screen
     * @param id The ID of the object to create. See [Colon's level](https://gdbrowser.com/99784974) for a list of all object IDs
     */
    createObject(id: number): GameObject;
    createObject(id: number, x: number, y: number): GameObject;
    createObject(id: number, pos: Point): GameObject;
    /**
     * Create objects from a level object string, the same text Geometry Dash
     * saves levels in: "key,value,key,value" for each object, objects separated
     * by ";". Use it for triggers and anything else the other functions can't
     * set. Positions in the string are level positions. Parts that don't look
     * like an object (no object ID in key 1, keys that aren't numbers) are
     * skipped, so a bad or empty string gives an empty array. At most 10000
     * objects at once. Returns the new objects
     */
    createObjectsFromString(str: string): GameObject[];
    /**
     * Get the current center of the screen
     */
    getViewCenter(): Point;
    /**
     * Get the current editor layer (-1 is All)
     */
    getCurrentLayer(): number;
    /**
     * Get a color channel of the level, as set in the editor's color settings
     * @param id Channel ID (1 to 999, or 1000+ for special channels such as 1000 BG)
     */
    getColorChannel(id: number): ColorChannel | null;
    /**
     * Change a color channel of the level. Values left out stay as they are
     * @param id Channel ID (1 to 999, or 1000+ for special channels such as 1000 BG)
     */
    setColorChannel(id: number, color: Partial<ColorChannel>): ColorChannel;
}
declare type ColorChannel = {
    /** Red, 0 to 255 */
    r: number,
    /** Green, 0 to 255 */
    g: number,
    /** Blue, 0 to 255 */
    b: number,
    /** Opacity, 0 to 1 */
    opacity: number,
    /** Additive blending: overlapping objects glow brighter */
    blending: boolean,
};
/**
 * Interface for interacting with the level editor, such as getting selected objects or creating new ones
 */
declare const editor: Editor;

/**
 * Output messages to the script run window
 * @param msgs Message(s) to output
 */
declare function print(...msgs: any[]): void;

/**
 * Wait until the next frame, so the game can draw and stay responsive.
 * Use with await in long loops
 */
declare function nextFrame(): Promise<void>;

declare interface InputTypes {
    "int": number,
    "number": number,
    "string": string,
}
declare interface InputItem {
    type: keyof InputTypes,
    name?: string,
    description?: string,
    default?: number | string,
}
/**
 * Ask the player for values in a popup. Use with await. If the popup is
 * closed without pressing Run, the script stops
 */
declare function input<T extends Record<string, InputItem>>(inputs: T): Promise<{ [Property in keyof T]: InputTypes[T[Property]["type"]] }>;
