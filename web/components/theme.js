/* libx web: light, dark or the one of the system (data-theme on <html>, see tokens.css) */
"use strict";

(function (x) {
    const changed = x.events();
    const dark = window.matchMedia ? window.matchMedia("(prefers-color-scheme: dark)") : null;
    let mode = x.store.get("x.theme", "system");

    const resolved = () => (mode === "light" || mode === "dark" ? mode : dark && dark.matches ? "dark" : "light");

    function apply() {
        const root = document.documentElement;

        if (mode === "light" || mode === "dark") root.dataset.theme = mode;
        else delete root.dataset.theme;
        const meta = x.$('meta[name="theme-color"]');
        if (meta) meta.content = getComputedStyle(root).getPropertyValue("--surface").trim();
    }

    function set(value) {
        mode = value === "light" || value === "dark" ? value : "system";
        x.store.set("x.theme", mode);
        apply();
        changed.emit(resolved());
    }

    if (dark && dark.addEventListener) {
        dark.addEventListener("change", () => {
            if (mode !== "system") return;
            apply();
            changed.emit(resolved());
        });
    }
    apply();
    x.theme = { set, mode: () => mode, resolved, onChange: changed };
})(window.x);
