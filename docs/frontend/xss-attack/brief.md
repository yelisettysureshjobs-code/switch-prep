# XSS — Stored, Reflected, DOM, and How React Protects You — Brief

> **Track:** SD · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0 (react 19.3.1, react-dom 19.3.1) · **Generated:** 2026-12-07

## Explain It Like I'm 5

A teacher has a box where anyone can drop a note. Every morning she reads the notes
out loud — and does whatever they say. One day a trickster drops in a note: "Give
everyone's snacks to Sam." She reads it and does it.

A careful teacher reads every note inside quote marks: "This note says: give
everyone's snacks to Sam." The class hears the words, and nothing happens. But if
someone asks her to read one note "without quote marks, please", or pins a note on a
door that says "whoever opens this, shout", the trick works again.

In real terms: XSS is attacker text getting run as code in your page, and React is
the teacher who always reads with quote marks — except where you tell it not to.

## What It Is & Where It Shows Up

**Cross-site scripting (XSS)** is a bug where attacker-controlled data reaches a part
of the page that the browser parses as HTML, a URL or code, so the attacker's script
runs in your origin as the user.

It explains why "just print the user's text" can hand your page to a stranger. If you
don't know it, you'll trust React completely and miss the few places it doesn't
protect you: raw HTML, links, refs, spread props and server-rendered state. Those
are the places real bugs come from.

Where it shows up: product reviews and seller bios on a shop, search pages that echo
the query, a profile "website" link, a chat app rendering messages, and server-side
rendered pages that send their state to the client. Usually asked as "What is XSS
and how do you prevent it?" or "Does React protect you from XSS?"

## Glossary

| Term | In plain words | Precise definition |
| --- | --- | --- |
| HTML parser | The part of the browser that reads a page's text and builds it | The browser component that tokenizes HTML and constructs the DOM tree from it |
| Origin | One website's own private area in the browser | Scheme, host and port; scripts in an origin share its cookies, storage and same-origin API access |
| XSS | A stranger's code running inside your page | Cross-site scripting: attacker-controlled data executed as script in the victim's session in your origin |
| Source | Where outside data comes in | Any input an attacker can influence: request parameters, stored user content, `location`, `postMessage` |
| Sink | A place that turns text into action | An API or position where data is parsed as HTML, followed as a URL, or run as code |
| Escaping | Writing special characters so they show instead of act | Output encoding: replacing characters meaningful in a context (`<` → `&lt;`) so they are read as data |
| Sanitizing | Removing the dangerous parts and keeping the rest | Parsing HTML and removing any element or attribute not on an allowlist |
| Stored XSS | A trap saved in the database for every visitor | XSS whose payload is persisted server-side and served to every viewer of that content |
| Reflected XSS | A trap hidden inside a link | XSS whose payload is in the request and echoed by the server into its response |
| DOM-based XSS | A trap your own page code springs | XSS where client-side JavaScript moves a payload from a source into a sink, often unseen by the server |
| Context | Which kind of place the data lands in | The parser state at the insertion point: HTML text, attribute, URL, JavaScript, CSS — each with its own special characters |
| Event-handler attribute | Code inside an HTML tag | An attribute such as `onerror` or `onclick` whose value is compiled as JavaScript and run on that event |
| `innerHTML` | Replace an element's insides by giving it HTML | DOM property whose setter parses a string as HTML; inserted `<script>` elements do not execute, other elements' handlers do |
| JSX | HTML-looking shorthand in React code | Syntax that compiles to `createElement(type, props, ...children)` calls |
| React element | React's description of what to show | A plain object returned by `createElement`, marked with a `$$typeof` Symbol |
| Text node | A piece of the page that can only hold letters | A DOM node containing character data only; never parsed as markup |
| `$$typeof` | React's secret stamp on real elements | A Symbol-valued property React checks so that plain (for example JSON) objects cannot pass as elements |
| `dangerouslySetInnerHTML` | React's "read without quote marks" switch | React prop `{ __html: string }` that sets the element's `innerHTML` directly |
| Allowlist | A list of what's allowed; everything else is refused | A permitted set (tags, attributes, protocols) checked instead of a list of known-bad values |
| DOMPurify | A library that cleans HTML | A DOM-based HTML sanitizer that removes script-capable markup according to a configuration |
| `javascript:` URL | A link that runs code instead of going somewhere | A URL whose scheme makes the browser execute the rest as JavaScript when followed |
| SSR | The server builds the page first | Server-side rendering: running components on the server to produce HTML |
| Hydration | The browser takes over a server-built page | React re-running components on the client to attach handlers to server-rendered HTML |
| `HttpOnly` | A cookie that page code cannot read | Cookie attribute hiding the cookie from `document.cookie`; it is still sent with matching requests |
| CSP | Rules about which scripts may run | Content Security Policy: a response header restricting script sources and inline execution |
| Trusted Types | Only checked values may reach risky spots | A CSP-enforced browser API requiring typed objects instead of strings for DOM injection sinks |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
| --- | --- | --- | --- | --- | --- |
| 1 | What XSS buys | basic | The script runs in your origin with the user's powers, not just a stolen cookie. | [deep-dive.md](deep-dive.md), Level 1 | Q1, B1, E1 |
| 2 | Source → sink | basic | The bug is attacker data reaching a parser, not the data existing. | [deep-dive.md](deep-dive.md), Level 1 | S3, Q2 |
| 3 | Stored, reflected, DOM | basic | They differ in where the payload lives and who inserts it. | [deep-dive.md](deep-dive.md), Level 2 | S1, S2, S3, Q3 |
| 4 | Context decides | intermediate | HTML escaping does not make a URL, `onclick` or script context safe. | [deep-dive.md](deep-dive.md), Level 2 | W2, Q4, B2 |
| 5 | `innerHTML` and scripts | intermediate | Inserted `<script>` never runs; `<img onerror>` does. | [deep-dive.md](deep-dive.md), Level 2 | Q5, B3 |
| 6 | React's default | intermediate | Text and attribute values are escaped (client: text nodes); JSON can't forge elements. | [deep-dive.md](deep-dive.md), Level 2 | W1, W4, Q6, E2 |
| 7 | The off switch | intermediate | `dangerouslySetInnerHTML` is raw HTML; sanitize with an allowlist at the sink. | [deep-dive.md](deep-dive.md), Level 2 | B3, B5 |
| 8 | URLs are a sink | intermediate | `javascript:` hrefs run (React 18 warns, 19 blocks); allowlist the protocol. | [deep-dive.md](deep-dive.md), Level 2 | W2, W5, S6, B2 |
| 9 | Routes around React | advanced | Refs, `eval`, spread props and third-party HTML skip React's escaping. | [deep-dive.md](deep-dive.md), Level 3 | W3, Q7, B5 |
| 10 | SSR state in `<script>` | advanced | `</script>` inside JSON ends the script; escape `<`. | [deep-dive.md](deep-dive.md), Level 3 | W6, B4, Q8 |
| 11 | Encode on output | intermediate | Store what was typed; encode or sanitize per sink, per context. | [deep-dive.md](deep-dive.md), Level 3 | B4, Q9, E3 |
| 12 | Defense in depth | intermediate | `HttpOnly` and CSP limit damage; only fixing the sink fixes the bug. | [deep-dive.md](deep-dive.md), Level 3 | S5, Q10, E2 |

Exercises are in [practice.md](practice.md).

## Know This Cold

1. XSS = attacker data parsed as code in your origin; it acts as the user.
2. Stored (database), reflected (request), DOM-based (your client JS) — where the
   payload lives and who inserts it.
3. Escape for the exact context; never put untrusted data in `onclick`, `<script>`
   or `eval`.
4. React escapes text children and attribute values by default.
5. React does **not** cover: `dangerouslySetInnerHTML`, URL props (React 18 only
   warns), refs + `innerHTML`, spread user props, SSR state in `<script>`.
6. Fixes: DOMPurify at the sink · `new URL()` + protocol allowlist · escape `<` in
   serialized state.
7. `HttpOnly` and CSP limit the damage; they do not fix the bug.

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const review = "<img src=x onerror=alert(1)>";

console.log(renderToString(h("p", null, review)));
console.log(renderToString(h("p", { title: `x" onmouseover="alert(1)` }, "hi")));
console.log(renderToString(h("p", { dangerouslySetInnerHTML: { __html: review } })));
console.log(renderToString(h("a", { href: "javascript:alert(1)" }, "my site")));
```

```text
<p>&lt;img src=x onerror=alert(1)&gt;</p>
<p title="x&quot; onmouseover=&quot;alert(1)">hi</p>
<p><img src=x onerror=alert(1)></p>
<a href="javascript:throw new Error(&#x27;React has blocked a javascript: URL as …
```

## Costs & Limits

| What it costs | When it bites |
| --- | --- |
| HTML escaping grows text | One `<` becomes 4 characters (`&lt;`); the review payload grows from 28 to 34 characters — negligible |
| Escaping state with `\u003c` | One `<` becomes 6 characters in the serialized JSON |
| A sanitizer in the bundle | Only when you allow formatted HTML; it must be kept updated |
| Escaping on input | Double-encoding under React: users see `&amp;` |

**Hard limits:** React's protection covers only its renderer — direct DOM writes,
`eval`, URLs and hand-written SSR state are outside it. `HttpOnly` does not stop an
injected script from acting as the user. The `javascript:` block is in React 19
(verified on 19.3.1); React 16.9–18 only warns.

## Connections

- **Prerequisites:** HTML parsing and script loading (no notes yet); JSX and React
  render basics (no notes yet); SSR and hydration (no notes yet); cookies and
  `HttpOnly` — see your cookies topic docs. Short primers for all four are in
  [deep-dive.md](deep-dive.md). DOM events — see your own DOM events notes; the one
  idea used here is that `onerror`/`onclick` attributes are event handlers.
- **Confusables:** CSRF — the attacker's code runs on their own site and sends a
  blind request, while XSS runs inside yours. CORS — it governs other origins reading
  your responses, and an XSS script is not another origin. SQL injection — same
  root cause, but it fools the database's parser, not the browser's. CSP — a
  defense that limits XSS damage, not the bug itself.
- **Unlocks:** CSP, CSRF and auth on the frontend (Week 8, same slot); design a
  component library — the rich-text part (Week 12); design a chat app — rendering
  user messages (Week 13).

## Mastery Checklist

- [ ] You can predict React's SSR output for a payload as a child, a prop,
  `dangerouslySetInnerHTML` and an `href`, and say why, without notes.
- [ ] You can classify a bug report as stored, reflected or DOM-based XSS — or as
  CSRF — without notes.
- [ ] You can name five ways around React's escaping and the fix for each without
  notes.
- [ ] You can write `safeUrl` and a DOMPurify-backed `SafeHtml` from a blank file
  without notes.
- [ ] You can explain why HTML escaping fails inside `onclick` and in an `href`
  without notes.
- [ ] You can explain why `HttpOnly` cookies don't stop XSS without notes.
- [ ] You can explain it to someone else in two minutes, starting from the analogy.

## 2-Minute Revision

- XSS = attacker data parsed as code in your origin → it acts as the user.
- Stored = in the DB, hits every viewer. Reflected = in the link. DOM = your client
  JS, invisible to the server.
- React: `{text}` and props are safe (client builds text nodes, no HTML).
- Not safe: `dangerouslySetInnerHTML`, `href={userUrl}`, `ref.innerHTML`,
  `{...userProps}`, SSR JSON in `<script>`.
- Fixes: DOMPurify at the sink · `new URL()` + protocol allowlist · `<` → `\u003c`.
- Trap 1: `innerHTML` won't run `<script>`, but `<img onerror>` runs.
- Trap 2: HTML-escaped data inside `onclick` is decoded back and runs.
- Encode on output, per context. `HttpOnly` and CSP only limit the damage.
