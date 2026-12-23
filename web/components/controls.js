/* libx web: buttons, segmented choices, tabs, the switches of theme and language, copy */
"use strict";

(function (x) {
    function button(text, { kind, onclick, label, title, disabled } = {}) {
        return x.h("button", { type: "button", class: `btn ${kind || ""}`, text, onclick, "aria-label": label, title, disabled });
    }

    /* One pressed button among several. choices: [{id, label}] */
    function segmented(choices, current, chosen, label) {
        const group = x.h("div", { class: "seg", role: "group", "aria-label": label });

        for (const choice of choices) {
            group.append(x.h("button", {
                type: "button",
                "data-choice": choice.id,
                "aria-pressed": String(choice.id === current),
                text: choice.label,
                onclick: () => {
                    for (const other of x.$$("button", group)) other.setAttribute("aria-pressed", String(other.dataset.choice === choice.id));
                    chosen(choice.id);
                },
            }));
        }
        x.keys.roving(group, "button");
        return group;
    }

    /* tabs: [{id, label, panel: Node}]. Returns {node, select(id)} */
    function tabs(list, current, chosen) {
        const bar = x.h("div", { class: "tabs", role: "tablist" });
        const node = x.h("div", null, bar);
        const parts = new Map();

        const select = id => {
            for (const [key, part] of parts) {
                part.tab.setAttribute("aria-selected", String(key === id));
                part.tab.tabIndex = key === id ? 0 : -1;
                part.panel.hidden = key !== id;
            }
            if (chosen) chosen(id);
        };
        for (const tab of list) {
            const tabId = x.uid("tab");
            const panelId = x.uid("panel");
            const head = x.h("button", { type: "button", role: "tab", id: tabId, "aria-controls": panelId, text: tab.label, onclick: () => select(tab.id) });
            const panel = x.h("div", { class: "tab-panel", role: "tabpanel", id: panelId, "aria-labelledby": tabId }, tab.panel);

            bar.append(head);
            node.append(panel);
            parts.set(tab.id, { tab: head, panel });
        }
        select(parts.has(current) ? current : list[0].id);
        x.keys.roving(bar, 'button[role="tab"]');
        return { node, select };
    }

    function themeSwitch(saved) {
        const choices = [["system", "theme.auto"], ["light", "theme.light"], ["dark", "theme.dark"]].map(([id, key]) => ({ id, label: x.i18n.t(key) }));
        const group = segmented(choices, x.theme.mode(), mode => {
            x.theme.set(mode);
            if (saved) saved(mode);
        }, x.i18n.t("theme.label"));

        group.title = x.i18n.t("theme.tooltip");
        return group;
    }

    function languageSwitch(saved) {
        return segmented([{ id: "en", label: "EN" }, { id: "fr", label: "FR" }], x.i18n.lang(), language => {
            x.i18n.set(language);
            if (saved) saved(language);
        }, x.i18n.t("language.label"));
    }

    /* The clipboard API needs HTTPS or localhost: a hidden field does it elsewhere */
    async function write(text) {
        try {
            await navigator.clipboard.writeText(text);
            return true;
        } catch (e) {
            const field = x.h("textarea", { class: "sr-only", readonly: true });
            const before = document.activeElement;

            field.value = text;
            (x.$("dialog[open]") || document.body).append(field);
            field.select();
            const done = document.execCommand("copy");
            field.remove();
            if (before) before.focus();
            return done;
        }
    }

    function copy(text) {
        return button(x.i18n.t("action.copy"), {
            onclick: async () => {
                if (await write(typeof text === "function" ? text() : text)) x.toast(x.i18n.t("action.copied"), "ok");
            },
        });
    }

    Object.assign(x, { button, segmented, tabs, themeSwitch, languageSwitch, copy, writeClipboard: write });
})(window.x);
