/* libx web: dialogs, menus, progress bars and toasts */
"use strict";

(function (x) {
    /* A modal <dialog>: the focus stays inside, Escape closes, the focus goes back where it was.
       actions: [{label, value, kind, focus, run}]. Resolves the value of the action, null when dismissed.
       run: awaited first, the dialog stays open meanwhile and after a thrown error, written inside */
    function modal({ title, body, actions }) {
        return new Promise(resolve => {
            const before = document.activeElement;
            const id = x.uid("modal");
            const dialog = x.h("dialog", { class: "modal", "aria-labelledby": id });
            const failure = x.h("div", { class: "callout danger", role: "alert", hidden: true });
            let result = null;
            let busy = false;

            const act = async (action, pressed) => {
                if (busy) return;
                if (action.run) {
                    busy = true;
                    failure.hidden = true;
                    for (const button of buttons) button.disabled = true;
                    try {
                        await action.run();
                    } catch (error) {
                        failure.textContent = (error && error.message) || String(error);
                        failure.hidden = false;
                        return;
                    } finally {
                        busy = false;
                        for (const button of buttons) button.disabled = false;
                        pressed.focus();
                    }
                }
                result = action.value;
                dialog.close();
            };
            const buttons = (actions || []).map(action => x.h("button", {
                type: "button",
                class: `btn ${action.kind || ""}`,
                text: action.label,
                autofocus: action.focus,
                onclick: event => act(action, event.currentTarget),
            }));
            dialog.append(
                x.h("div", { class: "modal-head" }, x.h("h2", { id, text: title })),
                x.h("div", { class: "modal-body" }, typeof body === "string" ? x.h("p", { text: body }) : body, failure),
                x.h("div", { class: "modal-actions" }, buttons),
            );
            dialog.addEventListener("close", () => {
                dialog.remove();
                if (before && before.isConnected) before.focus();
                resolve(result);
            });
            /* Escape does not leave an action under way */
            dialog.addEventListener("cancel", event => {
                if (busy) event.preventDefault();
            });
            /* Nothing of the page behind reacts to the keys */
            dialog.addEventListener("keydown", event => {
                if (event.key === "Escape") event.stopPropagation();
            });
            document.body.append(dialog);
            dialog.showModal();
        });
    }

    /* danger: Cancel has the focus */
    function confirm({ title, text, danger }) {
        return modal({
            title,
            body: text,
            actions: [
                { label: x.i18n.t("action.cancel"), value: false, focus: danger },
                { label: x.i18n.t("action.confirm"), value: true, kind: danger ? "danger" : "primary", focus: !danger },
            ],
        }).then(value => value === true);
    }

    /* items: [{label, run, danger, disabled, hint}] under `anchor` */
    function menu(anchor, items) {
        const list = x.h("ul", { class: "menu", role: "menu", "aria-label": anchor.getAttribute("aria-label") || anchor.textContent.trim() || x.i18n.t("menu.label") });
        const close = focus => {
            list.remove();
            anchor.setAttribute("aria-expanded", "false");
            document.removeEventListener("pointerdown", outside, true);
            window.removeEventListener("resize", leave);
            if (focus) anchor.focus();
        };
        const outside = event => {
            if (!list.contains(event.target) && !anchor.contains(event.target)) close(false);
        };
        const leave = () => close(false);

        for (const item of items) {
            list.append(x.h("li", { role: "none" }, x.h("button", {
                type: "button",
                role: "menuitem",
                class: item.danger ? "danger" : "",
                disabled: item.disabled,
                onclick: () => {
                    close(true);
                    item.run();
                },
            }, x.h("span", { text: item.label }), item.hint ? x.h("span", { class: "muted", text: item.hint }) : null)));
        }
        list.addEventListener("keydown", event => {
            if (event.key === "Escape" || event.key === "Tab") {
                event.preventDefault();
                event.stopPropagation();
                close(true);
            }
        });
        document.body.append(list);

        const box = anchor.getBoundingClientRect();
        const below = box.bottom + list.offsetHeight + 4 <= window.innerHeight;
        list.style.left = `${Math.max(4, Math.min(box.left, window.innerWidth - list.offsetWidth - 4))}px`;
        list.style.top = `${below ? box.bottom + 4 : Math.max(4, box.top - list.offsetHeight - 4)}px`;

        anchor.setAttribute("aria-expanded", "true");
        x.keys.roving(list, 'button[role="menuitem"]', { vertical: true });
        const first = x.$("button:not(:disabled)", list);
        if (first) first.focus();
        document.addEventListener("pointerdown", outside, true);
        window.addEventListener("resize", leave);
        return close;
    }

    /* A task under way: {node, set(done, total, text)}. total 0: not known; without text, the percentage */
    function progress(label) {
        const bar = x.h("progress", { class: "progress-bar", "aria-label": label });
        const said = x.h("span", { class: "muted" });

        return {
            node: x.h("div", { class: "progress" }, x.h("span", { text: label }), said, bar),
            set(done, total, text) {
                const reached = Math.max(0, Math.min(done, total));

                if (total > 0) {
                    bar.max = total;
                    bar.value = reached;
                } else {
                    bar.removeAttribute("value");
                }
                said.textContent = text || (total > 0 ? `${Math.floor((100 * reached) / total)} %` : "");
            },
        };
    }

    /* A short message, read by the screen readers: the region exists before its content */
    let region = null;
    function toasts() {
        if (!region || !region.isConnected) {
            region = x.h("div", { class: "toasts", role: "status", "aria-live": "polite" });
            document.body.append(region);
        }
        return region;
    }

    function toast(text, tone, milliseconds) {
        const node = x.h("div", { class: `toast ${tone || ""}`, text });

        toasts().append(node);
        setTimeout(() => node.remove(), milliseconds || 3500);
        return node;
    }

    document.addEventListener("DOMContentLoaded", toasts);
    x.modal = modal;
    x.confirm = confirm;
    x.menu = menu;
    x.progress = progress;
    x.toast = toast;
})(window.x);
