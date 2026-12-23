/* libx web: texts in English and French, the common ones of design/ and the ones of the application */
"use strict";

(function (x) {
    const texts = Object.assign({}, (x.design && x.design.texts) || {});
    const changed = x.events();
    let setting = x.store.get("x.language", "auto");

    const system = () => (/^fr\b/i.test(navigator.language || "") ? "fr" : "en");
    const lang = () => (setting === "en" || setting === "fr" ? setting : system());

    const fill = (text, values) => text.replace(/\{([A-Za-z0-9_-]+)\}/g, (place, name) => (values && name in values ? String(values[name]) : place));

    function t(key, values) {
        const entry = texts[key];
        const text = entry && entry[lang()];

        return text ? fill(text, values) : `⟦${key}⟧`;
    }

    /* "<key>.one" / "<key>.other": French keeps the singular for 0 */
    function tn(key, n, values) {
        const one = n === 1 || (n === 0 && lang() === "fr");

        return t(`${key}.${one ? "one" : "other"}`, Object.assign({ n }, values));
    }

    function register(more) {
        for (const [key, entry] of Object.entries(more)) {
            if (!entry || typeof entry.en !== "string" || typeof entry.fr !== "string") throw new TypeError(`x.i18n: "${key}" needs "en" and "fr"`);
            texts[key] = entry;
        }
    }

    /* The elements of the page marked data-i18n (text), data-i18n-title, data-i18n-label, data-i18n-placeholder */
    function apply(root) {
        const scope = root || document;
        const marks = [["data-i18n", null], ["data-i18n-title", "title"], ["data-i18n-label", "aria-label"], ["data-i18n-placeholder", "placeholder"]];

        for (const [mark, attribute] of marks) {
            for (const node of x.$$(`[${mark}]`, scope)) {
                const text = t(node.getAttribute(mark));
                if (attribute === null) node.textContent = text;
                else node.setAttribute(attribute, text);
            }
        }
        document.documentElement.lang = lang();
    }

    function set(value) {
        setting = value === "en" || value === "fr" ? value : "auto";
        x.store.set("x.language", setting);
        apply();
        changed.emit(lang());
    }

    x.i18n = { t, tn, register, apply, set, lang, setting: () => setting, onChange: changed, has: key => key in texts };
})(window.x);
