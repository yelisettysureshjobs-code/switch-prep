# Cookies, SameSite, CORS Preflight & Credentials — Practice

> **Track:** SD · **Type:** concept · **Scheduled:** Week 7 · **Runtime:** Node v22.14.0; Chromium 150.0.7871.250 · **Generated:** 2026-12-07

## How to Use This File

Follow your study method. Work warm-ups from memory and explain the scenarios
out loud before opening answers. Build items use the mode stated on each item.
Answers and hints are collapsed; log your own results in your own notes.
Unless a question says otherwise, assume a top-level HTTPS shop page and a valid
API session, with no special browser privacy override.

## Warm-Up

Each takes 2–5 minutes. These programs inspect request configuration in Node;
they do not simulate browser CORS enforcement.

### W1 — Default

Predict the output.

```js
console.log(new Request("https://api.example.com/cart").credentials);
```

<details>
<summary>Output and why</summary>

```text
same-origin
```

This default excludes browser-managed credentials on a cross-origin request.
Idea #5.

</details>

### W2 — One option

Predict the output.

```js
console.log(new Request("https://api.example.com/cart", { credentials: "omit" }).credentials);
```

<details>
<summary>Output and why</summary>

```text
omit
```

`omit` requests no browser-managed credentials even for same-origin requests.
Idea #5.

</details>

### W3 — Two addresses

Predict the output.

```js
console.log(new URL("https://shop.example.com:443").origin === new URL("https://shop.example.com").origin);
```

<details>
<summary>Output and why</summary>

```text
true
```

The explicit default HTTPS port and the omitted default port normalize to the
same origin. Idea #1.

</details>

### W4 — Another address

Predict the output.

```js
console.log(new URL("https://shop.example.com:444").origin === new URL("https://shop.example.com").origin);
```

<details>
<summary>Output and why</summary>

```text
false
```

The non-default port changes the origin. It does not by itself change the site.
Idea #1.

</details>

## Spot It

Name the deciding rule within 60 seconds; do not write code.

### S1 — Two hosts

The shop is at `https://shop.example.com` and the API is at
`https://api.example.com`. A teammate says they share every browser boundary.

<details>
<summary>Answer</summary>

They are cross-origin but same-site. CORS may apply even though the same-site
cookie context can make `Lax` eligible. Ideas #1, #4, #6.

</details>

### S2 — Missing login

The API has stored a valid host-only session cookie. A cross-origin cart `GET`
uses default Fetch settings, and the API reports no cookie.

<details>
<summary>Answer</summary>

The default credentials mode is `same-origin`, so a cross-origin fetch omits
browser-managed credentials. Use `include` and then check the other eligibility
and CORS gates. Ideas #3, #5, #10.

</details>

### S3 — A failed call

An API log records a `GET`, but the page reports a CORS error.

<details>
<summary>Answer</summary>

The actual request reached the server; the browser can still reject the
response-sharing check. Do not infer that the server performed no action.
Ideas #6, #7.

</details>

### S4 — A missing call

A JSON `POST` produces an `OPTIONS` request in Network, but no `POST` reaches
the API. The `OPTIONS` response lacks the required allow headers.

<details>
<summary>Answer</summary>

Preflight failed, so the browser did not send the actual `POST`. Permit the
expected origin, method and headers on preflight and still validate the actual
request. Idea #8.

</details>

### S5 — Two ways to keep a value

The page saves a display preference in `localStorage`; a teammate expects the
browser to attach it automatically to every API request.

<details>
<summary>Answer</summary>

This is the Web Storage decoy: storage values are not automatically attached
to HTTP requests. An eligible cookie can be. Idea #2.

</details>

### S6 — A different credential

A client explicitly sends `Authorization: Bearer ...`; a teammate asks why the
browser sent an extra `OPTIONS` before the actual request.

<details>
<summary>Answer</summary>

The explicit `Authorization` header is not CORS-safelisted, so a cross-origin
request normally needs preflight and server permission for that header. This
is a bearer-token comparison, not evidence that a cookie was sent. Idea #8.

</details>

## Build It

### B1 — HTTP caching, CORS, cookies

*Scheduled: Week 7 · Mode: from memory*

**Task.** Build a local two-origin cart demonstration. One origin serves the
page; another sets a host-only session cookie and returns a cart response.
Show the cart with a credentialed request, and explain what changes when
credentials are omitted. Use loopback only; do not use a real session or secret.
For a complete pass, also explain the Week 7 HTTP caching boundary without
implementing a cache.

<details>
<summary>Hint 1 — where to look</summary>

Compare what the browser sent with what the page is permitted to read.

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Use separate, matching settings for cookie eligibility and cross-origin
response sharing.

</details>

<details>
<summary>Solution</summary>

**Approach.** Start two loopback servers on different ports. Allow only the
page's exact origin and request credentials on both the cookie-setting and cart
calls. This is a local demonstration: `topicMasteryDemo=demo` is not authentication, and
the `GET /login` route is not a production login design.

Save as a local `.js` file and run with Node. Open the printed page URL, press
the button, then inspect the two requests in browser developer tools. Delete
the `topicMasteryDemo` cookie from browser storage after the lab.

```js
const http = require("node:http");

let appOrigin;
const api = http.createServer((req, res) => {
  res.setHeader("Vary", "Origin");
  res.setHeader("Cache-Control", "no-store");
  if (appOrigin && req.headers.origin === appOrigin) {
    res.setHeader("Access-Control-Allow-Origin", appOrigin);
    res.setHeader("Access-Control-Allow-Credentials", "true");
  }
  if (req.url === "/login") {
    res.setHeader("Set-Cookie", "topicMasteryDemo=demo; HttpOnly; SameSite=Lax; Path=/");
    res.end("demo session");
    return;
  }
  if (req.url === "/cart") {
    const hasSession = (req.headers.cookie || "").split("; ")
      .includes("topicMasteryDemo=demo");
    res.setHeader("Content-Type", "application/json");
    res.end(JSON.stringify({ signedIn: hasSession }));
    return;
  }
  res.writeHead(404);
  res.end("Not found");
});

api.listen(0, "127.0.0.1", () => {
  const apiOrigin = `http://127.0.0.1:${api.address().port}`;
  const app = http.createServer((req, res) => {
    res.setHeader("Content-Type", "text/html; charset=utf-8");
    res.end(`<!doctype html>
<html lang="en"><title>Cookie lab</title>
<button id="run">Run demo</button><pre id="result"></pre>
<script>
document.getElementById("run").addEventListener("click", async () => {
  const result = document.getElementById("result");
  try {
    const login = await fetch("${apiOrigin}/login", { credentials: "include" });
    if (!login.ok) throw new Error("Login response failed");
    const cart = await fetch("${apiOrigin}/cart", { credentials: "include" });
    if (!cart.ok) throw new Error("Cart response failed");
    result.textContent = JSON.stringify(await cart.json());
  } catch (error) {
    result.textContent = "Request failed: " + error.message;
  }
});
</script></html>`);
  });
  app.listen(0, "127.0.0.1", () => {
    appOrigin = `http://127.0.0.1:${app.address().port}`;
    console.log(`Open ${appOrigin}`);
  });
});
```

**Edge cases.** Change the cart request to `omit` and inspect the server result;
remove the allow-origin header and inspect the console. The lab deliberately
does not implement real authentication, CSRF defenses, `OPTIONS`, or production
HTTPS. `Secure` is omitted only because this is an HTTP loopback demonstration.
HTTP caching decides reuse; it does not replace cookie eligibility or CORS.
Verified locally with Node v22.14.0 and Chromium 150: the included and omitted
credential variants produced different cart results.

**Uses ideas:** #1, #2, #3, #4, #5, #6, #7, #9, #10.

</details>

### B2 — XSS, CSRF, CSP, auth on the frontend

*Scheduled: Week 8 · Mode: out loud*

**Task.** The cart API accepts a form-like state-changing `POST` with a session
cookie. An unrelated site can submit a form to it. Explain what can reach the
API, what the attacking page can read, and which server checks must be designed.
Do not assume CORS or `SameSite` alone solves the problem.

<details>
<summary>Hint 1 — where to look</summary>

Separate the effect of a request from the visibility of its reply.

</details>

<details>
<summary>Hint 2 — the key idea</summary>

A form-like request can be sent without preflight, so protect the action itself.

</details>

<details>
<summary>Solution</summary>

**Approach.** The browser can submit the form without a CORS preflight; whether
a cookie accompanies it depends on its attributes and browser policy. The
attacking page's script cannot simply read a cross-origin response without
permission. Authenticate and authorize the action, use an appropriate CSRF
defense such as a session-bound anti-CSRF token, validate the request, and
avoid state changes on safe methods. Handle XSS and CSP as separate controls
in your Week 8 notes; `HttpOnly` does not stop a compromised page from making
eligible requests.

**Edge cases handled.** Missing cookie, cross-site `Lax` cookie, malicious
same-site origin, unreadable response.

**Uses ideas:** #4, #6, #7, #8, #12.

</details>

### B3 — Checkout + error/edge states

*Scheduled: Week 15 · Mode: out loud*

**Task.** A cross-origin JSON checkout `POST` fails. Describe what the UI should
show while waiting and after failure, then distinguish a rejected preflight
from an actual request whose response failed CORS. How would you avoid assuming
that a retry is harmless?

<details>
<summary>Hint 1 — where to look</summary>

Trace the last request the server actually received.

</details>

<details>
<summary>Hint 2 — the key idea</summary>

An unreadable response can follow a completed action; retry safety is a
server-and-client contract.

</details>

<details>
<summary>Solution</summary>

**Approach.** Show an in-progress state and, on failure, an actionable message
without claiming the order definitely failed. Inspect `OPTIONS`, the actual
`POST` and server logs: a failed preflight means the browser did not send that
actual request; a failed response check may follow a completed operation.
Use a server-supported idempotency key and status lookup before a retry; the
server must enforce the contract. The exact checkout implementation belongs
to its scheduled topic.

**Edge cases handled.** Slow response, rejected preflight, unreadable response
after a possible write, retry after an uncertain result.

**Uses ideas:** #7, #8, #9, #10, #12.

</details>

## Self-Check Questions

### Q1 — Boundaries

Which URL components define an origin, and what is different about a site?

<details>
<summary>Answer</summary>

An origin uses scheme, host and port. In the usual schemeful site calculation,
the scheme and registrable domain matter, not the port; the public suffix
determines the registrable domain. Idea #1.

</details>

### Q2 — Scope

Why can a host-only API cookie accompany a request initiated by a different host?

<details>
<summary>Answer</summary>

Cookie host matching checks the request destination, which is the API. Whether
it is actually sent also depends on credentials, `SameSite` and the other
cookie and privacy checks. Ideas #2, #3, #10.

</details>

### Q3 — Visibility

What does `HttpOnly` stop, and what does it not stop?

<details>
<summary>Answer</summary>

It stops JavaScript from reading the cookie through `document.cookie`. It
does not prevent the browser attaching an eligible cookie to a request initiated
by JavaScript. Idea #3.

</details>

### Q4 — A link and a fetch

How does explicit `SameSite=Lax` differ for a cross-site `fetch()` and a
top-level safe navigation?

<details>
<summary>Answer</summary>

The cross-site `fetch()` is not eligible for the `Lax` cookie. A top-level safe
navigation can be eligible, subject to all other cookie rules. Idea #4.

</details>

### Q5 — Client option

Why might `credentials: "include"` still send no cookie?

<details>
<summary>Answer</summary>

The cookie can fail host, path, expiry, `Secure`, `SameSite` or browser privacy
checks. `include` permits eligible credentials; it does not override those
independent restrictions. Ideas #5, #10, #11.

</details>

### Q6 — Response headers

What origin and credentials headers are needed to share a credentialed response
with the shop?

<details>
<summary>Answer</summary>

Return the exact allowed shop origin in `Access-Control-Allow-Origin` and
`Access-Control-Allow-Credentials: true`. `*` cannot authorize a credentialed
response; if the origin is selected dynamically, validate it and vary caches
on `Origin`. Idea #9.

</details>

### Q7 — Preflight

Why should a server not require the user's session cookie on the preflight?

<details>
<summary>Answer</summary>

Preflight requests normally exclude cookies. The server should answer whether
the origin, method and requested headers are permitted, then authenticate and
authorize the actual request. Idea #8.

</details>

### Q8 — Response effects

Why can a CORS error be a dangerous signal for a checkout retry?

<details>
<summary>Answer</summary>

The actual request may have reached the server and changed state before the
response failed CORS. A safe retry requires a server-enforced idempotency
contract or a status check, not an assumption that nothing happened. Idea #7.

</details>

### Q9 — Privacy

Why can a cross-site cookie fail despite `SameSite=None; Secure` and correct CORS?

<details>
<summary>Answer</summary>

Browser privacy settings can block or partition third-party cookie state.
The relevant policy depends on the browser and context, so test the intended
deployment rather than assuming universal behavior. Idea #11.

</details>

### Q10 — Security

Why is denying a page access to a response not enough to prevent CSRF?

<details>
<summary>Answer</summary>

A qualifying form-like request can be sent without preflight, and the server
can process it before any response is hidden. Server-side defenses must protect
the action independently of whether the attacker can read the reply. Idea #12.

</details>

## Explain It Back

### E1 — Teach a teammate

Explain the shop and API flow in two minutes, starting with the story.

<details>
<summary>Rubric</summary>

- Distinguish origin from site.
- Describe storing and sending a scoped cookie.
- Explain the credentials mode and `SameSite` as separate checks.
- Explain preflight and response sharing separately.
- Explain why server-side security is still needed.

</details>

### E2 — Defend a choice

Explain why you would prefer a same-site deployment for the cart when practical,
without claiming that it eliminates CORS or security work.

<details>
<summary>Rubric</summary>

- Distinguish same-site from same-origin.
- Explain cross-origin credentials and exact-origin CORS.
- Contrast cross-site privacy restrictions.
- Mention scoped cookies and application-level defenses.
- Describe what to inspect when a request fails.

</details>
