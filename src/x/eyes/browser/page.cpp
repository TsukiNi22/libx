/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file page.cpp

File Description:
##  The script run in a world apart of each page
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>

#include "x/eyes/browser/page.hpp"

//----------------------------------------------------------------//
/* DATA */

// Operations: read, locate, focus, secrets, state. Secret fields (password, card, filled) never give their value
static constexpr std::string_view SCRIPT = R"js(function (input) {
    const args = JSON.parse(input);
    const state = globalThis.__xEyes || (globalThis.__xEyes = {
        tag: Math.random().toString(36).slice(2, 6), next: 1, ids: new WeakMap(), refs: new Map(), secrets: new WeakSet()
    });
    const CARD = /(^|[^a-z])(cc[-_ ]?(num|number|csc|cvc|exp|name)|card[-_ ]?(number|num|no|cvc|cvv|code|expir)|cvc2?|cvv2?|csc|exp(iry|iration)?[-_ ]?(date|month|year)|num[ée]ro de (la )?carte|kartennummer|n[úu]mero de (la )?tarjeta|numero (della )?carta|security code|cryptogramme)($|[^a-z])/i;
    const INTERACTIVE = new Set(['link', 'button', 'textbox', 'checkbox', 'radio', 'combobox', 'slider', 'option', 'tab',
        'menuitem', 'switch', 'searchbox', 'spinbutton', 'menuitemcheckbox', 'menuitemradio']);
    const CONTAINER = new Set(['dialog', 'alertdialog', 'form', 'navigation', 'main', 'alert']);
    const SKIPPED = new Set(['SCRIPT', 'STYLE', 'NOSCRIPT', 'TEMPLATE', 'HEAD', 'META', 'LINK']);
    const BLOCKS = 'a,button,input,select,textarea,iframe,frame,summary,[role],[contenteditable],[onclick],div,p,ul,ol,li,table,tr,td,th,form,nav,main,section,article,h1,h2,h3,h4,h5,h6,img,slot';

    const luhn = digits => {
        let sum = 0;
        for (let i = 0; i < digits.length; i++) {
            let digit = digits.charCodeAt(digits.length - 1 - i) - 48;
            if (i % 2 === 1) digit = digit > 4 ? digit * 2 - 9 : digit * 2;
            sum += digit;
        }
        return sum % 10 === 0;
    };
    // Every text given goes through here: bounded, and a full card number written by the page is hidden
    const clean = (text, max) => String(text === null || text === undefined ? '' : text)
        .replace(/\s+/g, ' ').trim()
        .replace(/\b\d(?:[ -]?\d){12,18}\b/g, found => luhn(found.replace(/\D/g, '')) ? '••••' : found)
        .slice(0, max || 200);
    const attribute = (element, name) => element.getAttribute(name) || '';
    const labels = element => element.labels ? Array.from(element.labels).map(label => label.textContent).join(' ') : '';
    const isField = element => element.tagName === 'INPUT' || element.tagName === 'TEXTAREA' || element.tagName === 'SELECT' || element.isContentEditable;
    const isSecret = element => {
        if (state.secrets.has(element)) return true;
        if (!isField(element)) return false;
        const complete = attribute(element, 'autocomplete').toLowerCase();
        const hint = [attribute(element, 'name'), element.id || '', attribute(element, 'placeholder'), attribute(element, 'aria-label'),
            labels(element)].join(' ');
        const secret = (element.tagName === 'INPUT' && element.type === 'password')
            || /(^|\s)(cc-|current-password|new-password|one-time-code)/.test(complete) || CARD.test(hint);
        // A field once secret stays so: "show the password" turns it into a text field
        if (secret) state.secrets.add(element);
        return secret;
    };
    const roleOf = element => {
        const role = attribute(element, 'role').trim().split(/\s+/)[0];
        if (role && role !== 'presentation' && role !== 'none') return role;
        switch (element.tagName) {
            case 'A': return element.hasAttribute('href') ? 'link' : '';
            case 'BUTTON': case 'SUMMARY': return 'button';
            case 'TEXTAREA': return 'textbox';
            case 'SELECT': return 'combobox';
            case 'H1': case 'H2': case 'H3': case 'H4': case 'H5': case 'H6': return 'heading';
            case 'IMG': return element.alt ? 'image' : '';
            case 'IFRAME': case 'FRAME': return 'frame';
            case 'DIALOG': return 'dialog';
            case 'FORM': return 'form';
            case 'NAV': return 'navigation';
            case 'MAIN': return 'main';
            case 'INPUT':
                switch (element.type) {
                    case 'hidden': return '';
                    case 'button': case 'submit': case 'reset': case 'image': case 'file': case 'color': return 'button';
                    case 'checkbox': return 'checkbox';
                    case 'radio': return 'radio';
                    case 'range': return 'slider';
                    default: return 'textbox';
                }
        }
        if (element.isContentEditable && !(element.parentElement && element.parentElement.isContentEditable)) return 'textbox';
        if (element.hasAttribute('onclick')) return 'button';
        return '';
    };
    const nameOf = (element, role) => {
        let name = attribute(element, 'aria-label');
        if (!name && element.hasAttribute('aria-labelledby')) {
            const root = element.getRootNode();
            name = attribute(element, 'aria-labelledby').split(/\s+/)
                .map(id => { const other = root.getElementById ? root.getElementById(id) : null; return other ? other.textContent : ''; }).join(' ');
        }
        if (!name) name = labels(element);
        if (!name && element.tagName === 'INPUT' && /^(button|submit|reset)$/.test(element.type)) name = element.value || element.type;
        if (!name && (role === 'link' || role === 'button' || role === 'heading' || role === 'option' || role === 'tab' || role.startsWith('menuitem'))) {
            name = element.innerText || element.textContent;
        }
        if (!name || !name.trim()) {
            const image = element.querySelector ? element.querySelector('img[alt]') : null;
            name = attribute(element, 'title') || attribute(element, 'placeholder') || attribute(element, 'alt') || (image ? image.alt : '')
                || attribute(element, 'name');
        }
        return clean(name);
    };
    // Without the query nor the fragment, which often hold keys
    const bare = address => { try { const url = new URL(address, document.baseURI); return url.origin === 'null' ? url.protocol : url.origin + url.pathname; } catch (error) { return ''; } };
    const valueOf = (element, role) => {
        if (role === 'link') return clean(element.href, 300);
        if (role === 'frame') return clean(bare(element.src), 300);
        if (role === 'checkbox' || role === 'radio' || role === 'switch') {
            return element.checked || attribute(element, 'aria-checked') === 'true' ? 'checked' : '';
        }
        if (isSecret(element)) return '';
        if (element.tagName === 'SELECT') return clean(Array.from(element.selectedOptions).map(option => option.label).join(', '));
        if (element.tagName === 'INPUT' && role !== 'textbox' && role !== 'slider' && role !== 'searchbox') return '';
        if (element.tagName === 'INPUT' || element.tagName === 'TEXTAREA') return clean(element.value, 500);
        if (element.isContentEditable) return clean(element.innerText, 500);
        return '';
    };
    const shown = element => {
        const style = element.ownerDocument.defaultView.getComputedStyle(element);
        return style.display !== 'none' && style.visibility !== 'hidden';
    };
    const offsetOf = element => {
        let x = 0, y = 0;
        let view = element.ownerDocument.defaultView;
        while (view && view !== window && view.frameElement) {
            const frame = view.frameElement;
            const box = frame.getBoundingClientRect();
            x += box.left + frame.clientLeft;
            y += box.top + frame.clientTop;
            view = view.parent;
        }
        return [x, y];
    };
    const boxOf = element => {
        const box = element.getBoundingClientRect();
        const [x, y] = offsetOf(element);
        return [Math.round(box.left + x), Math.round(box.top + y), Math.round(box.width), Math.round(box.height)];
    };
    const inner = frame => { try { return frame.contentDocument; } catch (error) { return null; } };
    const active = element => element.getRootNode().activeElement === element;
    // Every element of the page, its open shadow roots and frames of the same origin included
    const every = (root, visit) => {
        for (const element of root.querySelectorAll('*')) {
            visit(element);
            if (element.shadowRoot) every(element.shadowRoot, visit);
            if ((element.tagName === 'IFRAME' || element.tagName === 'FRAME') && inner(element)) every(inner(element), visit);
        }
    };
    const found = () => {
        const reference = state.refs.get(String(args.ref));
        const element = reference ? reference.deref() : undefined;
        return element && element.isConnected ? element : null;
    };

    if (args.op === 'read') {
        const elements = [];
        const words = String(args.words || '').toLowerCase();
        let truncated = false;
        let visited = 0;
        const push = (element, role, name, value, depth) => {
            if (words && !(name.toLowerCase().includes(words) || value.toLowerCase().includes(words))) return;
            if (elements.length >= args.limit) { truncated = true; return; }
            let ref = state.ids.get(element);
            if (!ref) {
                ref = state.tag + ':' + state.next++;
                state.ids.set(element, ref);
                state.refs.set(ref, new WeakRef(element));
            }
            elements.push({
                ref: ref, role: role, name: name, value: value, frame: boxOf(element), depth: depth,
                focused: active(element), secret: isSecret(element),
                enabled: !element.disabled && attribute(element, 'aria-disabled') !== 'true'
            });
        };
        const text = (element, value, depth) => {
            const name = clean(value, 500);
            if (name) push(element, 'text', name, '', depth);
        };
        // muted: the text is already the name of an element above
        const walk = (element, depth, muted, level) => {
            if (truncated || level > 500 || ++visited > 50000 || SKIPPED.has(element.tagName)) return;
            if (attribute(element, 'aria-hidden') === 'true') return;
            const style = element.ownerDocument.defaultView.getComputedStyle(element);
            if (style.display === 'none') return;
            const hidden = style.visibility === 'hidden';
            const role = hidden ? '' : roleOf(element);
            if (element.tagName.toLowerCase() === 'svg') {
                const label = clean(attribute(element, 'aria-label'));
                if (label && !args.interactive) push(element, 'image', label, '', depth);
                return;
            }
            if (INTERACTIVE.has(role)) {
                push(element, role, nameOf(element, role), valueOf(element, role), depth);
                return;
            }
            if (role === 'frame') {
                push(element, role, nameOf(element, role), valueOf(element, role), depth);
                const content = inner(element);
                if (content && content.body && depth < args.depth) walk(content.body, depth + 1, false, level + 1);
                return;
            }
            if (role === 'image' || role === 'heading') {
                if (!args.interactive && !muted) push(element, role, nameOf(element, role), '', depth);
                muted = true;
            } else if (CONTAINER.has(role)) {
                if (!args.interactive) push(element, role, clean(attribute(element, 'aria-label')), '', depth);
                if (depth >= args.depth) return;
                depth++;
            }
            const writes = !args.interactive && !muted && !hidden;
            if (element.shadowRoot) {
                for (const child of element.shadowRoot.children) walk(child, depth, muted, level + 1);
                return;
            }
            if (element.tagName === 'SLOT' && element.assignedElements().length) {
                for (const child of element.assignedElements()) walk(child, depth, muted, level + 1);
                return;
            }
            if (writes && element !== element.ownerDocument.body && !element.querySelector(BLOCKS)) {
                text(element, element.innerText, depth);
                return;
            }
            if (writes) {
                const own = Array.from(element.childNodes).filter(node => node.nodeType === 3).map(node => node.textContent).join(' ');
                text(element, own, depth);
            }
            for (const child of element.children) walk(child, depth, muted, level + 1);
        };
        if (document.body) walk(document.body, 0, false, 0);
        return JSON.stringify({url: String(location.href), title: clean(document.title, 300), truncated: truncated, elements: elements});
    }

    if (args.op === 'locate') {
        const element = found();
        if (!element) return JSON.stringify({error: 'No such element, read the page again'});
        if (element.disabled) return JSON.stringify({error: 'The element is disabled'});
        element.scrollIntoView({block: 'center', inline: 'center', behavior: 'instant'});
        const box = element.getBoundingClientRect();
        if (box.width <= 0 || box.height <= 0 || !shown(element)) return JSON.stringify({error: 'The element is not shown'});
        const x = box.left + box.width / 2, y = box.top + box.height / 2;
        const hit = element.getRootNode().elementFromPoint(x, y);
        const reached = hit && (element.contains(hit) || hit.contains(element)
            || (element.labels && Array.from(element.labels).some(label => label.contains(hit))));
        if (!reached) return JSON.stringify({error: 'The element is covered by another one'});
        const [left, top] = offsetOf(element);
        return JSON.stringify({x: Math.round(x + left), y: Math.round(y + top)});
    }

    if (args.op === 'focus') {
        const element = found();
        if (!element) return JSON.stringify({error: 'No such element, read the page again'});
        if (element.disabled || element.readOnly) return JSON.stringify({error: 'The field cannot be written'});
        if (element.tagName === 'SELECT') {
            if (args.secret) return JSON.stringify({error: 'A list takes no secret'});
            const wanted = String(args.text || '').trim().toLowerCase();
            const option = Array.from(element.options).find(one => one.value.toLowerCase() === wanted || one.label.trim().toLowerCase() === wanted);
            if (!option) return JSON.stringify({error: 'No such choice in the list'});
            element.value = option.value;
            element.dispatchEvent(new Event('input', {bubbles: true}));
            element.dispatchEvent(new Event('change', {bubbles: true}));
            return JSON.stringify({done: true});
        }
        const written = element.tagName === 'TEXTAREA' || element.isContentEditable
            || (element.tagName === 'INPUT' && !/^(button|submit|reset|image|checkbox|radio|file|hidden|range|color)$/.test(element.type));
        if (!written) return JSON.stringify({error: 'The element is not a field'});
        if (args.secret) state.secrets.add(element);
        element.scrollIntoView({block: 'center', inline: 'center', behavior: 'instant'});
        element.focus();
        if (!active(element)) return JSON.stringify({error: 'The field did not take the focus'});
        if (typeof element.select === 'function') {
            element.select();
        } else {
            const range = element.ownerDocument.createRange();
            range.selectNodeContents(element);
            const selection = element.ownerDocument.defaultView.getSelection();
            selection.removeAllRanges();
            selection.addRange(range);
        }
        return JSON.stringify({done: false});
    }

    // What a picture must paint over, and the size of the view
    if (args.op === 'secrets') {
        const areas = [];
        let target = null;
        // Scrolled first: the areas move with the page
        if (args.ref) {
            const element = found();
            if (!element) return JSON.stringify({error: 'No such element, read the page again'});
            element.scrollIntoView({block: 'center', inline: 'center', behavior: 'instant'});
            target = boxOf(element);
        }
        every(document, element => {
            if (isField(element)) {
                const filled = element.value || (element.isContentEditable && element.textContent);
                if (filled && isSecret(element) && !(element.tagName === 'INPUT' && element.type === 'password')) areas.push(boxOf(element));
            } else if (element.tagName === 'IFRAME' && !inner(element)
                && /stripe|braintree|adyen|checkout|card|payment|paypal/i.test([element.src, element.name, element.title].join(' '))) {
                areas.push(boxOf(element));
            }
        });
        return JSON.stringify({areas: areas, target: target, width: window.innerWidth, height: window.innerHeight});
    }

    if (args.op === 'state') {
        const words = String(args.words || '').toLowerCase();
        let shows = !words || Boolean(document.body && document.body.innerText.toLowerCase().includes(words));
        if (!shows) {
            every(document, element => {
                const content = element.tagName === 'IFRAME' ? inner(element) : null;
                if (content && content.body && content.body.innerText.toLowerCase().includes(words)) shows = true;
            });
        }
        return JSON.stringify({url: String(location.href), title: clean(document.title, 300), ready: document.readyState === 'complete',
            shows: shows, width: window.innerWidth, height: window.innerHeight});
    }

    return JSON.stringify({error: 'Unknown operation'});
})js";

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (what it uses is private to this file)
std::string_view x::eyes::page_script(void)
{
    return SCRIPT;
}
