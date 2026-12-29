// Tests of x.xid.Delivery (plain Java), run by check.sh
package io.github.tsukini22.x.shell;

import io.github.tsukini22.x.xid.Delivery;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public final class DeliveryCheck {
    // ASCII, accent, euro, emoji of 4 bytes, a family of several code points, a combining accent
    private static final String MIXED = "a\u00e9\u20ac\ud83d\ude00\ud83d\udc69\u200d\ud83d\udc67e\u0301\n";
    private static int _failures = 0;

    private DeliveryCheck() {}

    private static void equal(Object expected, Object got, String what) {
        if (expected.equals(got)) return;
        ++_failures;
        System.err.println("FAIL " + what + ": expected '" + expected + "', got '" + got + "'");
    }

    // Carries all there is to carry, the first `lose` acknowledgements lost on the way back
    private static void carry(Delivery.Outbox out, Delivery.Inbox in, List<String> written, int lose) {
        for (Map<String, Object> frame = out.next(); frame != null; frame = out.next()) {
            Map<String, Object> reply = in.receive(frame, written::add);

            if (reply == null || !"x-ack".equals(reply.get("t"))) continue;
            if (lose > 0) --lose;
            else out.acknowledge(reply);
        }
    }

    private static void parts() {
        for (int max = 1; max <= 40; ++max) {
            List<String> parts = Delivery.parts(MIXED, max);

            equal(MIXED, String.join("", parts), "parts of " + max);
            for (String part: parts) equal(false, Character.isHighSurrogate(part.charAt(part.length() - 1)), "pair cut at " + max);
        }
        equal("a\ufffdb", String.join("", Delivery.parts("a\ud800b", 8)), "lone surrogate");
    }

    private static void sizes() {
        for (int length: new int[]{0, 1, 4095, 4097, 32769, 1048576}) {
            Delivery.Outbox out = new Delivery.Outbox();
            Delivery.Inbox in = new Delivery.Inbox();
            List<String> written = new ArrayList<>();
            String text = MIXED.repeat(length / MIXED.length() + 1).substring(0, length);
            String whole = String.join("", Delivery.parts(text, Integer.MAX_VALUE));

            out.push(text);
            carry(out, in, written, 0);
            equal(1, written.size(), "written once, size " + length);
            equal(true, whole.equals(written.get(0)), "whole, size " + length);
            equal(0, out.unsent().size(), "acknowledged, size " + length);
        }
    }

    private static void cuts() {
        Delivery.Outbox out = new Delivery.Outbox();
        Delivery.Inbox in = new Delivery.Inbox();
        List<String> written = new ArrayList<>();
        String text = MIXED.repeat(5000);

        out.push(text);
        in.receive(out.next(), written::add);
        out.reconnected();
        carry(out, in, written, 1);
        equal(1, out.unsent().size(), "acknowledgement lost");
        out.reconnected();
        carry(out, in, written, 0);
        equal(1, written.size(), "nothing written twice");
        equal(true, text.equals(written.get(0)), "whole after a cut");
        equal(0, out.unsent().size(), "acknowledged after all");
    }

    private static void refused() {
        Delivery.Outbox out = new Delivery.Outbox();

        out.push("text");

        Map<String, Object> reply = new Delivery.Inbox().receive(out.next(), data -> {
            throw new IllegalStateException("no window");
        });
        Delivery.Done done = out.acknowledge(reply);

        equal("no window", done.error, "refusal told");
        equal("text", done.data, "text given back");
    }

    private static void delays() {
        Delivery.Backoff backoff = new Delivery.Backoff(100, 350);

        equal(100L, backoff.next(), "first delay");
        equal(200L, backoff.next(), "doubled");
        equal(350L, backoff.next(), "ceiling");
        backoff.reset();
        equal(100L, backoff.next(), "from the start again");
    }

    public static void main(String[] args) {
        parts();
        sizes();
        cuts();
        refused();
        delays();
        if (_failures != 0) System.exit(1);
        System.out.println("delivery: ok");
    }
}
