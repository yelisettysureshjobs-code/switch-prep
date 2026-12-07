# XSS — Stored, Reflected, DOM, and How React Protects You — Deep Dive

> **Track:** SD · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0 (react 19.3.1, react-dom 19.3.1, dompurify 3.5.1, jsdom 29.1.1); Chrome 158.0.8127.37 · **Generated:** 2026-12-07

## Why It Exists

**Primer — how the browser reads a page.** The browser receives HTML as one long
string and runs an **HTML parser** over it, turning tags into elements. A `<script>`
element's content is handed to the JavaScript engine. Many attributes are also code
or addresses: `onerror="…"` and `onclick="…"` are JavaScript that runs when that
event fires; `href` and `src` are URLs the browser will load or follow. Everything
the parser produces runs with the full powers of the page's **origin** — its cookies,
its storage, and its right to call its own API.

Running example for every file in this set (Illustrative): a shop's product page
shows customer reviews. A reviewer submits this review:

```text
<img src=x onerror=alert(1)>
```

The obvious way to show a review is to paste it into the page's HTML. Here is a
complete server doing that for a search box instead of a review — one line of
template string:

```js
const http = require("http");

http.createServer((req, res) => {
  const q = new URL(req.url, "http://localhost").searchParams.get("q");
  res.setHeader("Content-Type", "text/html");
  res.end(`<p>Results for ${q}</p>`);
}).listen(4567);
```

Verified in Chrome 158 (headless, driven by Playwright): opening
`http://localhost:4567/?q=shoes` shows "Results for shoes". Opening the same URL with
`q` set to the review text above opened an `alert(1)` dialog. The server meant to
print some words; the browser was handed a tag, so it built an image, the image
failed to load, and the `onerror` code ran. Swap `alert(1)` for "read this user's
orders and send them to me" and that is the whole problem.

The story is in [brief.md](brief.md), Explain It Like I'm 5: a teacher reads notes
from a box out loud and does what they say.

## Level 1 — Intuition

*(Idea 1)* **XSS** (cross-site scripting) means someone else's code runs inside your
page. It runs in your origin, so it can do anything your own JavaScript can do while
the victim is looking at the page: read what is on screen, call your API as the
victim, change their address, or show a fake login form. Stealing a cookie is just
one of the things it can do.

*(Idea 2)* Every XSS bug has the same shape. Data comes in from somewhere the
attacker can influence — a **source** (a review, a URL, a username). It travels
through your code and ends up somewhere the browser treats as instructions — a
**sink** (HTML being parsed, a URL being followed, a string being run as code). The
bug is never "bad data exists"; it is "that data reached a sink without being made
harmless for it".

```text
source                     your code                       sink
review text   ───────▶  stored, fetched, rendered  ───────▶  HTML parser
URL ?q=…                (never changes its meaning)          onerror runs
location.hash
```

The fix is one of two moves at the sink: present the data so the parser sees only
text (**escaping**), or remove the dangerous parts before it reaches the parser
(**sanitizing**). Level 2 shows which one applies where.

**Recap:** XSS gives the attacker your page's powers, not just a cookie. It happens
when attacker-influenced data from a source reaches a sink that parses it as code.

**Check yourself (C1):** A page shows `Hello, {name}` where `name` comes from the URL.
Name the source and the sink.

<details>
<summary>Answer</summary>

The source is the URL parameter, which anyone can put into a link they send to the
victim. The sink is whatever writes `name` into the page. If it writes it as HTML,
the parser runs any tags inside it. If it writes it as text, there is no sink and
no bug.

</details>

## Level 2 — How It Actually Works

### The three kinds — where the payload lives

*(Idea 3)* The same review payload can reach Priya's browser in three ways. They
differ in where the payload is kept and who inserts it into the page:

| Kind | Where the payload lives | Who puts it into the page | Who is hit |
| --- | --- | --- | --- |
| **Stored XSS** | Your database (a review, a profile bio) | Your server or app, when anyone views it | Every viewer, with no click needed |
| **Reflected XSS** | The request itself (`?q=…`) | Your server, echoing it back in the response | Whoever opens the crafted link |
| **DOM-based XSS** | The URL or other client-side data (`#…`, `postMessage`) | Your own client JavaScript | Whoever opens the crafted link — the server may never see the payload |

```mermaid
sequenceDiagram
    participant A as Attacker
    participant S as Shop server
    participant DB as Reviews DB
    participant P as Priya's browser
    A->>S: POST review with payload
    S->>DB: save review as-is
    P->>S: GET product page
    S->>DB: load reviews
    S->>P: HTML with payload inside
    P->>P: parser builds img, onerror runs
```

The search server in Why It Exists is reflected XSS. Verified in Chrome 158: storing
the payload as a review and rendering reviews with
``reviews.map((r) => `<p>${r}</p>`)`` opened the alert in a fresh browser context
that only visited the product page — stored XSS hits every visitor.

DOM-based XSS needs no server bug at all:

```html
<p id="out"></p>
<script>
  const out = document.getElementById("out");
  out.innerHTML = decodeURIComponent(location.hash.slice(1));
</script>
```

Verified in Chrome 158: opening this file with `#` followed by the URL-encoded
payload opened `alert(1)`. Browsers do not send the part of the URL after `#` to the
server, so server logs and server-side filters never see this payload.

### Context decides the defense

*(Idea 4)* **Escaping** (also called output encoding) rewrites the characters that
mean something to the parser so that they show up as ordinary characters. For HTML
text that means `<` → `&lt;`, `>` → `&gt;`, `&` → `&amp;`, and both quote
characters. The usual hand-rolled version:

```js
const escapeHtml = (s) =>
  s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;").replace(/'/g, "&#39;");

console.log(escapeHtml("<img src=x onerror=alert(1)>"));
console.log(escapeHtml("javascript:alert(1)"));
console.log(escapeHtml("');alert(1);//"));
```

```text
&lt;img src=x onerror=alert(1)&gt;
javascript:alert(1)
&#39;);alert(1);//
```

Line 1 is now safe to put between tags. Line 2 is unchanged — there is nothing to
escape — yet put into an `href` it is a clickable script. Line 3 looks escaped, but
watch it inside an event-handler attribute:

```js
const http = require("http");

const escapeHtml = (s) =>
  s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;").replace(/'/g, "&#39;");

http.createServer((req, res) => {
  const q = escapeHtml(new URL(req.url, "http://localhost").searchParams.get("q") ?? "");
  res.setHeader("Content-Type", "text/html");
  res.end(`<script>const search = (t) => console.log("search: " + t);</script>
<button onclick="search('${q}')">Search again</button>`);
}).listen(4567);
```

Verified in Chrome 158. With `q=shoes`, clicking the button logged `search: shoes`.
With `q=');alert(1);//`, the server sent:

```text
<button onclick="search('&#39;);alert(1);//')">Search again</button>
```

and clicking the button logged `search: ` and then opened `alert(1)`.

```text
step  what happens                             the onclick code is now
1     server HTML-escapes ' to &#39;           search('&#39;);alert(1);//')
2     parser reads the attribute value and     search('');alert(1);//')
      decodes &#39; back to ' (its job)
3     JS engine runs the decoded value         call search(''), then alert(1)
```

The escaping was correct for HTML and wrong for the JavaScript running inside that
HTML. Each **context** — HTML text, a quoted attribute, a URL, a JavaScript string,
CSS — has its own special characters and needs its own encoding. The safe default is
to keep untrusted data out of the code contexts (`onclick`, `<script>`, `style`)
entirely.

### `innerHTML` and the script that never runs

*(Idea 5)*

```html
<div id="a"></div>
<div id="b"></div>
<script>
  document.getElementById("a").innerHTML = "<script>alert(2)<\/script>";
  document.getElementById("b").innerHTML = "<img src=x onerror=alert(1)>";
</script>
```

Verified in Chrome 158: exactly one dialog opened, and it was `alert(1)`. The HTML
Standard marks `<script>` elements inserted through `innerHTML` so that they never
execute (MDN's `Element.innerHTML` page covers this under security considerations),
but every other element is real. The `<img>` really loads, really fails, and its
`onerror` handler really runs — as would `<svg onload>`, `<iframe src>`, or a link
the user clicks. "Scripts don't run" protects against almost nothing.

### Why React is safe by default

**Primer — JSX and React elements.** JSX is shorthand: `<p title={t}>{review}</p>`
compiles to `createElement("p", { title: t }, review)`, which returns a plain object
called a **React element** — a description of what to show, not a DOM node. React
renders a tree of these. On the client, `react-dom` creates or updates real DOM
nodes to match. On the server, `react-dom/server` turns the same tree into an HTML
string. The snippets below call `createElement` (aliased `h`) so they run in plain
Node after `npm i react react-dom`.

*(Idea 6)*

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

This one program is the map of the whole topic:

```text
line  what React was given                result               why
1     review as a child (text)            escaped - safe       text is never parsed
2     attacker tries to close the quote   " became &quot;      attribute value escaped
3     review via dangerouslySetInnerHTML  raw HTML - UNSAFE    you asked for HTML
4     javascript: URL in href             replaced by a throw  React 19 blocks it
```

Lines 1 and 2 are the default, and they are why React is called XSS-safe. Line 1
**escapes** `<` in a string child. Line 2 escapes the quote, so the payload cannot
leave the `title` attribute and start an `onmouseover` attribute. On the client
there is no escaping at all, because there is no HTML string — React puts text
straight into a **text node** (a DOM node that holds only characters) and sets
attributes through DOM APIs, so the HTML parser never sees the data. Verified in
Chrome 158 with the same review rendered by `createRoot` in a JSX app: the
paragraph's `innerHTML` read back as `&lt;img src=x onerror=alert(1)&gt;` and it had
`0` child elements — the review exists only as characters.

React also refuses to treat plain data as elements. A React element carries a
`$$typeof` marker that is a JavaScript Symbol:

```js
const { createElement: h } = require("react");
const el = h("p", null, "hi");
console.log(el["$$typeof"]);
console.log(JSON.stringify(el));
```

```text
Symbol(react.transitional.element)
{"type":"p","key":null,"props":{"children":"hi"},"_owner":null,"_store":{}}
```

JSON cannot hold a Symbol, so the marker disappears when the element is serialized.
An object that arrives as JSON from an API therefore can never pass as an element:

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const fromApi = JSON.parse(
  '{"type":"img","props":{"src":"x","onError":"alert(1)"}}'
);
try {
  console.log(renderToString(h("p", null, fromApi)));
} catch (err) {
  console.log(err.message.split("\n")[0]);
}
```

```text
Objects are not valid as a React child (found: object with keys {type, props}). …
```

### `dangerouslySetInnerHTML` — the off switch

*(Idea 7)* Line 3 of the map above is React doing exactly what the prop's name says:
it sets the element's `innerHTML`, and everything in Idea 5 applies. Verified in
Chrome 158: the JSX app containing
`<p dangerouslySetInnerHTML={{ __html: review }} />` opened `alert(1)` on load.
React's own docs for the prop say that untrusted HTML there risks an XSS
vulnerability.

Escaping cannot help here, because escaped HTML would show the tags as text and you
wanted formatting. Here the move is **sanitizing**: parse the HTML, keep a short
**allowlist** of harmless tags and attributes, and drop everything else. DOMPurify is
the library usually used for this. In Node it needs a DOM, so `jsdom` supplies one:

```js
const { JSDOM } = require("jsdom");
const createDOMPurify = require("dompurify");

const DOMPurify = createDOMPurify(new JSDOM("").window);
const review = "<b>Great fit</b> <img src=x onerror=\"alert(1)\"><script>alert(2)</script>";
console.log(DOMPurify.sanitize(review));
```

```text
<b>Great fit</b> <img src="x">
```

The bold text stays, the `onerror` handler and the script are gone. Sanitize **at
the sink** — right where the string becomes `__html` — so that every path into that
sink is covered and the sanitizer version that runs is the one you maintain.

### URLs are their own sink

*(Idea 8)* Line 4 of the map: the payload is in an attribute, so escaping happened,
but escaping `javascript:alert(1)` changes nothing (Idea 4). A **`javascript:` URL**
runs its text as code when it is followed. A profile "website" field rendered as
`<a href={user.website}>` is the classic place this shows up.

| React version | `href="javascript:…"` |
| --- | --- |
| Before 16.9 | Rendered as given; clicking runs it |
| 16.9 to 18.x | Still runs; a warning is logged (React 16.9 release notes) |
| 19.x (19.3.1 run here) | Replaced with a URL that throws; verified in Chrome 158 that clicking raised `React has blocked a javascript: URL as a security precaution.` and no alert ran |

That the block began exactly in 19.0 is (recalled — verify). React 18 apps are still
common, so the safe habit does not depend on the React version: check the
**protocol** of any user-supplied URL against an allowlist (`https:`, `http:`,
`mailto:`) before rendering it. Practice B2 has you build one.

**Recap:** Stored, reflected and DOM-based differ only in where the payload lives and
who inserts it. React's default — escape text and attribute values, and never accept
data as elements — closes the HTML sink. `dangerouslySetInnerHTML` reopens it (fix:
sanitize at the sink), and URLs are a separate sink (fix: allowlist the protocol).

**Check yourself (C2):** A React 18 app renders `<a href={profile.site}>` and
`<p>{profile.bio}</p>`. Which one can run a script, and what input does it take?

<details>
<summary>Answer</summary>

The link. The bio is a text child, so React escapes it (client: a text node). The
`href` takes any URL, and React 18 only warns about `javascript:alert(1)`, so a
click runs it. Allowlist the protocol before rendering.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| The teacher who reads notes out loud and obeys them | The browser parsing HTML and running what it finds | 1 |
| The note box anyone can drop notes into | A source: reviews, URL parameters, profile fields | 2 |
| A note left in the box for every class to hear | Stored XSS | 3 |
| A note the trickster hands one child to give the teacher | Reflected XSS | 3 |
| A note the teacher picks up from the floor herself | DOM-based XSS — your client code fetches the payload | 3 |
| Reading the note inside quote marks: "This note says…" | Escaping | 4, 6 |
| A teacher who always uses quote marks | React's default rendering | 6 |
| "Read this one without quote marks, please" | `dangerouslySetInnerHTML` | 7 |
| Crossing out the bossy sentences, then reading the rest | Sanitizing with an allowlist | 7 |
| A note pinned on a door: "whoever opens this, shout" | A `javascript:` URL in `href` | 8 |

**Where the analogy breaks:**

- Quote marks work the same everywhere in the story. In a page they don't: the
  correct encoding depends on the context (Idea 4), and HTML quoting inside an
  `onclick` is undone by the parser.
- The teacher can only obey commands. An XSS payload can sit and wait, read
  everything on the page, and send it away quietly — nobody sees an alert.
- In the story the bossy note is obvious. Real payloads hide in harmless-looking
  attributes and URL tricks such as `java\tscript:` (see Misconceptions & Traps).

## Level 3 — The Formal Picture

### Every sink, not just the famous one

*(Idea 9)* React escapes only what goes through its own rendering. Anything that
hands a string to a parser by another route skips that protection:

| Route around React | Example | Why React cannot help |
| --- | --- | --- |
| `dangerouslySetInnerHTML` | `<div dangerouslySetInnerHTML={{ __html: bio }} />` | You asked for HTML (Idea 7) |
| Refs and DOM APIs | `ref.current.innerHTML = bio` in `useEffect`; `insertAdjacentHTML`; `document.write` | React does not see this write |
| String-to-code APIs | `eval(s)`, `new Function(s)`, `setTimeout(s, 0)` with a string | Runs the string as JavaScript |
| Unchecked URLs | `href`, `src`, `formAction`, `window.location = url` | A URL can be code (Idea 8) |
| Spreading user-controlled props | `<div {...userProps} />` | The data chooses which props exist |
| Third-party HTML producers | Markdown renderers, rich-text editors, embed widgets | Their output is HTML for your HTML sink |

The spread case is easy to miss. If the object comes from JSON, the attacker picks
the keys, including the off switch:

```js
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const userProps = JSON.parse(
  '{"className":"bio","dangerouslySetInnerHTML":{"__html":"<img src=x onerror=alert(1)>"}}'
);
console.log(renderToString(h("div", userProps)));
```

```text
<div class="bio"><img src=x onerror=alert(1)></div>
```

The `$$typeof` check from Idea 6 protects **children**, not **props**. A JSON
object with an `__html` key is an ordinary object, so `dangerouslySetInnerHTML`
accepts it. Spread only objects you built yourself, or pick fields explicitly.

### Server-rendered state inside `<script>`

**Primer — SSR and hydration.** With server-side rendering (SSR) the server runs
your React components and sends finished HTML, so the page appears before the
JavaScript loads. The client then **hydrates**: React re-runs the same components
in the browser and attaches event handlers to the existing HTML. For the client to
render the same thing, the server also sends the data it used — usually as JSON
written into a `<script>` tag (`window.__STATE__ = {…}`). Frameworks such as Next.js
do this for you; a hand-written SSR setup has to do it itself.

*(Idea 10)* That JSON is written into HTML, so the HTML parser reads it first. The
parser ends a script element at the first `</script>`, even inside a JavaScript
string:

```js
const state = { review: "</script><img src=x onerror=alert(1)>" };
const json = JSON.stringify(state);

const unsafe = `<script>window.__STATE__ = ${json};</script>`;
const safe = `<script>window.__STATE__ = ${json.replace(/</g, "\\u003c")};</script>`;
console.log(unsafe.split("</script>").length - 1);
console.log(safe.split("</script>").length - 1);
console.log(JSON.parse(json.replace(/</g, "\\u003c")).review === state.review);
```

```text
2
1
true
```

Verified in Chrome 158: a file containing the `unsafe` line raised a syntax error
(the script was cut in half) and then opened `alert(1)`, because the `<img>` that
followed was parsed as HTML. `JSON.stringify` makes valid JavaScript, not HTML-safe
JavaScript. Replacing `<` with `\u003c` means the string never contains
`</script>`, and since `\u003c` is just another way of writing `<` in JSON, the data
comes back unchanged (`true`). React's escaping does not cover this, because this
string never goes through React's renderer.

### Encode on output, in context

*(Idea 11)* The rule this topic converges on, as the OWASP Cross Site Scripting
Prevention Cheat Sheet states it (named, not opened in this run):

| Where the data lands | Treatment | In a React app |
| --- | --- | --- |
| HTML text | HTML-escape | Automatic: a text child |
| Quoted attribute value | Attribute-escape | Automatic: a prop |
| URL attribute | Allowlist the protocol | Your job (React 19 blocks only `javascript:`) |
| HTML you want rendered | Sanitize with an allowlist | Your job: DOMPurify at the sink |
| Inside `<script>` | JSON plus escaping `<` | Your job if you write SSR by hand |
| Event handlers, `eval`, CSS | Never put untrusted data here | Use event props and data instead |

**Encode at output, not input.** The database should hold what the user typed.
Escaping on the way in seems tidy, but three things go wrong. You don't yet know
which context the data will land in (Idea 4). Data that was already in the database
or comes in through a different API stays unescaped. And React escapes again on the
way out, so the user sees garbage — Misconceptions & Traps shows the run.

### Defense in depth

**Primer — cookies.** Your cookies topic docs (Week 7) cover this. The one idea
needed here: a cookie set with `HttpOnly` cannot be read by page JavaScript
(`document.cookie` hides it), but the browser still attaches it automatically to
matching requests — including requests that page JavaScript starts.

*(Idea 12)*

```js
const http = require("http");

const page = `<script>
  console.log("document.cookie: " + JSON.stringify(document.cookie));
  fetch("/api/me").then((r) => r.json()).then((me) => console.log("as victim: " + me.user));
</script>`;

http.createServer((req, res) => {
  if (req.url === "/api/me") {
    const loggedIn = (req.headers.cookie ?? "").includes("sid=u42");
    return res.end(JSON.stringify({ user: loggedIn ? "priya" : null }));
  }
  if (req.url === "/login") res.setHeader("Set-Cookie", "sid=u42; HttpOnly; Path=/");
  res.setHeader("Content-Type", "text/html");
  res.end(req.url === "/login" ? "logged in" : page);
}).listen(4567);
```

Verified in Chrome 158, visiting `/login` and then `/`, the browser console showed:

```text
document.cookie: ""
as victim: priya
```

The page's script — standing in for an injected one — could not read the session
cookie, and it did not need to: it used the session from inside the victim's
browser. `HttpOnly` stops the stolen cookie from being used later on the attacker's
own machine. It does nothing about what the script does while the page is open. So
the layers are:

```text
layer                         stops                                owned by
1 escape / sanitize at sink   the injection itself                 your code (this doc)
2 CSP                         inline and unknown scripts running   response header
3 Trusted Types               strings reaching DOM sinks unchecked CSP directive
4 HttpOnly session cookie     cookie theft for later replay        Set-Cookie
5 re-auth for big actions     silent password / address changes    your API
```

Only layer 1 fixes the bug. Layers 2–5 limit the damage when layer 1 misses. CSP
is its own Week 8 doc — here it is only named. Trusted Types has not shipped in every
browser (recalled — verify which ones).

**Recap:** React only protects what passes through its renderer. Refs, `eval`,
unchecked URLs, spread props, third-party HTML and hand-written SSR state all
bypass it. Encode at output for the exact context; the other layers limit damage but
don't fix the bug.

**Check yourself (C3):** An SSR page writes
`<script>window.__USER__ = ${JSON.stringify(user)}</script>`. The user's display name
is attacker-controlled. Is the page vulnerable, and what is the one-line fix?

<details>
<summary>Answer</summary>

Yes. A name containing `</script>` closes the script element early, and whatever
follows is parsed as HTML. Fix: `JSON.stringify(user).replace(/</g, "\\u003c")`, or
a serializer that escapes `<`.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| React client vs React SSR | Client: no HTML string, text goes into text nodes. SSR: the string is escaped (`&lt;`, `&quot;`) | Both shown above, react-dom 19.3.1 |
| `javascript:` in `href` | Renders and runs; then warns; then blocked with a throwing URL | Warn: React 16.9 (release notes). Block: verified in 19.3.1, start version (recalled — verify) |
| `innerHTML` with `<script>` vs other tags | Inserted scripts never run; event-handler attributes do | HTML Standard; verified in Chrome 158 |
| Server-rendered page vs single-page app | Reflected/stored XSS needs a server that writes HTML; DOM-based XSS needs only client JS | Shown above |
| Vanilla JS | No default protection: `textContent` is the safe text sink, `innerHTML` is the unsafe one | Shown above (the DOM-based page) |

## Compared With What You Know

Your intake reported no prior XSS knowledge, so each comparison starts from the
neighbour the plan has already covered or will cover soon.

| Aspect | CSRF | XSS |
| --- | --- | --- |
| Where the attacker's code runs | On the attacker's own site | Inside your page, in your origin |
| What it can do | Send a blind request that carries the cookie | Anything your JS can do, and read the responses |
| `SameSite` cookies help? | Yes — `Lax`/`Strict` block many cases | No — the requests are same-site |
| CSRF tokens help? | Yes | No — the script can read the token from the page |

**Tell them apart:** if the attacker's code runs on your origin it is XSS; if it
only makes the victim's browser send a request from elsewhere it is CSRF — and XSS
defeats every CSRF defense.

| Aspect | CORS | XSS |
| --- | --- | --- |
| What it is | Rules for letting another origin read your responses | A bug that runs code inside your origin |
| Relevance to the other | Does not stop XSS: the injected script is same-origin | Never needs CORS permission |

**Tell them apart:** CORS is about other origins reading your API; XSS means the
attacker is no longer another origin.

| Aspect | SQL injection | XSS |
| --- | --- | --- |
| Which parser is tricked | The database's SQL parser | The browser's HTML/JS/URL parsers |
| Who is the victim | Your database, on the server | Your users, in their browsers |
| The fix | Parameterized queries (data never parsed as SQL) | Context encoding and sanitizing at the sink |

**Tell them apart:** same root cause — data parsed as code — with a different parser
and a different victim.

| Aspect | CSP | XSS defenses in this doc |
| --- | --- | --- |
| What it is | A response header limiting which scripts may run | Code that stops injection at the sink |
| Fixes the bug? | No — it limits the damage | Yes |

**Tell them apart:** escaping and sanitizing stop the injection; CSP stops an
injected script from running or loading. You want both.

## Where It's Used

1. **Product reviews and Q&A on a shop** — Illustrative. The running example. A
   React text child is enough; formatted reviews mean `dangerouslySetInnerHTML` plus
   DOMPurify.
2. **React's own documentation** — Documented. The `dangerouslySetInnerHTML` entry in
   [React's common components reference](https://react.dev/reference/react-dom/components/common)
   warns that untrusted HTML there risks an XSS vulnerability, and the
   [React 16.9 release notes](https://legacy.reactjs.org/blog/2019/08/08/react-v16.9.0.html)
   deprecated `javascript:` URLs with a profile-website example like the one in
   Idea 8.
3. **Search result pages** — Illustrative. "Results for …" echoed by a
   server-rendered page is the textbook reflected XSS. In a React search page the
   same text child is safe.
4. **The Samy worm on MySpace (2005)** — Documented in its author's own write-up
   (not opened in this run): stored XSS in a profile that copied itself to every
   viewer's profile and spread to over a million accounts in about a day (recalled —
   verify).
5. **Your own code** — the intake did not surface any, so there is no example from
   your stack here. Check your project later for `dangerouslySetInnerHTML`,
   `innerHTML` and `href={…}` fed from user data.

## Misconceptions & Traps

Your intake reported no prior model and no code, so these are the common beliefs,
most dangerous first.

**"React prevents XSS."**
*Why it seems right:* text children and props really are escaped, and most React
code never touches the exceptions.
*Why it is wrong:* the map in Level 2, line 3 shows `dangerouslySetInnerHTML`
passing the payload raw, and the spread-props run in Level 3 produces
`<div class="bio"><img src=x onerror=alert(1)></div>` without the component ever
mentioning `dangerouslySetInnerHTML`.
*The correct model:* React escapes what goes through its renderer as text or as an
attribute value. HTML you inject on purpose, URLs, refs, `eval` and hand-written SSR
state are still yours to handle.

**"`innerHTML` is safe because inserted scripts don't run."**
*Why it seems right:* it is true that inserted `<script>` elements don't run.
*Why it is wrong:* in the `innerHTML` test in Level 2, `alert(2)` in the script never
ran, but `alert(1)` in `<img onerror>` did — verified in Chrome 158.
*The correct model:* every tag except `<script>` is real, and many tags run code.
Use `textContent` for text, and a sanitizer for HTML.

**"HTML-escape everything and you're safe anywhere."**
*Why it seems right:* it is the correct fix for HTML text, which is the most common
sink.
*Why it is wrong:* in the `onclick` run, `&#39;` was decoded back to `'` before the
JavaScript ran, and `alert(1)` opened. `escapeHtml("javascript:alert(1)")` returns it
unchanged.
*The correct model:* each context needs its own encoding, and some contexts (event
handlers, `<script>`) should never contain untrusted data.

**"`HttpOnly` cookies stop XSS."**
*Why it seems right:* the classic payload steals `document.cookie`, and `HttpOnly`
hides it.
*Why it is wrong:* the HttpOnly run printed `document.cookie: ""` and then
`as victim: priya` — the script used the session without ever reading it.
*The correct model:* `HttpOnly` blocks one thing, the cookie leaving the browser.
The attacker's script still acts as the user for as long as the page is open.

**"Block `javascript:` with a `startsWith` check."**
*Why it seems right:* that is what the dangerous URLs look like.
*Why it is wrong:*

```js
const naiveIsSafe = (url) => !url.startsWith("javascript:");

console.log(naiveIsSafe("javascript:alert(1)"));
console.log(naiveIsSafe(" JaVaScRiPt:alert(1)"));
console.log(naiveIsSafe("java\tscript:alert(1)"));
console.log(new URL("java\tscript:alert(1)").protocol);
```

```text
false
true
true
javascript:
```

The URL parser lowercases the scheme and removes tabs and newlines, so the last two
inputs are `javascript:` URLs to the browser even though the check calls them safe.
*The correct model:* parse with `new URL()` and allow only the protocols you want.
Don't try to list the bad ones.

**"Sanitize on input, store clean data, render it anywhere."**
*Why it seems right:* the dangerous characters are dealt with once, in one place.
*Why it is wrong:*

```js
// WRONG — escapes on input, so React escapes a second time on output
const { createElement: h } = require("react");
const { renderToString } = require("react-dom/server");

const escapeHtml = (s) =>
  s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");

const storedReview = escapeHtml("Tom & Jerry <3");
console.log(storedReview);
console.log(renderToString(h("p", null, storedReview)));
```

```text
Tom &amp; Jerry &lt;3
<p>Tom &amp;amp; Jerry &amp;lt;3</p>
```

The user now sees `Tom &amp; Jerry &lt;3` on screen. Meanwhile the same stored
string in an `href` or `onclick` is still not safe (Idea 4).
*The correct model:* store what the user typed; encode or sanitize at each sink,
for that sink's context.

**"JSON from my API could smuggle React elements into the page."**
*Why it seems right:* a React element is just an object, and so is parsed JSON.
*Why it is wrong:* the `fromApi` run in Level 2 throws
`Objects are not valid as a React child` — JSON cannot carry the `$$typeof` Symbol.
*The correct model:* children are safe. Props are the gap — spreading parsed JSON
onto an element can inject `dangerouslySetInnerHTML`.

## Limits & Trade-offs

| Choice | What it costs | When something else is better |
| --- | --- | --- |
| Plain text only (React text children) | No formatting for users | Always the default; switch only when formatting is a real requirement |
| Markdown rendered to HTML, then sanitized | A parser plus a sanitizer in the bundle, and a sanitizer to keep updated | When users need bold, lists and links — keep the allowlist small |
| Raw HTML from trusted authors (CMS) | Trust in every author account, forever | Sanitize anyway: author accounts get phished |
| Escaping state with `\u003c` | One `<` becomes 6 characters | Use the framework's serializer when there is one |
| HTML escaping in general | One `<` becomes 4 characters (`&lt;`); the review payload grows from 28 to 34 characters | Never skip it to save bytes |

React picks the safe default, and what's left to check is a short list you can
search for: `dangerouslySetInnerHTML`, `innerHTML`, `href={`, `eval` and `...props`.
The trade-off you actually make is how much formatting users get versus how much
sanitizing you take on.

## Interview Notes

**How it opens:** "What is XSS and how do you prevent it?" or, in a React round,
"Does React protect against XSS?" In frontend system design it shows up as one
security line under Optimizations in RADIO — your study method holds the framework.

**Follow-ups and the key idea of each reply:**

- *"So React makes you safe?"* — By default, for text and attribute values. Then list
  the escape hatches: `dangerouslySetInnerHTML`, URLs, refs/`innerHTML`, spread
  props, SSR state.
- *"We need rich text in comments."* — Markdown or HTML, then DOMPurify with a small
  allowlist at the sink, plus CSP as a second layer.
- *"Where do you store the token, then?"* — An `HttpOnly` cookie keeps the token
  from being stolen, but XSS can still act as the user. The real defense is not
  having XSS. CSRF then needs `SameSite` and/or tokens.
- *"Stored vs reflected vs DOM?"* — Where the payload lives and who inserts it, and
  that DOM-based payloads after `#` never reach the server.
- *"Why not sanitize on input?"* — The context isn't known yet, other paths into the
  database skip it, and React would double-encode it.

**Depth at 2 YOE:** the three types, React's default and its gaps, and one defended
trade-off (rich text versus sanitizing). Parser-differential attacks such as
mutation XSS are beyond this round.

**Under two minutes, out loud:** "XSS is attacker data getting parsed as code in my
page, so it runs as the user. It reaches the page stored in the database, reflected
from the URL, or through my own client JS. React escapes text and attributes by
default — on the client it never even builds HTML. The gaps are
`dangerouslySetInnerHTML`, URL props, refs and `innerHTML`, spreading
user-controlled props, and SSR state in a script tag. Fixes: sanitize at the sink
with DOMPurify, allowlist URL protocols, escape `<` in serialized state. Then CSP and
`HttpOnly` cookies to limit the damage if something slips through."
