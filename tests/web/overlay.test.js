/* Tests of web/components/overlay.js: node overlay.test.js <overlay.js> */
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");

/* Enough of an element for the components: attributes, children, listeners and a dialog */
const element = (tag, attrs, ...children) => {
    const listeners = new Map();
    const node = {tag, children: [], disabled: false, hidden: false, isConnected: true, textContent: ""};

    node.addEventListener = (type, listener) => listeners.set(type, listener);
    node.fire = (type, event = {currentTarget: node}) => listeners.get(type) && listeners.get(type)(event);
    node.append = (...more) => node.children.push(...more);
    node.remove = () => { node.isConnected = false; };
    node.focus = () => { document.activeElement = node; };
    node.removeAttribute = name => { delete node[name]; };
    node.showModal = () => {};
    node.close = () => node.fire("close");
    for (const [name, value] of Object.entries(attrs || {})) {
        if (value === undefined || value === null || value === false) continue;
        if (name.startsWith("on")) node.addEventListener(name.slice(2), value);
        else if (name === "text") node.textContent = value;
        else node[name] = value;
    }
    node.append(...children.flat().filter(child => child !== undefined && child !== null && child !== false));
    return node;
};

global.document = {activeElement: null, addEventListener: () => {}, body: element("body")};
global.window = {x: {h: element, uid: name => name, i18n: {t: key => key}}};
vm.runInThisContext(fs.readFileSync(process.argv[2], "utf8"));
const x = global.window.x;

const find = (node, test) => {
    if (test(node)) return node;
    for (const child of node.children || []) {
        const found = find(child, test);
        if (found) return found;
    }
    return null;
};
const turn = () => new Promise(resolve => setImmediate(resolve));

const dialog_stays_until_the_action_succeeded = async () => {
    let outcome = null;
    let closed = false;
    const shown = x.modal({title: "Save", body: "text", actions: [{label: "Save", value: "saved", run: () => outcome}]});
    const dialog = document.body.children.at(-1);
    const button = find(dialog, node => node.tag === "button");
    const failure = find(dialog, node => node.role === "alert");
    let fail = null;
    let prevented = false;

    shown.then(() => { closed = true; });
    outcome = new Promise((resolve, reject) => { fail = reject; });
    button.fire("click");
    await turn();
    assert.equal(button.disabled, true);
    dialog.fire("cancel", {preventDefault: () => { prevented = true; }});
    assert.equal(prevented, true, "Escape leaves an action under way");

    fail(new Error("refused by the server"));
    await turn();
    assert.equal(closed, false);
    assert.equal(button.disabled, false);
    assert.equal(failure.hidden, false);
    assert.equal(failure.textContent, "refused by the server");
    assert.equal(document.activeElement, button);

    outcome = Promise.resolve();
    button.fire("click");
    assert.equal(await shown, "saved");
};

const progress_tells_what_is_reached = () => {
    const bar = x.progress("Copy");
    const drawn = find(bar.node, node => node.tag === "progress");
    const said = find(bar.node, node => node.class === "muted");

    bar.set(1, 3);
    assert.deepEqual([drawn.value, drawn.max, said.textContent], [1, 3, "33 %"]);
    bar.set(9, 3, "step 3 of 3");
    assert.deepEqual([drawn.value, said.textContent], [3, "step 3 of 3"]);
    bar.set(0, 0);
    assert.deepEqual([drawn.value, said.textContent], [undefined, ""]);
};

(async () => {
    await dialog_stays_until_the_action_succeeded();
    progress_tells_what_is_reached();
    console.log("overlay: ok");
})().catch(error => {
    console.error(error);
    process.exit(1);
});
