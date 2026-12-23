/* libx web: the pairing code, the paired devices and the field where a code is typed. Nothing secret is made here */
"use strict";

(function (x) {
    /* Returns {node, setCode(code, qrUrl, seconds), setDevices([{id, name, lastSeen}])}. revoke(id) is asked first */
    function pairing({ renew, revoke }) {
        const code = x.h("output", { class: "code-big", "aria-label": x.i18n.t("pairing.code"), hidden: true });
        const qr = x.h("img", { class: "qr", alt: x.i18n.t("pairing.qr"), hidden: true });
        const left = x.h("p", { class: "muted", role: "timer" });
        const list = x.h("div", { class: "stack" });
        const count = x.h("span", { class: "badge" });
        let timer = 0;

        function setCode(value, qrUrl, seconds) {
            const until = Date.now() + seconds * 1000;

            clearInterval(timer);
            code.textContent = value || "";
            code.hidden = !value;
            code.classList.remove("off");
            qr.hidden = !value || !qrUrl;
            if (qrUrl) qr.src = qrUrl;
            left.textContent = "";
            if (!value) return;

            const tick = () => {
                const remaining = Math.ceil((until - Date.now()) / 1000);
                /* Also stopped once the page is gone from the document */
                if (remaining > 0 && node.isConnected) {
                    left.textContent = x.i18n.t("pairing.expires", { seconds: remaining });
                    return;
                }
                clearInterval(timer);
                if (remaining > 0) return;
                code.classList.add("off");
                qr.hidden = true;
                left.textContent = x.i18n.t("pairing.expired");
            };
            timer = setInterval(tick, 1000);
            left.textContent = x.i18n.t("pairing.expires", { seconds: Math.max(0, Math.ceil(seconds)) });
        }

        function setDevices(devices) {
            count.textContent = x.i18n.tn("devices.count", devices.length);
            if (devices.length === 0) {
                list.replaceChildren(x.h("p", { class: "empty", text: x.i18n.t("devices.empty") }));
                return;
            }
            list.replaceChildren(x.table({
                label: x.i18n.t("devices.title"),
                columns: [
                    { key: "name", label: x.i18n.t("devices.name") },
                    { key: "lastSeen", label: x.i18n.t("devices.last-seen") },
                    {
                        key: "id",
                        label: "",
                        sort: false,
                        render: device => x.button(x.i18n.t("devices.revoke"), {
                            kind: "danger",
                            label: `${x.i18n.t("devices.revoke")} ${device.name}`,
                            onclick: async () => {
                                const sure = await x.confirm({ title: x.i18n.t("devices.revoke"), text: x.i18n.t("devices.revoke.ask", { name: device.name }), danger: true });
                                if (sure && revoke) revoke(device.id);
                            },
                        }),
                    },
                ],
                rows: devices,
            }).node);
        }

        const node = x.h("div", { class: "stack" },
            x.h("section", { class: "card" },
                x.h("div", { class: "card-head" }, x.h("h2", { text: x.i18n.t("pairing.title") })),
                x.h("div", { class: "card-body" },
                    x.h("p", { class: "muted", text: x.i18n.t("pairing.scan") }),
                    qr, code, left,
                    x.h("div", { class: "row" }, x.button(x.i18n.t("pairing.renew"), { onclick: () => renew && renew() })))),
            x.h("section", { class: "card" },
                x.h("div", { class: "card-head" }, x.h("h2", { text: x.i18n.t("devices.title") }), count),
                x.h("div", { class: "card-body" }, list)));

        setDevices([]);
        return { node, setCode, setDevices };
    }

    /* The other side: the code shown by the host is typed. submit(code) may reject: its message is shown */
    function pairEntry(submit) {
        const id = x.uid("code");
        const input = x.h("input", { class: "input code-input", id, autocomplete: "one-time-code", autocapitalize: "characters", spellcheck: "false", required: true, "aria-describedby": `${id}-error` });
        const error = x.h("p", { class: "danger", id: `${id}-error`, role: "alert", hidden: true });
        const send = x.h("button", { type: "submit", class: "btn primary", text: x.i18n.t("pairing.connect") });

        return x.h("form", {
            class: "stack",
            onsubmit: async event => {
                event.preventDefault();
                const value = input.value.trim();
                if (!value) {
                    input.focus();
                    return;
                }
                send.disabled = true;
                error.hidden = true;
                try {
                    await submit(value);
                } catch (e) {
                    error.textContent = e.message || x.i18n.t("pairing.refused");
                    error.hidden = false;
                    input.select();
                } finally {
                    send.disabled = false;
                }
            },
        }, x.h("label", { for: id, text: x.i18n.t("pairing.enter") }), input, error, send);
    }

    x.pairing = pairing;
    x.pairEntry = pairEntry;
})(window.x);
