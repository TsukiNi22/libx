/* libx web: what every page needs once loaded: texts applied, menu of a small screen, tooltips of a touch screen */
"use strict";

(function (x) {
    /* A touch screen shows a title on a long press and keeps it: the name stays, the tooltip goes */
    function tipsOff(root) {
        if (!window.matchMedia || !window.matchMedia("(pointer: coarse)").matches) return;
        for (const node of x.$$("[title]", root)) {
            if (!node.hasAttribute("aria-label") && !node.textContent.trim()) node.setAttribute("aria-label", node.title);
            node.removeAttribute("title");
        }
    }

    /* .menu-toggle opens the .sidebar over the page; Escape or a choice closes it */
    function sidebar() {
        const toggle = x.$(".menu-toggle");
        const side = x.$(".sidebar");
        if (!toggle || !side) return;

        const open = value => {
            side.classList.toggle("open", value);
            toggle.setAttribute("aria-expanded", String(value));
        };
        open(false);
        toggle.addEventListener("click", () => {
            open(!side.classList.contains("open"));
            const first = x.$("a, button", side);
            if (first && side.classList.contains("open")) first.focus();
        });
        side.addEventListener("click", event => {
            if (event.target.closest("a, button")) open(false);
        });
        document.addEventListener("keydown", event => {
            if (event.key !== "Escape" || !side.classList.contains("open")) return;
            open(false);
            toggle.focus();
        });
    }

    function start() {
        x.i18n.apply();
        sidebar();
        x.keys.bind("search", () => {
            const field = x.$("[data-search]");
            if (field) field.focus();
        });
        x.keys.bind("theme", () => x.theme.set(x.theme.resolved() === "dark" ? "light" : "dark"));
        tipsOff(document);
        new MutationObserver(records => {
            for (const record of records) {
                for (const node of record.addedNodes) {
                    if (node.nodeType === Node.ELEMENT_NODE) tipsOff(node);
                }
            }
        }).observe(document.body, { childList: true, subtree: true });
    }

    if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", start);
    else start();
    x.tipsOff = tipsOff;
})(window.x);
