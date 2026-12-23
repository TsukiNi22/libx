/* libx web: a form of settings, each field told as it changes */
"use strict";

(function (x) {
    /* fields: [{key, label, type: "check"|"choice"|"number"|"text"|"section", value, choices: [{id, label}], min, max, note, check(value) -> error|null}].
       changed(key, value) may return a promise: its rejection is shown under the field */
    function form(fields, changed) {
        const node = x.h("form", { class: "stack", novalidate: true, onsubmit: event => event.preventDefault() });

        for (const field of fields) {
            if (field.type === "section") {
                node.append(x.h("h3", { text: field.label }));
                continue;
            }

            const id = x.uid("field");
            const error = x.h("p", { class: "error", id: `${id}-error`, role: "alert", hidden: true });
            let input;

            if (field.type === "choice") {
                input = x.h("select", { class: "select", id }, field.choices.map(choice => x.h("option", { value: choice.id, text: choice.label })));
                input.value = field.value;
            } else if (field.type === "check") {
                input = x.h("input", { type: "checkbox", id });
                input.checked = Boolean(field.value);
            } else {
                input = x.h("input", { type: field.type === "number" ? "number" : "text", class: "input", id, min: field.min, max: field.max });
                input.value = field.value === undefined || field.value === null ? "" : field.value;
            }
            input.name = field.key;
            input.setAttribute("aria-describedby", `${id}-error`);

            const fail = message => {
                error.textContent = message || "";
                error.hidden = !message;
                if (message) input.setAttribute("aria-invalid", "true");
                else input.removeAttribute("aria-invalid");
            };

            input.addEventListener("change", async () => {
                let value = field.type === "check" ? input.checked : input.value;
                let message = null;

                if (field.type === "number") {
                    value = Number(input.value);
                    const bad = input.value.trim() === "" || !Number.isInteger(value) || (field.min !== undefined && value < field.min) || (field.max !== undefined && value > field.max);
                    if (bad) message = x.i18n.t("settings.invalid", { field: field.label });
                }
                if (!message && field.check) message = field.check(value);
                fail(message);
                if (message) return;
                try {
                    await changed(field.key, value);
                } catch (e) {
                    fail(x.i18n.t("toast.error", { error: e.message || String(e) }));
                }
            });

            node.append(x.h("div", { class: "field" },
                x.h("label", { for: id, text: field.label }),
                input,
                field.note ? x.h("p", { class: "note", text: field.note }) : null,
                error));
        }
        return node;
    }

    x.form = form;
})(window.x);
