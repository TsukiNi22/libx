/* Tests of web/components/delivery.js: node delivery.test.js <delivery.js> */
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");

const listeners = new Map();
global.window = {
    crypto: require("node:crypto").webcrypto,
    addEventListener: (type, listener) => listeners.set(type, listener),
    removeEventListener: type => listeners.delete(type),
};
vm.runInThisContext(fs.readFileSync(process.argv[2], "utf8"));
const delivery = global.window.x.delivery;

// ASCII, accent, euro, emoji of 4 bytes, a family of several code points, a combining accent
const MIXED = "a\u00E9\u20AC\u{1F600}\u{1F469}\u200D\u{1F467}e\u0301\n";
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));
const size = text => Buffer.byteLength(text, "utf8");

/* A server with its inbox, and sockets to it which may be cut */
const server = () => {
    const into = delivery.inbox();
    const world = {written: [], sockets: [], refuse: false, down: false, silent: false};

    world.socket = () => {
        const socket = {readyState: 0, bufferedAmount: 0, onopen: null, onmessage: null, onclose: null, onerror: null};
        const dead = world.silent; // a silent connection never comes back: only a new one does
        let chain = Promise.resolve();

        socket.cut = () => {
            socket.readyState = 3;
            if (socket.onclose) socket.onclose();
        };
        socket.close = () => {
            socket.readyState = 3;
        };
        socket.answer = object => {
            if (socket.readyState === 1 && socket.onmessage) socket.onmessage({data: JSON.stringify(object)});
        };
        socket.send = data => {
            chain = chain.then(async () => {
                if (socket.readyState !== 1 || dead) return;
                const reply = await into.receive(JSON.parse(data), text => {
                    if (world.refuse) throw new Error("no window");
                    world.written.push(text);
                });
                if (reply) setTimeout(() => socket.answer(reply), 1);
            });
        };
        world.sockets.push(socket);
        setTimeout(() => {
            if (world.down) return socket.cut();
            socket.readyState = 1;
            socket.onopen && socket.onopen();
        }, 1);
        return socket;
    };
    return world;
};

const tests = {
    async "parts never cut a character"() {
        for (let max = 1; max <= size(MIXED) + 1; ++max) {
            const parts = delivery.parts(MIXED, max);
            assert.equal(parts.join(""), MIXED);
            for (const part of parts) {
                assert.ok(part.isWellFormed ? part.isWellFormed() : true);
                assert.ok(size(part) <= Math.max(max, 4));
            }
        }
        assert.equal(delivery.parts("a\uD800b", 8).join(""), "a\uFFFDb");
    },
    async "every size arrives whole"() {
        const world = server();
        const link = delivery.open({url: "x", socket: world.socket});
        const sent = [0, 1, 4095, 4097, 32769, 1048576].map(length => MIXED.repeat(length / MIXED.length + 1).slice(0, length));
        const whole = sent.map(text => delivery.parts(text, Infinity)[0]);

        await Promise.all(sent.map(text => link.send(text)));
        assert.deepEqual(world.written, whole);
        assert.deepEqual(link.unsent(), []);
        link.close();
    },
    async "a cut loses nothing and writes nothing twice"() {
        const world = server();
        const states = [];
        const link = delivery.open({url: "x", socket: world.socket, first: 5, part: 8, onState: state => states.push(state)});
        const sent = link.send(MIXED.repeat(20));

        await sleep(2);
        world.sockets[0].cut();
        await sent;
        await link.send("after");
        assert.deepEqual(world.written, [MIXED.repeat(20), "after"]);
        assert.ok(states.includes("waiting"));
        link.close();
    },
    async "a silent connection is replaced"() {
        const world = server();
        world.silent = true;
        const link = delivery.open({url: "x", socket: world.socket, first: 5, timeout: 30});
        let done = false;
        const sent = link.send("kept").then(() => (done = true));

        await sleep(60);
        assert.equal(done, false);
        assert.deepEqual(link.unsent(), ["kept"]);
        assert.ok(world.sockets.length > 1);
        world.silent = false;
        await sent;
        assert.deepEqual(world.written, ["kept"]);
        link.close();
    },
    async "what cannot be written is told"() {
        const world = server();
        world.refuse = true;
        const link = delivery.open({url: "x", socket: world.socket});

        await assert.rejects(link.send("text"), /no window/);
        assert.deepEqual(link.unsent(), []);
        link.close();
        await assert.rejects(link.send("late"), /closed/);
    },
    async "the other side sends too"() {
        const world = server();
        const written = [];
        const link = delivery.open({url: "x", socket: world.socket, onMessage: text => written.push(text)});
        const out = delivery.outbox({part: 4});

        await sleep(5);
        out.push(MIXED);
        for (let frame = out.next(); frame; frame = out.next()) world.sockets[0].answer(frame);
        await sleep(5);
        assert.deepEqual(written, [MIXED]);
        link.close();
    },
};

(async () => {
    let failed = 0;

    for (const [name, test] of Object.entries(tests)) {
        const limit = setTimeout(() => {
            console.error(`FAIL ${name}: no end`);
            process.exit(1);
        }, 10000);
        try {
            await test();
            console.log(`ok ${name}`);
        } catch (error) {
            ++failed;
            console.error(`FAIL ${name}: ${error.stack}`);
        }
        clearTimeout(limit);
    }
    process.exit(failed ? 1 : 0);
})();
