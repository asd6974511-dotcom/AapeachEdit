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
// Scripts are stopped if they run for over 10 seconds without waiting on
// anything, so an endless loop can not freeze the game.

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
     * Get the current center of the screen
     */
    getViewCenter(): Point;
    /**
     * Get the current editor layer (-1 is All)
     */
    getCurrentLayer(): number;
}
/**
 * Interface for interacting with the level editor, such as getting selected objects or creating new ones
 */
declare const editor: Editor;

/**
 * Output messages to the script run window
 * @param msgs Message(s) to output
 */
declare function print(...msgs: any[]): void;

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
