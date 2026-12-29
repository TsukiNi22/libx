/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file Delivery.java

File Description:
##  Sending which is told: messages acknowledged once written, sent again after a cut, never twice
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/*
 * The phone side of x::app::Outbox / Inbox (x/app/delivery.hpp of libx, same messages). An object to send is a Map:
 * session.send(new JSONObject(outbox.next())); a received one comes from Session.fields(message)
 * Plain Java: nothing of Android, nothing of org.json
 */
public final class Delivery {
    public static final int PART = 32 * 1024;           // bytes of UTF-8 of one part: fits a frame once escaped
    public static final int MESSAGE = 8 * 1024 * 1024;  // of one message
    public static final int QUEUED = 32 * 1024 * 1024;  // of all the messages not acknowledged yet
    private static final int SENDERS = 64;              // senders an Inbox remembers

    private Delivery() {}

    private static int width(int code) {
        return code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
    }

    // Parts of `max` bytes of UTF-8 at most, never cut inside a character (nor a surrogate pair); a lone surrogate is
    // replaced by U+FFFD. An empty text is one empty part
    public static List<String> parts(String text, int max) {
        List<String> parts = new ArrayList<>();
        StringBuilder part = new StringBuilder();
        int size = 0;

        for (int i = 0; i < text.length();) {
            int code = text.codePointAt(i);

            i += Character.charCount(code);
            if (code >= 0xD800 && code <= 0xDFFF) code = 0xFFFD;
            if (size + width(code) > max && part.length() > 0) {
                parts.add(part.toString());
                part.setLength(0);
                size = 0;
            }
            part.appendCodePoint(code);
            size += width(code);
        }
        parts.add(part.toString());
        return parts;
    }

    private static int bytes(String text) {
        int size = 0;

        for (int i = 0; i < text.length();) {
            int code = text.codePointAt(i);

            i += Character.charCount(code);
            size += width(code >= 0xD800 && code <= 0xDFFF ? 0xFFFD : code);
        }
        return size;
    }

    private static String text(Map<String, ?> object, String key) {
        Object value = object.get(key);

        return value instanceof String ? (String) value : "";
    }

    // -1 when it is not a whole number
    private static long number(Map<String, ?> object, String key) {
        Object value = object.get(key);

        return value instanceof Integer || value instanceof Long ? ((Number) value).longValue() : -1;
    }

    private static Map<String, Object> object(String type) {
        Map<String, Object> object = new HashMap<>();

        object.put("t", type);
        return object;
    }

    // The delay before each try to connect again, in milliseconds: doubled each time, up to a ceiling
    public static final class Backoff {
        private final long _first;
        private final long _most;
        private long _next;

        public Backoff(long first, long most) {
            this._first = Math.min(first, most);
            this._most = most;
            this._next = this._first;
        }

        public synchronized long next() {
            long delay = this._next;

            this._next = Math.min(delay * 2, this._most);
            return delay;
        }

        // Connected, or the network changed
        public synchronized void reset() {
            this._next = this._first;
        }
    }

    // What became of one message
    public static final class Done {
        public final long number;
        public final String data;  // to give it back to its field when refused
        public final String error; // empty: received and written

        Done(long number, String data, String error) {
            this.number = number;
            this.data = data;
            this.error = error;
        }
    }

    private static final class Item {
        final long number;
        final String data;
        final List<String> parts;
        final int bytes;

        Item(long number, String data) {
            this.number = number;
            this.data = data;
            this.parts = parts(data, PART);
            this.bytes = bytes(data);
        }
    }

    // The sending side. Loop: send next() until it gives null, give what is received to acknowledge(), and after a new
    // connection call reconnected()
    public static final class Outbox {
        private final List<Item> _items = new ArrayList<>(); // not acknowledged, oldest first
        private final String _sender;
        private long _number = 0;
        private long _queued = 0;
        private int _item = 0; // the one being sent
        private int _part = 0;

        public Outbox() {
            byte[] random = new byte[16];
            StringBuilder name = new StringBuilder();

            new SecureRandom().nextBytes(random);
            for (byte value: random) name.append(String.format("%02x", value & 0xFF));
            this._sender = name.toString();
        }

        // Its number. IllegalStateException: too long, or too much waits
        public synchronized long push(String data) {
            Item item = new Item(this._number + 1, data);

            if (item.bytes > MESSAGE || item.bytes > QUEUED - this._queued) throw new IllegalStateException("too much to send");
            this._items.add(item);
            this._queued += item.bytes;
            return ++this._number;
        }

        // The next object to send, null: all sent, the acknowledgements awaited
        public synchronized Map<String, Object> next() {
            if (this._item >= this._items.size()) return null;

            Item item = this._items.get(this._item);
            Map<String, Object> frame = object("x-msg");

            frame.put("s", this._sender);
            frame.put("n", item.number);
            frame.put("p", this._part);
            frame.put("data", item.parts.get(this._part));
            if (++this._part >= item.parts.size()) {
                frame.put("end", true);
                ++this._item;
                this._part = 0;
            }
            return frame;
        }

        // The message it settles, null for anything else
        public synchronized Done acknowledge(Map<String, ?> received) {
            if (!"x-ack".equals(text(received, "t")) || !this._sender.equals(text(received, "s"))) return null;

            long number = number(received, "n");

            for (int i = 0; i < this._items.size(); ++i) {
                Item item = this._items.get(i);

                if (item.number != number) continue;
                this._items.remove(i);
                this._queued -= item.bytes;
                if (i < this._item) --this._item;
                else if (i == this._item) this._part = 0;
                return new Done(number, item.data, text(received, "error"));
            }
            return null; // told twice
        }

        // All that is not acknowledged is sent again
        public synchronized void reconnected() {
            this._item = 0;
            this._part = 0;
        }

        public synchronized List<String> unsent() {
            List<String> messages = new ArrayList<>();

            for (Item item: this._items) messages.add(item.data);
            return messages;
        }
    }

    public interface Writer {
        void write(String data) throws Exception; // what it throws is told to the sender
    }

    private static final class Sender {
        long written = 0;
        long number = 0; // of the message being received
        long part = 0;   // awaited
        int bytes = 0;
        final StringBuilder data = new StringBuilder();

        void forget() {
            this.number = 0;
            this.bytes = 0;
            this.data.setLength(0);
        }
    }

    // The receiving side: each message written once, whole. One object for all the connections
    public static final class Inbox {
        private final LinkedHashMap<String, Sender> _senders = new LinkedHashMap<>(16, 0.75f, true); // the oldest first

        private static Map<String, Object> acknowledgement(String sender, long number) {
            Map<String, Object> reply = object("x-ack");

            reply.put("s", sender);
            reply.put("n", number);
            return reply;
        }

        // The object to send back, null when there is none
        public synchronized Map<String, Object> receive(Map<String, ?> received, Writer writer) {
            String type = text(received, "t");

            if ("x-ping".equals(type)) return object("x-pong");

            String name = text(received, "s");
            long number = number(received, "n");
            long part = number(received, "p");
            Object data = received.get("data");
            boolean last = Boolean.TRUE.equals(received.get("end"));

            if (!"x-msg".equals(type) || name.isEmpty() || name.length() > 64 || number <= 0 || !(data instanceof String))
                return null;

            Sender sender = this._senders.computeIfAbsent(name, key -> new Sender());

            if (this._senders.size() > SENDERS) {
                Iterator<String> oldest = this._senders.keySet().iterator();

                oldest.next();
                oldest.remove();
            }
            // Written already, its acknowledgement was lost: said again, not written again
            if (number <= sender.written) return last ? acknowledgement(name, number) : object("x-pong");
            if (part == 0) {
                sender.forget();
                sender.number = number;
                sender.part = 0;
            }
            if (number != sender.number || part != sender.part) return null; // a part missing: it is sent again
            sender.data.append((String) data);
            sender.bytes += bytes((String) data);
            if (sender.bytes > MESSAGE) {
                Map<String, Object> refusal = acknowledgement(name, number);

                sender.forget();
                refusal.put("error", "too long");
                return refusal;
            }
            ++sender.part;
            if (!last) return object("x-pong");

            Map<String, Object> reply = acknowledgement(name, number);

            try {
                writer.write(sender.data.toString());
                sender.written = number;
            } catch (Exception e) {
                String why = e.getMessage();

                reply.put("error", why == null || why.isEmpty() ? "failed" : why);
            }
            sender.forget();
            return reply;
        }
    }
}
