/* libx web: the shortcuts of design/ and the arrows inside a group of buttons */
"use strict";

(function (x) {
    const NAMES = { escape: "Escape", esc: "Escape", pgup: "PageUp", pgdown: "PageDown", enter: "Enter", tab: "Tab", space: " " };
    const bound = [];

    /* "Ctrl+K", "Alt+PgDown", "F1", "?" against a keydown event. Cmd counts as Ctrl */
    function matches(event, keys) {
        const parts = keys.endsWith("++") ? keys.slice(0, -2).split("+").concat("+") : keys.split("+");
        const key = parts.pop();
        const ctrl = parts.includes("Ctrl");
        const alt = parts.includes("Alt");
        const shift = parts.includes("Shift");
        const wanted = NAMES[key.toLowerCase()] || key;
        /* A character typed with Shift ("?", "+") says so by itself */
        const symbol = wanted.length === 1 && !/[a-z0-9]/i.test(wanted);

        if (ctrl !== (event.ctrlKey || event.metaKey) || alt !== event.altKey) return false;
        if (!symbol && shift !== event.shiftKey) return false;
        if (wanted.length === 1) return event.key.toLowerCase() === wanted.toLowerCase() || (alt && event.code === `Key${wanted.toUpperCase()}`);
        return event.key === wanted;
    }

    const typing = node => node && (node.isContentEditable || /^(input|textarea|select)$/i.test(node.tagName));

    function keysOf(id) {
        const shortcut = x.design && x.design.shortcuts[id];

        return shortcut ? shortcut.keys : [];
    }

    /* `what`: an id of design/shortcuts.json or keys ("Ctrl+K"). Returns what removes it */
    function bind(what, run) {
        const keys = x.design && what in x.design.shortcuts ? keysOf(what) : [what];
        const entry = { keys, run };

        bound.push(entry);
        return () => {
            const at = bound.indexOf(entry);
            if (at >= 0) bound.splice(at, 1);
        };
    }

    document.addEventListener("keydown", event => {
        if (event.defaultPrevented || event.isComposing) return;
        /* The last bound wins: a dialog over a page */
        for (let i = bound.length - 1; i >= 0; --i) {
            const keys = bound[i].keys.find(k => matches(event, k));
            if (!keys) continue;
            /* A key alone ("/", "?") belongs to the field being typed in */
            if (typing(event.target) && !/Ctrl|Alt|^F\d|Escape/.test(keys)) continue;
            event.preventDefault();
            bound[i].run(event);
            return;
        }
    });

    /* One Tab stop for the group, the arrows, Home and End move inside it */
    function roving(container, selector, options) {
        const vertical = options && options.vertical;
        const items = () => x.$$(selector, container).filter(item => !item.disabled && !item.hidden);
        const focusable = current => {
            for (const item of items()) item.tabIndex = item === current ? 0 : -1;
        };
        const all = items();

        focusable(all.find(item => item.matches('[aria-selected="true"], [aria-pressed="true"]')) || all[0]);
        container.addEventListener("focusin", event => {
            if (event.target.matches(selector)) focusable(event.target);
        });
        container.addEventListener("keydown", event => {
            const list = items();
            const at = list.indexOf(event.target);
            if (at < 0 || event.ctrlKey || event.altKey || event.metaKey) return;

            let next = -1;
            if (event.key === (vertical ? "ArrowDown" : "ArrowRight")) next = (at + 1) % list.length;
            else if (event.key === (vertical ? "ArrowUp" : "ArrowLeft")) next = (at + list.length - 1) % list.length;
            else if (event.key === "Home") next = 0;
            else if (event.key === "End") next = list.length - 1;
            if (next < 0) return;
            event.preventDefault();
            list[next].focus();
        });
    }

    /* The list of the shortcuts, in a dialog (needs overlay.js) */
    function help(ids) {
        const rows = (ids || Object.keys((x.design && x.design.shortcuts) || {}))
            .filter(id => keysOf(id).length > 0)
            .map(id => x.h("tr", null,
                x.h("td", { text: x.i18n.t(x.design.shortcuts[id].text) }),
                x.h("td", null, keysOf(id).map(keys => x.h("kbd", { text: keys })))));
        const head = x.h("tr", null, ["shortcut.action", "shortcut.keys"].map(key => x.h("th", { scope: "col" }, x.h("span", { text: x.i18n.t(key) }))));

        return x.modal({
            title: x.i18n.t("shortcut.title"),
            body: x.h("div", { class: "table-wrap" }, x.h("table", { class: "table" }, x.h("thead", null, head), x.h("tbody", null, rows))),
            actions: [{ label: x.i18n.t("action.close"), value: null }],
        });
    }

    x.keys = { matches, bind, roving, help };
})(window.x);
