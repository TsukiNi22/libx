/* libx web: sending which is told. x.delivery.open(): a WebSocket which connects again by itself, and messages
 * delivered only once the other side says it wrote them, never twice. The other side is x::app::Inbox / Outbox
 * (x/app/delivery.hpp, same messages): it must answer {"t":"x-ping"}, which x::app::Inbox does
 *
 *   const link = x.delivery.open({url: "/socket", onState: (state) => {...}, onMessage: text => {...}});
 *   await link.send(field.value);   // resolves once written there: only then empty the field
 */
"use strict";
window.x = window.x || {};

(function (x) {
    const PART = 32 * 1024;           // bytes of text of one part
    const MESSAGE = 8 * 1024 * 1024;  // of one message
    const QUEUED = 32 * 1024 * 1024;  // of all the messages not acknowledged yet
    const SENDERS = 64;               // senders an inbox remembers
    const BUFFERED = 1024 * 1024;     // written to the socket and not gone, at most

    // Bytes of one character of the string (a code point) once in UTF-8
    const width = code => code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;

    /* Parts of `max` bytes of UTF-8 at most, never cut inside a character; a lone surrogate is replaced by U+FFFD */
    const parts = (text, max) => {
        const list = [];
        let part = "";
        let size = 0;
        let total = 0;

        for (const character of String(text)) {
            const code = character.codePointAt(0);
            const whole = code >= 0xD800 && code <= 0xDFFF ? "\uFFFD" : character;
            const bytes = width(whole.codePointAt(0));

            if (size + bytes > max && part) {
                list.push(part);
                part = "";
                size = 0;
            }
            part += whole;
            size += bytes;
            total += bytes;
        }
        list.push(part);
        return {list, bytes: total};
    };

    const name = () => Array.from(window.crypto.getRandomValues(new Uint8Array(16)),
        byte => byte.toString(16).padStart(2, "0")).join("");

    /* Delay before each try to connect again: doubled each time, up to a ceiling */
    const backoff = (first = 500, most = 30000) => {
        let delay = first;
        return {
            next() {
                const now = delay;
                delay = Math.min(delay * 2, most);
                return now;
            },
            reset() {
                delay = first;
            },
        };
    };

    /* The sending side: a message is kept until acknowledged. push() gives its number, next() what to write */
    const outbox = (options = {}) => {
        const sender = name();
        let items = [];
        let number = 0;
        let queued = 0;
        let item = 0;
        let part = 0;

        return {
            push(text) {
                const cut = parts(text, options.part || PART);

                if (cut.bytes > (options.message || MESSAGE) || cut.bytes > (options.queued || QUEUED) - queued) {
                    throw new RangeError("too much to send");
                }
                queued += cut.bytes;
                items.push({number: ++number, text: String(text), parts: cut.list, bytes: cut.bytes});
                return number;
            },
            next() {
                if (item >= items.length) return null;
                const current = items[item];
                const frame = {t: "x-msg", s: sender, n: current.number, p: part, data: current.parts[part]};

                if (++part >= current.parts.length) {
                    frame.end = true;
                    ++item;
                    part = 0;
                }
                return frame;
            },
            acknowledge(received) {
                if (!received || received.t !== "x-ack" || received.s !== sender) return null;
                const index = items.findIndex(kept => kept.number === received.n);

                if (index < 0) return null;
                const [done] = items.splice(index, 1);
                queued -= done.bytes;
                if (index < item) --item;
                else if (index === item) part = 0;
                return {number: done.number, data: done.text, error: received.error || ""};
            },
            reconnected() {
                item = 0;
                part = 0;
            },
            unsent: () => items.map(kept => kept.text),
            pending: () => items.length,
        };
    };

    /* The receiving side: `write` (may return a promise) is called once per message, whole. One receive at a time */
    const inbox = (options = {}) => {
        const senders = new Map(); // the last heard is the last of the map

        return {
            async receive(received, write) {
                if (!received || typeof received !== "object") return null;
                if (received.t === "x-ping") return {t: "x-pong"};
                const {t, s, n, p, data, end} = received;
                if (t !== "x-msg" || typeof s !== "string" || !s || !(n > 0) || typeof data !== "string") return null;

                const sender = senders.get(s) || {written: 0, number: 0, part: 0, data: [], bytes: 0};
                senders.delete(s);
                senders.set(s, sender);
                if (senders.size > SENDERS) senders.delete(senders.keys().next().value);

                const reply = {t: "x-ack", s, n};
                const forget = () => {
                    sender.number = 0;
                    sender.data = [];
                    sender.bytes = 0;
                };

                if (n <= sender.written) return end ? reply : {t: "x-pong"};
                if (p === 0) {
                    forget();
                    sender.number = n;
                    sender.part = 0;
                }
                if (n !== sender.number || p !== sender.part) return null; // a part missing: it is written again
                sender.data.push(data);
                sender.bytes += parts(data, Infinity).bytes;
                if (sender.bytes > (options.message || MESSAGE)) {
                    forget();
                    return {...reply, error: "too long"};
                }
                ++sender.part;
                if (!end) return {t: "x-pong"};
                const text = sender.data.join("");
                forget();
                try {
                    await write(text);
                    sender.written = n;
                } catch (error) {
                    reply.error = String((error && error.message) || error || "failed");
                }
                return reply;
            },
        };
    };

    /*
     * A connection which lives as long as the page: options.url (text or function), onState(state, delay) with
     * "connecting", "online", "waiting" (next try in `delay` ms) or "closed", onMessage(text) for what the other side
     * sends this way, onData(object) for the rest, timeout (ms without a word: the connection is taken for dead),
     * socket(url) to make the WebSocket
     */
    const open = options => {
        const out = outbox(options);
        const into = inbox(options);
        const waiting = new Map(); // number: {resolve, reject}
        const delays = backoff(options.first, options.most);
        const timeout = options.timeout || 10000;
        const listeners = [];
        let socket = null;
        let state = "closed";
        let heard = 0;
        let retry = 0;
        let beat = 0;
        let later = 0;
        let writing = Promise.resolve();
        let closed = false;

        const tell = (next, delay) => {
            state = next;
            if (options.onState) options.onState(next, delay);
        };
        const online = () => socket !== null && socket.readyState === 1;
        const post = object => {
            if (!online()) return false;
            socket.send(JSON.stringify(object));
            return true;
        };
        const pump = () => {
            clearTimeout(later);
            while (online()) {
                if (socket.bufferedAmount > BUFFERED) {
                    later = setTimeout(pump, 20);
                    return;
                }
                const frame = out.next();
                if (!frame) return;
                post(frame);
            }
        };
        const settle = delivery => {
            const promise = waiting.get(delivery.number);
            waiting.delete(delivery.number);
            if (!promise) return;
            if (delivery.error) promise.reject(new Error(delivery.error));
            else promise.resolve();
        };
        const receive = event => {
            let received;

            heard = Date.now();
            delays.reset();
            try {
                received = JSON.parse(event.data);
            } catch (e) {
                return;
            }
            if (!received || typeof received.t !== "string" || !received.t.startsWith("x-")) {
                if (options.onData) options.onData(received);
                return;
            }
            const delivery = out.acknowledge(received);
            if (delivery) settle(delivery);
            if (received.t === "x-msg" || received.t === "x-ping") {
                const from = socket;
                writing = writing.then(() => into.receive(received, options.onMessage || (() => {
                    throw new Error("nothing reads here");
                }))).then(reply => {
                    // On a new connection the message comes again, and is answered there
                    if (reply && from === socket) post(reply);
                });
            }
        };
        /* The socket is left, at once: a dead one may take minutes to say it is closed */
        const drop = () => {
            if (!socket) return;
            const left = socket;
            socket = null;
            left.onopen = left.onmessage = left.onclose = left.onerror = null;
            clearInterval(beat);
            clearTimeout(later);
            left.close();
        };
        const again = () => {
            drop();
            if (closed) return;
            const delay = delays.next();
            clearTimeout(retry);
            retry = setTimeout(connect, delay);
            tell("waiting", delay);
        };
        function connect() {
            clearTimeout(retry);
            drop();
            tell("connecting");
            let url = typeof options.url === "function" ? options.url() : options.url;
            try {
                if (options.socket) socket = options.socket(url);
                else {
                    url = new URL(url, window.location.href);
                    url.protocol = url.protocol.replace("http", "ws");
                    socket = new window.WebSocket(url);
                }
            } catch (e) {
                again();
                return;
            }
            heard = Date.now();
            socket.onopen = () => {
                heard = Date.now();
                out.reconnected();
                tell("online");
                post({t: "x-ping"});
                pump();
            };
            socket.onmessage = receive;
            socket.onclose = again;
            socket.onerror = again;
            // Also gives up on a connection which never opens
            beat = setInterval(() => {
                if (Date.now() - heard >= timeout) again();
                else post({t: "x-ping"});
            }, timeout / 3);
        }
        /* Back from sleep, another network: a few seconds to answer, or a new connection now */
        const wake = () => {
            if (closed || (window.document && window.document.visibilityState === "hidden")) return;
            delays.reset();
            if (online()) {
                heard = Math.min(heard, Date.now() - timeout + 3000);
                post({t: "x-ping"});
            } else if (state === "waiting") {
                connect();
            }
        };
        const listen = (target, type, listener) => {
            if (!target || !target.addEventListener) return;
            target.addEventListener(type, listener);
            listeners.push(() => target.removeEventListener(type, listener));
        };

        listen(window, "online", wake);
        listen(window, "pageshow", wake);
        listen(window.document, "visibilitychange", wake);
        connect();

        return {
            /* Resolves once written by the other side, rejects when it refused it; waits as long as needed */
            send(text) {
                return new Promise((resolve, reject) => {
                    if (closed) throw new Error("closed");
                    waiting.set(out.push(text), {resolve, reject});
                    pump();
                });
            },
            post,
            unsent: out.unsent,
            state: () => state,
            /* Forgets what waits: its promises are rejected */
            close() {
                closed = true;
                clearTimeout(retry);
                drop();
                for (const remove of listeners.splice(0)) remove();
                for (const promise of waiting.values()) promise.reject(new Error("closed"));
                waiting.clear();
                tell("closed");
            },
        };
    };

    x.delivery = {parts: (text, max) => parts(text, max).list, backoff, outbox, inbox, open};
})(window.x);
