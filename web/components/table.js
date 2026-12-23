/* libx web: a table that sorts and filters */
"use strict";

(function (x) {
    /* columns: [{key, label, sort: false, value(row), render(row) -> Node|string}]. Returns {node, set(rows)} */
    function table({ columns, rows, search, empty, label }) {
        let all = rows || [];
        let sorted = null; // {column, direction}
        let filter = "";

        const valueOf = (column, row) => (column.value ? column.value(row) : row[column.key]);
        const text = value => (value === undefined || value === null ? "" : String(value));
        const body = x.h("tbody");
        const count = x.h("p", { class: "muted", role: "status" });
        const heads = columns.map(column => {
            const head = x.h("th", { scope: "col" });

            if (column.sort === false) {
                head.append(x.h("span", { text: column.label }));
                return head;
            }
            head.append(x.h("button", {
                type: "button",
                text: column.label,
                title: x.i18n.t("table.sort", { column: column.label }),
                onclick: () => {
                    const direction = sorted && sorted.column === column && sorted.direction === 1 ? -1 : 1;

                    sorted = { column, direction };
                    for (const other of heads) other.removeAttribute("aria-sort");
                    head.setAttribute("aria-sort", direction === 1 ? "ascending" : "descending");
                    draw();
                },
            }));
            return head;
        });

        function shown() {
            const needle = filter.trim().toLocaleLowerCase();
            const kept = needle ? all.filter(row => columns.some(column => text(valueOf(column, row)).toLocaleLowerCase().includes(needle))) : all.slice();

            if (sorted) {
                const collator = new Intl.Collator(x.i18n.lang(), { numeric: true, sensitivity: "base" });
                kept.sort((a, b) => sorted.direction * collator.compare(text(valueOf(sorted.column, a)), text(valueOf(sorted.column, b))));
            }
            return kept;
        }

        function draw() {
            const kept = shown();

            body.replaceChildren(...kept.map(row => x.h("tr", null, columns.map(column => x.h("td", null, column.render ? column.render(row) : text(valueOf(column, row)))))));
            if (kept.length === 0) body.append(x.h("tr", null, x.h("td", { class: "empty", colspan: columns.length, text: empty || x.i18n.t("table.empty") })));
            count.textContent = x.i18n.tn("table.count", kept.length);
        }

        const node = x.h("div", { class: "stack" });
        if (search) {
            node.append(x.h("input", {
                type: "search",
                class: "input",
                placeholder: x.i18n.t("table.search"),
                "aria-label": x.i18n.t("table.search"),
                "data-search": true,
                oninput: event => {
                    filter = event.target.value;
                    draw();
                },
            }));
        }
        node.append(x.h("div", { class: "table-wrap" }, x.h("table", { class: "table", "aria-label": label }, x.h("thead", null, x.h("tr", null, heads)), body)), count);
        draw();
        return {
            node,
            set(next) {
                all = next;
                draw();
            },
        };
    }

    x.table = table;
})(window.x);
