# XSS — Stored, Reflected, DOM, and How React Protects You — Practice

> **Track:** SD · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0 (react 19.3.1, react-dom 19.3.1, dompurify 3.5.1, jsdom 29.1.1); Chrome 158.0.8127.37 · **Generated:** 2026-12-07

## How to Use This File

This is a design-slot topic, so it follows your study method's "read it, answer it out loud, compare, log what you missed" loop.
Every answer, hint and rubric is collapsed — open only the smallest one you need.
Warm-Up and Self-Check are from memory; Spot It is 60 seconds each; B1 and Explain It Back are out loud, timed on your design budget.
Warm-Up snippets run in plain Node after `npm i react react-dom` (B3 also needs `jsdom dompurify`).
Log each attempt in your own notes file, in your own words.

## Warm-Up

### W1 — Ampersands and hearts

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

console.log(renderToString(h("p", null, "Tom & Jerry <3")));
```

<details>
<summary>Output and why</summary>

```text
<p>Tom &amp; Jerry &lt;3</p>
```

A string child is text, so React's server renderer escapes `&` and `<`. The browser
decodes them back and shows "Tom & Jerry <3" — the user sees exactly what they
typed, and the parser never sees a tag (#6).

</details>

### W2 — Escaped link

```js
const escapeHtml = (s) =>
  s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;").replace(/'/g, "&#39;");

const site = "javascript:alert(1)";
console.log(`<a href="${escapeHtml(site)}">site</a>`);
console.log(escapeHtml(site) === site);
```

<details>
<summary>Output and why</summary>

```text
<a href="javascript:alert(1)">site</a>
true
```

There is no HTML special character in `javascript:alert(1)`, so HTML escaping
changes nothing, and the link runs code when clicked. A URL context needs a
protocol allowlist, not HTML escaping (#4, #8).

</details>

### W3 — Two spans

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const extra = JSON.parse('{"title":"hi","dangerouslySetInnerHTML":{"__html":"<b>x</b>"}}');
console.log(renderToString(h("span", { id: "bio", ...extra })));
console.log(renderToString(h("span", { id: "bio", title: extra.title })));
```

<details>
<summary>Output and why</summary>

```text
<span id="bio" title="hi"><b>x</b></span>
<span id="bio" title="hi"></span>
```

Spreading parsed JSON lets the data decide which props exist, including
`dangerouslySetInnerHTML` — the `<b>` arrived as real HTML. Picking the field
explicitly leaves no way in. Swap `<b>x</b>` for `<img src=x onerror=alert(1)>` and
the first line is stored XSS (#9).

</details>

### W4 — A forged element

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const fromApi = JSON.parse(
  '{"$$typeof":"react.transitional.element","type":"b","props":{"children":"hi"}}'
);
try {
  console.log(renderToString(h("p", null, fromApi)));
} catch (err) {
  console.log(err.message.split(" (")[0]);
}
console.log(renderToString(h("p", null, fromApi.props.children)));
```

<details>
<summary>Output and why</summary>

```text
Objects are not valid as a React child
<p>hi</p>
```

The real `$$typeof` is a Symbol. JSON can only produce the string
`"react.transitional.element"`, which does not match, so React refuses the object.
Rendering the string inside it is fine — it's just text (#6).

</details>

### W5 — What the parser sees

```js
const inputs = ["HTTPS://shop.example", "  javascript:alert(1)", "/cart", "data:text/html,hi"];

for (const raw of inputs) {
  console.log(new URL(raw, "https://shop.example").protocol);
}
```

<details>
<summary>Output and why</summary>

```text
https:
javascript:
https:
data:
```

The URL parser lowercases the scheme and trims leading spaces, and a relative path
takes the base's protocol. This is why a protocol allowlist built on `new URL()`
works where string checks like `startsWith` fail. Only the first and third pass an
`http:`/`https:`/`mailto:` allowlist (#8).

</details>

### W6 — Three serializations

```js
const json = JSON.stringify({ name: "</SCRIPT><b>hi</b>" });

console.log(json.includes("</script>"));
console.log(json.replace(/<\/script>/g, "<\\/script>"));
console.log(json.replace(/</g, "\\u003c"));
```

<details>
<summary>Output and why</summary>

```text
false
{"name":"</SCRIPT><b>hi</b>"}
{"name":"\u003c/SCRIPT>\u003cb>hi\u003c/b>"}
```

The HTML parser matches `</SCRIPT>` regardless of case — verified in Chrome 158,
where a page with `"</SCRIPT><img src=x onerror=alert(1)>"` inside its state script
opened `alert(1)`. A lowercase-only check or replace misses it. Escaping every `<`
leaves no end tag in any case (#10).

</details>

## Spot It

### S1 — The moderator's popup

Reviews on a shop are written by customers and shown on product pages. Three days
after one review was posted, every moderator who opens the review-approval panel sees
a strange popup, and so does every shopper on that product's page. Nobody clicked any
link. What happened, and where does the fix go?

<details>
<summary>Answer</summary>

Stored XSS (#3). The payload lives in the database and is inserted into the page for
every viewer. The fix goes at each sink that renders the review: a text child, or
sanitizing if formatting is allowed — in the moderator panel too, which is often an
older admin app with weaker defaults.

</details>

### S2 — The shared search link

A marketing email contains a link to `/search?q=…` with a long encoded value. Users
who click it see the normal search page, and their session is used to change their
saved address. The search page is rendered by the server from a template. What is
this?

<details>
<summary>Answer</summary>

Reflected XSS (#3). The payload is in the request, and the server echoes it into the
HTML response. Only people who open the crafted link are hit. The fix is escaping
`q` where the template prints it — or rendering it as a React text child.

</details>

### S3 — Nothing in the logs

A single-page app shows a "Welcome back, NAME" banner using the part of the URL after
`#`. The security team finds a malicious link in the wild but cannot find the payload
anywhere in the server's access logs or WAF records. Why not, and what kind of XSS is
this?

<details>
<summary>Answer</summary>

DOM-based XSS (#2, #3). The source is `location.hash`, which the browser never sends
to the server, and the sink is client JavaScript — probably `innerHTML`. Server-side
filters cannot see it. The fix is in the client: `textContent`, or a React text child.

</details>

### S4 — The auto-submitting form

A logged-in shopper visits a forum post on another site. That page contains a hidden
form that auto-submits a POST to the shop's `/address` endpoint, and the shop changes
the shopper's delivery address. No script ever ran on the shop's own pages. Is this
XSS?

<details>
<summary>Answer</summary>

No — this is CSRF, the decoy. The attacker's code ran only on their own site and sent
a request that carried the cookie. XSS would mean code running inside the shop's
origin. Defenses here are `SameSite` cookies and CSRF tokens, which is a separate
Week 8 doc.

</details>

### S5 — "CORS will save us"

After an XSS finding, a teammate proposes: "Let's lock CORS to our own domain, then
the injected script can't call our API." Does this help?

<details>
<summary>Answer</summary>

No (#12, decoy). CORS controls whether *other* origins may read your responses. The
injected script runs in your own origin, so its requests are same-origin and CORS
never applies. Only fixing the sink stops it. CSP and `HttpOnly` limit the damage.

</details>

### S6 — The profile website

A React 18 app shows each seller's profile with `<a href={seller.website}>Visit</a>`.
QA reports that clicking "Visit" on one seller's page opens a popup on the shop's own
domain, and the console shows only a warning from React. The same app on React 19
shows an error instead of the popup. What is going on?

<details>
<summary>Answer</summary>

A `javascript:` URL in a URL sink (#8). React 18 only warns. React 19 replaces the
URL with one that throws, which is why 19 shows an error. The fix that works in both
versions is a protocol allowlist before rendering — practice B2.

</details>

## Build It

### B1 — XSS, out loud — the W8 slot

*Scheduled: Week 8 — "SD: XSS, CSRF, CSP, auth on the frontend" · Mode: out loud, timed on your design budget*

**Task.** Answer this aloud with no notes: "Our shop is a React app with
server-rendered product pages. Customers can write reviews, and sellers have a
profile with a bio and a website link. Walk me through how XSS could happen here and
how you'd prevent it." Use the reviews, the bio, the website link and the
server-rendered state as your four checkpoints.

<details>
<summary>Hint 1 — where to look</summary>

For each piece of user data, ask: where does it end up in the page, and does that
place treat it as text, HTML, a URL or code?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

React protects the text and attribute contexts automatically; everything else in
your answer is about the contexts it does not.

</details>

<details>
<summary>Solution</summary>

**Approach.** Start with what XSS buys the attacker. Classify the three kinds using
the reviews. Then go context by context, and finish with the defense-in-depth layers.
The full worked version is in [deep-dive.md](deep-dive.md), Interview Notes, and
the two-minute summary there.

A complete answer covers:

- XSS = attacker data parsed as code in our origin; it acts as the user, not just
  steals cookies.
- Reviews and bio as React text children: safe, React escapes them (no HTML is built
  on the client).
- If reviews need formatting: Markdown or HTML → DOMPurify with a small allowlist at
  the sink → `dangerouslySetInnerHTML`.
- Website link: allowlist `http:`/`https:` via `new URL()`; React 18 only warns,
  React 19 blocks `javascript:`.
- SSR state: escape `<` in the serialized JSON written into `<script>`.
- Never spread user-controlled objects as props; no `innerHTML` through refs.
- Second layers: CSP, `HttpOnly` session cookie, re-auth for address/password
  changes.

**Uses ideas:** #1, #3, #6, #7, #8, #10, #12

</details>

### B2 — `safeUrl(raw)`

*Mode: from memory*

**Task.** Write `safeUrl(raw)` for a React shop. It returns a URL you can put in
`href`: the full absolute URL if its protocol is `http:`, `https:` or `mailto:`
(relative paths resolve against `https://shop.example`), and `"about:blank"` for
anything else, including input that is not a URL at all. Examples:
`safeUrl("https://priya.dev/shoes")` → `"https://priya.dev/shoes"`;
`safeUrl("/orders/42")` → `"https://shop.example/orders/42"`;
`safeUrl(" JaVaScRiPt:alert(1)")` → `"about:blank"`.

<details>
<summary>Hint 1 — where to look</summary>

Who decides what the protocol of a string really is — your code or the browser?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Let the platform's URL parser decide the protocol, then compare it against an
allowlist.

</details>

<details>
<summary>Solution</summary>

**Approach.** Parse with `new URL(raw, base)` so the browser's own rules apply
(case, whitespace, tabs, relative paths). Allow a fixed set of protocols. Return a
harmless URL for everything else, including anything that throws while parsing.

```js
const safeUrl = (raw) => {
  try {
    const url = new URL(raw, "https://shop.example");
    return ["http:", "https:", "mailto:"].includes(url.protocol) ? url.href : "about:blank";
  } catch {
    return "about:blank";
  }
};

console.log(safeUrl("https://priya.dev/shoes"));
console.log(safeUrl("/orders/42"));
console.log(safeUrl("javascript:alert(1)"));
console.log(safeUrl(" JaVaScRiPt:alert(1)"));
console.log(safeUrl("java\tscript:alert(1)"));
console.log(safeUrl("data:text/html,<script>alert(1)</script>"));
```

```text
https://priya.dev/shoes
https://shop.example/orders/42
about:blank
about:blank
about:blank
about:blank
```

**Edge cases handled.** Mixed case and leading space; a tab inside the scheme;
`data:` URLs; relative paths. All were run above.

**Uses ideas:** #4, #8, #11

</details>

### B3 — `SafeHtml` component

*Mode: from memory*

**Task.** Write a React component `SafeHtml({ html })` that renders formatted review
text. Allow only `b`, `i`, `p` and `a` tags, and only the `href` attribute; strip
everything else. Rendering `"<b>Great fit</b><img src=x onerror=alert(1)>"` must give
`<div><b>Great fit</b></div>`. A link with a `javascript:` href must lose the href.

<details>
<summary>Hint 1 — where to look</summary>

Which React prop is the only way to render an HTML string, and what has to happen to
the string just before it gets there?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Sanitize at the sink with an allowlist configuration, not by hunting for bad tags.

</details>

<details>
<summary>Solution</summary>

**Approach.** Run DOMPurify with `ALLOWED_TAGS` and `ALLOWED_ATTR` right where the
string becomes `__html`. In the browser use the default `dompurify` import. Node
needs a `jsdom` window, so that line is the only one that changes between the two.

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");
const { JSDOM } = require("jsdom");
const createDOMPurify = require("dompurify");

const DOMPurify = createDOMPurify(new JSDOM("").window);

const SafeHtml = ({ html }) =>
  h("div", {
    dangerouslySetInnerHTML: {
      __html: DOMPurify.sanitize(html, { ALLOWED_TAGS: ["b", "i", "p", "a"], ALLOWED_ATTR: ["href"] })
    }
  });

console.log(renderToString(h(SafeHtml, { html: "<b>Great fit</b><img src=x onerror=alert(1)>" })));
console.log(renderToString(h(SafeHtml, { html: "<a href=\"javascript:alert(1)\">size chart</a>" })));
console.log(renderToString(h(SafeHtml, { html: "<p style=\"position:fixed\" onclick=\"alert(1)\">hi</p>" })));
```

```text
<div><b>Great fit</b></div>
<div><a>size chart</a></div>
<div><p>hi</p></div>
```

**Edge cases handled.** A disallowed tag with an event handler (removed entirely); a
`javascript:` href on an allowed tag (DOMPurify drops the unsafe URL); an allowed tag
carrying `style` and `onclick` (attributes stripped). All were run above.

**Uses ideas:** #5, #7

</details>

### B4 — `serializeState(state)`

*Mode: from memory*

**Task.** Write `serializeState(state)` for a hand-written SSR setup. Its output will
be placed as-is inside `<script>window.__STATE__ = …;</script>`. It must never
contain a `</script>` in any letter case, and `JSON.parse` of the output must give
back the original data exactly.

<details>
<summary>Hint 1 — where to look</summary>

Which program reads this text first — the JavaScript engine or something else?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

If no `<` survives, no tag can be closed, and JSON has a second way of writing `<`.

</details>

<details>
<summary>Solution</summary>

**Approach.** `JSON.stringify`, then replace `<` (and, for extra margin, `>` and
`&`) with their `\u` escapes. JSON reads them back as the same characters.

```js
const serializeState = (state) =>
  JSON.stringify(state)
    .replace(/</g, "\\u003c")
    .replace(/>/g, "\\u003e")
    .replace(/&/g, "\\u0026");

const state = { review: "</script><b>hi</b>", note: "Tom & Jerry" };
const out = serializeState(state);

console.log(out);
console.log(out.includes("</script>"));
console.log(JSON.stringify(JSON.parse(out)) === JSON.stringify(state));
```

```text
{"review":"\u003c/script\u003e\u003cb\u003ehi\u003c/b\u003e","note":"Tom \u0026 Jerry"}
false
true
```

**Edge cases handled.** A `</script>` breakout; `&` in ordinary text; the round trip
through `JSON.parse`. All were run above. Uppercase `</SCRIPT>` is covered because no
`<` survives at all (see W6).

**Uses ideas:** #10, #11

</details>

### B5 — Review the chat message

*Scheduled: feeds Week 13 — "SD: design a chat app (frontend)", which renders user messages · Mode: out loud*

**Task.** A teammate's message component is below. Every field of `msg` comes from
other users. Find every line that allows XSS, say which kind of sink it is, and give
the fix for each. Also name the line that is safe and why. (A code review exercise —
the component is not run; the behaviour of each pattern was verified in the deep
dive.)

```jsx
import { useEffect, useRef } from "react";

export default function Message({ msg }) {
  const previewRef = useRef(null);

  useEffect(() => {
    previewRef.current.innerHTML = msg.linkPreview;
  }, [msg.linkPreview]);

  return (
    <div className="message" {...msg.meta}>
      <a href={msg.author.profileUrl}>{msg.author.name}</a>
      <p>{msg.text}</p>
      <div dangerouslySetInnerHTML={{ __html: msg.formatted }} />
      <div ref={previewRef} />
    </div>
  );
}
```

<details>
<summary>Hint 1 — where to look</summary>

Walk the JSX line by line and ask, for each piece of `msg`, which context it lands in.
Don't forget the code that runs outside the JSX.

</details>

<details>
<summary>Hint 2 — the key idea</summary>

React protects text children and attribute values only; four of the six uses of
`msg` take a different route.

</details>

<details>
<summary>Solution</summary>

**Approach.** Check each use of `msg` against the list of ways around React in the
deep dive.

| Line | Sink | Fix |
| --- | --- | --- |
| `previewRef.current.innerHTML = msg.linkPreview` | DOM API behind React's back | Render the preview from structured fields (title, image URL) as text and checked URLs, or sanitize |
| `{...msg.meta}` | Spreading user-controlled props — can inject `dangerouslySetInnerHTML` | Pick the fields you need explicitly |
| `href={msg.author.profileUrl}` | URL sink — `javascript:` runs on React 18 | `safeUrl()` from B2 |
| `dangerouslySetInnerHTML={{ __html: msg.formatted }}` | Raw HTML | `SafeHtml` from B3 (DOMPurify with an allowlist) |
| `{msg.author.name}` and `{msg.text}` | Text children | Safe — escaped by React |

**Uses ideas:** #6, #7, #8, #9

</details>

## Self-Check Questions

### Q1 — Beyond cookies

An attacker's XSS payload cannot read the session cookie because it is `HttpOnly`.
Name three harmful things it can still do.

<details>
<summary>Answer</summary>

Call your API as the user (read orders, change the address), read anything shown on
the page, and change the page — for example a fake "session expired, log in again"
form that sends the password to the attacker. The script runs in your origin with the
user's session for as long as the page is open (#1, #12).

</details>

### Q2 — Source or sink

In `el.innerHTML = new URLSearchParams(location.search).get("msg")`, which part is the
source, which is the sink, and what single change removes the bug if `msg` is
meant to be plain text?

<details>
<summary>Answer</summary>

The source is the `msg` query parameter, which an attacker controls through a link.
The sink is `innerHTML`, which parses HTML. Using `textContent` removes the sink:
the data becomes a text node and is never parsed (#2).

</details>

### Q3 — Why the kind matters

Why does it matter, during an incident, whether an XSS bug is stored, reflected or
DOM-based?

<details>
<summary>Answer</summary>

It tells you who is affected and where to look. Stored hits every viewer and needs
the bad data cleaned from the database as well as the code fixed. Reflected hits
only people who open a crafted link, and the server logs show those links. DOM-based
may leave no trace on the server at all, so the fix and the investigation are both
in client code (#3).

</details>

### Q4 — Escaped but still exploitable

Why can a value that was correctly HTML-escaped still execute when it is placed
inside an `onclick="…"` attribute?

<details>
<summary>Answer</summary>

The HTML parser decodes entities in attribute values before the JavaScript engine
runs them, so `&#39;` becomes `'` again and can close the JS string. HTML escaping
protects the HTML layer, not the JavaScript layer inside it. Keep untrusted data out
of event handlers (#4).

</details>

### Q5 — What if `<script>` did run?

`innerHTML` never runs inserted `<script>` elements. Why does this rule protect so
little?

<details>
<summary>Answer</summary>

Because there are many other ways to run code: any element with an event-handler
attribute (`<img onerror>`, `<svg onload>`), `javascript:` links, iframes. The rule
removes one tag, while the payload only needs one of the others (#5).

</details>

### Q6 — No escaping on the client

React's client renderer does not escape strings at all. Why is it still safe?

<details>
<summary>Answer</summary>

It never builds an HTML string. It creates text nodes and sets attributes through
DOM APIs, so the HTML parser never runs on the data. Escaping is only needed when
data is about to be parsed, which is why the server renderer, which does build HTML,
escapes (#6).

</details>

### Q7 — The effect that undoes React

Why does `useEffect(() => { ref.current.innerHTML = bio; })` reintroduce XSS in an
otherwise React-rendered component?

<details>
<summary>Answer</summary>

React's protection applies only to what goes through its renderer. Writing
`innerHTML` through a ref is a direct DOM write that React never sees, so the browser
parses `bio` as HTML (#9).

</details>

### Q8 — Hydration data

In a hand-written SSR setup, why isn't `JSON.stringify` enough when you write the
initial state into a `<script>` tag?

<details>
<summary>Answer</summary>

The HTML parser reads the page before the JavaScript engine does, and it ends the
script at the first `</script>`, in any letter case, even inside a JSON string. The
rest is parsed as HTML. Escaping `<` as `\u003c` keeps the data identical for
`JSON.parse` and leaves no end tag for the parser (#10).

</details>

### Q9 — "We sanitize in the API"

A backend engineer says: "We strip HTML from all input before saving, so the
frontend doesn't need to worry." Give two reasons this is not enough.

<details>
<summary>Answer</summary>

The API doesn't know the output context — stripped text can still be a
`javascript:` URL or break an `onclick`. Data from other paths (old rows, imports,
other services) never went through that filter. Also, if input is *escaped* rather
than stripped, React escapes it again and users see `&amp;` (#11).

</details>

### Q10 — Which layer?

Your site has a reviewed, escaped codebase. Why add CSP as well, and what does CSP
not do?

<details>
<summary>Answer</summary>

Because one missed sink is enough. CSP can stop an injected inline script from
running and block scripts from unknown origins, which limits the damage of a missed
bug. It does not fix the injection, and a weak policy (for example one allowing
inline scripts) does little. It is its own Week 8 doc (#12).

</details>

## Explain It Back

### E1 — The two-minute version

Explain XSS and React's protection to a new teammate in two minutes, starting from
the analogy in [brief.md](brief.md).

<details>
<summary>Rubric</summary>

- Starts from the teacher who obeys notes and maps the teacher to the browser's parser.
- Says what XSS gives the attacker: your origin's powers, as the user.
- Names stored, reflected and DOM-based by where the payload lives.
- Explains why React text is safe (text nodes / escaping, quote marks in the story).
- Names at least three gaps: `dangerouslySetInnerHTML`, URLs, refs/`innerHTML`,
  spread props, SSR state.
- Ends with "fix at the sink; other layers only limit damage".

</details>

### E2 — "React protects us, right?"

Your interviewer says: "We use React, so XSS isn't really a concern for us, right?"
Answer.

<details>
<summary>Rubric</summary>

- Agrees on the default: text children and attribute values are escaped.
- Says why: no HTML parsing of data on the client; escaping in SSR.
- Lists the gaps with one fix each: DOMPurify, protocol allowlist, no `innerHTML`
  through refs, no spreading user objects, escaping `<` in SSR state.
- Mentions that React 18 only warns about `javascript:` URLs.
- Adds defense in depth: CSP, `HttpOnly`, re-auth for sensitive actions.
- Stays calm and precise — "mostly, with five exceptions", not "no".

</details>

### E3 — Why not filter on input?

Your interviewer asks why you encode at output instead of cleaning everything once
when it is saved. Answer.

<details>
<summary>Rubric</summary>

- The output context isn't known at input time, and the contexts need different
  treatment.
- Other paths into the data skip an input filter.
- Escaping before storage double-encodes under React (users see `&amp;`).
- Store what the user typed; encode or sanitize per sink.
- Input validation is still useful for format rules (length, type), but it is not
  the XSS defense.

</details>
