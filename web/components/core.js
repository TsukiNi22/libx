/* libx web: DOM helpers every component uses. Classic scripts on window.x, so a page opened from a file works */
"use strict";
window.x = window.x || {};

/* Uncaught errors of the page, from its first script: read by the tests (x::testkit::Browser) */
if (!window.__xErrors) {
    window.__xErrors = [];
    window.addEventListener("error", event => window.__xErrors.push(String(event.message)));
    window.addEventListener("unhandledrejection", event => window.__xErrors.push(String(event.reason)));
}

(function (x) {
    let ids = 0;

    x.$ = (selector, root) => (root || document).querySelector(selector);
    x.$$ = (selector, root) => Array.from((root || document).querySelectorAll(selector));
    x.uid = prefix => `${prefix || "x"}-${++ids}`;

    /* Element from a tag: attributes, "on*" listeners, then children. Texts are never read as HTML */
    x.h = function (tag, attrs, ...children) {
        const node = document.createElement(tag);

        for (const [name, value] of Object.entries(attrs || {})) {
            if (value === undefined || value === null || value === false) continue;
            if (name.startsWith("on")) node.addEventListener(name.slice(2), value);
            else if (name === "class") node.className = value;
            else if (name === "text") node.textContent = value;
            else node.setAttribute(name, value === true ? "" : value);
        }
        for (const child of children.flat()) {
            if (child !== undefined && child !== null && child !== false) node.append(child);
        }
        return node;
    };

    /* localStorage may be refused (private mode, file:): the setting then lives for the page only */
    const memory = new Map();
    x.store = {
        get(key, fallback) {
            try {
                const value = window.localStorage.getItem(key);
                if (value !== null) return value;
            } catch (e) {
                /* kept in memory */
            }
            return memory.has(key) ? memory.get(key) : fallback;
        },
        set(key, value) {
            memory.set(key, value);
            try {
                window.localStorage.setItem(key, value);
            } catch (e) {
                /* kept in memory */
            }
        },
    };

    x.events = function () {
        const listeners = new Set();
        const on = listener => {
            listeners.add(listener);
            return () => listeners.delete(listener);
        };

        on.emit = value => listeners.forEach(listener => listener(value));
        return on;
    };
})(window.x);
