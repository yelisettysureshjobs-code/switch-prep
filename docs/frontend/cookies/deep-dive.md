# Cookies, SameSite, CORS Preflight & Credentials — Deep Dive

> **Track:** SD · **Type:** concept · **Scheduled:** Week 7 · **Runtime:** Node v22.14.0; Chromium 150.0.7871.250 · **Generated:** 2026-12-07

## Why It Exists

You sign in on `https://shop.example.com`, then the page asks
`https://api.example.com/cart` for your cart. The API replies, but the page reports
a network error. Or the page can read the reply, but the API says you are not signed
in. These are different failures: the browser has separate rules for sending a
cookie and for giving a response to page code.

**Primer — HTTP and sessions.** A browser sends an HTTP request to a server; the
server sends an HTTP response containing a status, headers and possibly a body.
Headers carry metadata such as `Cookie`. After login, a server can associate a
random session identifier with a user; receiving that identifier later lets the
server look up the session. HTTPS protects the connection in transit.

The story is in [brief.md](brief.md), Explain It Like I'm 5. We will use the
shop and cart API throughout. Assume both are HTTPS, the top-level page is the
shop, and the API's session is valid.

## Level 1 — Intuition

*(Idea 1)* The shop page and the API have different addresses even though they
belong to the same site. The browser checks the full address boundary when deciding
whether page code may read the API's reply. It uses a different, broader boundary
for some cookie rules.

*(Idea 2)* On login the API can ask the browser to keep a small name and value.
On a later matching request the browser may attach that value. Keeping a value is
not the same as sending it, and sending it is not the same as letting page code
read the answer.

```text
shop page --> browser --> cart API
               |             |
          holds a cookie <-- login reply
               |
         sends it only if the rules permit
```

**Recap:** The shop and API are different origins but the same site.
A saved cookie, an attached cookie and a readable reply are three distinct outcomes.

**Check yourself (C1):** Can the API see a cookie that the browser did not attach?

<details>
<summary>Answer</summary>

No. The API sees the cookie only if it arrives in the request; an existing browser
cookie alone tells the server nothing about this request.

</details>

## Level 2 — How It Actually Works

**Origin** means scheme, host and port. The shop and API hosts differ, so their
origins differ. For this HTTPS example, **site** means scheme plus registrable
domain: both are on `https://example.com`. A port difference also changes the
origin but not the site. Sites with different schemes can be cross-site. The
registrable domain depends on the public suffix, not simply the last two labels.
Nested frames and navigation context can complicate the site-for-cookies check.

The following complete program was run with Node. It inspects request
configuration; Node is not acting as a browser and this output does not prove a
cookie was sent or that CORS passed.

```js
const app = new URL("https://shop.example.com");
const api = new URL("https://api.example.com/cart");
console.log(`same origin: ${app.origin === api.origin}`);
console.log(`default: ${new Request(api).credentials}`);
console.log(`explicit: ${new Request(api, { credentials: "include" }).credentials}`);
```

```text
same origin: false
default: same-origin
explicit: include
```

*(Idea 3)* The API can respond with
`Set-Cookie: sid=opaque-id; Path=/; Secure; HttpOnly; SameSite=Lax`.
This is an illustrative header, not captured output. With no `Domain`, the cookie
is host-only: it matches `api.example.com`, not `shop.example.com` or an API
subdomain. It can still accompany a request **from** the shop **to** the API:
matching uses the destination, not the page's host. Adding
`Domain=example.com` broadens matching to that domain and its subdomains; use it
only when necessary. Cookie scope is not port isolation.

`Path=/` matches the API's paths; a narrower path limits which requests carry it,
but is not a security boundary. `Secure` restricts transmission to HTTPS, with
localhost exceptions; `HttpOnly` prevents JavaScript reading the cookie through
`document.cookie`, not the browser sending it with an eligible `fetch()`.
`Max-Age` is in seconds; it overrides `Expires` when both are present. Without
either, a session cookie may survive a browser restart if session restore is used.
The browser can reject or evict cookies independently of their stated lifetime.

*(Idea 4)* `SameSite` is a cookie attribute that uses the site boundary:

| Value | Same-site request | Cross-site `fetch()` | Cross-site top-level safe navigation |
| --- | --- | --- | --- |
| `Strict` | Eligible | Not eligible | Not eligible |
| Explicit `Lax` | Eligible | Not eligible | Eligible |
| `None; Secure` | Eligible | Eligible | Eligible |

Eligible does not mean guaranteed: scope, credentials and privacy rules still
apply. A top-level safe navigation includes a normal link-following `GET`, not a
background `fetch()`. Some browsers apply a more permissive default when the
attribute is omitted, including a short window for certain top-level `POST`s;
set the intended value explicitly rather than relying on that default.

*(Idea 5)* Fetch's **credentials mode** governs browser-managed credentials and
whether `Set-Cookie` is respected:

| Mode | Same-origin | Cross-origin |
| --- | --- | --- |
| `omit` | Omit credentials | Omit credentials |
| `same-origin` | Eligible credentials included | Omitted; this is the default |
| `include` | Eligible credentials included | Eligible credentials included |

`include` cannot override `SameSite`, cookie scope or privacy settings. An
explicit `Authorization` header is not a substitute for configuring a cookie;
its CORS preflight and allowed-header rules must also be considered.

*(Idea 6)* **CORS** is the browser's HTTP-header-based permission protocol for
sharing cross-origin responses with scripts. The API must opt in with
`Access-Control-Allow-Origin`; this is not authentication or authorization.
The browser enforces CORS for browser APIs, while a non-browser client may not.

*(Idea 7)* A request that does not require preflight can reach the API even if
the response fails the CORS check. For example, an ordinary cross-origin `GET`
can be received and acted on before the browser refuses to give the reply to
JavaScript. A failed preflight is different: the browser does not send the
corresponding actual request.

*(Idea 8)* A **preflight** is an automatic `OPTIONS` request asking whether the
actual method and non-safelisted headers are allowed. A cross-origin `POST` with
`Content-Type: application/json` normally triggers one; a qualifying
form-like `POST` can avoid it and still change server state. Browsers can cache
successful preflight permission, subject to their own limits.

```mermaid
sequenceDiagram
  participant P as Shop page
  participant B as Browser
  participant A as Cart API
  P->>B: POST JSON with credentials
  B->>A: OPTIONS preflight
  A-->>B: Allow origin, method, headers
  B->>A: POST with eligible cookie
  A-->>B: Response with CORS headers
  B-->>P: Reply if CORS passes
```

The preflight identifies the planned method and headers using
`Access-Control-Request-Method` and `Access-Control-Request-Headers`; the
server permits them with `Access-Control-Allow-Methods` and
`Access-Control-Allow-Headers`. Preflight requests normally exclude cookies.
Do not demand the user's session cookie on the preflight; authenticate and
authorize the actual request. TLS client-certificate behavior can vary.

*(Idea 9)* For the shop's cross-origin request with `credentials: "include"`,
the API's preflight and actual response need
`Access-Control-Allow-Origin: https://shop.example.com` and
`Access-Control-Allow-Credentials: true`. `*` is not valid as the allowed
origin for this credentialed sharing. The preflight must also allow the
requested method and headers. Return CORS headers on error responses too, so
an allowed page can read useful error details.

If allowed origins are selected dynamically, check the incoming origin against
an explicit allowlist; do not reflect arbitrary origins. Send `Vary: Origin`
when the response varies by origin so shared caches do not reuse the wrong
variant. CORS permission is not proof of identity.

*(Idea 10)* Consider the gates separately:

```text
Question                             Example check
Can browser store the cookie?        valid attributes, credentials, privacy policy
Can browser attach it?               destination, SameSite, credentials, privacy
Will browser send the actual call?   no preflight needed, or preflight passed
Can page code read the response?     actual response passes CORS
Will API perform the operation?      server authentication and authorization
```

The order is conceptual: the cookie-storage decision concerns a response, while
attachment concerns a later request. A later CORS failure does not by itself
prove that a request had no server-side effect.

**Observed local check:** A Chromium 150 page and API on `127.0.0.1` used
different ports, hence different origins but the same site. The API set a
host-only, `HttpOnly`, `SameSite=Lax` cookie. In one run, the server recorded:

```text
Request                 Cookie seen?   Browser result
GET /cors, omit         no             reply read
GET /cors, include      yes            reply read
GET /deny, include      yes            fetch rejected: no allowed origin
OPTIONS /blocked        no             fetch rejected; no POST recorded
```

These are observations from that local setup, not a guarantee about cross-site
cookies or every browser. For `/deny`, the server did receive the `GET` even
though page code could not read its response. For `/blocked`, the actual `POST`
was not recorded after preflight failed.

**Recap:** Cookie eligibility, preflight and response sharing are separate checks.
`include` is necessary for this cross-origin cookie flow, not sufficient on its own.

**Check yourself (C2):** The API receives a `GET` with a cookie but omits CORS
headers. Can page code read the response?

<details>
<summary>Answer</summary>

No. Cookie delivery and response sharing are separate. The server may already
have processed the request, while the browser rejects access to the response.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| The two shop rooms | Different origins within the same site | 1 |
| A claim ticket kept by a helper | A browser-stored cookie | 2, 3 |
| Rules on when the ticket may travel | Cookie attributes and credentials mode | 4, 5 |
| Permission to show an answer | CORS response sharing | 6, 9 |
| Asking before carrying a special request | Preflight | 8 |

**Where the analogy breaks:**

- A browser follows multiple algorithms, not one person's judgment.
- A request can reach the server even when its answer is hidden from the page.
- Cookie privacy settings, authentication and authorization are separate gates.
- A cookie can be stolen or misused; a ticket is not a full security model.

## Level 3 — The Formal Picture

*(Idea 11)* **Third-party cookie** restrictions can block or partition cookie
state in cross-site contexts even when `SameSite=None; Secure` and CORS are
configured. Policy varies by browser, version, user settings and context.
Partitioned cookies maintain separate state per top-level site where supported;
they are not a way to share one global login across all sites. Test the actual
target browsers and privacy settings rather than relying on a universal cutoff.

*(Idea 12)* **CSRF** is an unwanted action induced through a user's browser
when the application relies on ambient credentials. A form-like cross-site
request can be sent without preflight, so failure to read its response is not a
reliable defense against the action. `SameSite` reduces some risk, but it does
not replace an application-specific CSRF defense, authorization, safe HTTP
method design and server-side validation. A malicious same-site subdomain is
another reason the site boundary must not be mistaken for an origin boundary.

The Fetch standard defines the CORS protocol and credential modes; HTTP cookie
handling and `SameSite` behavior are described in the sources below. Diagnose
the first failed gate in browser Network and Storage panels, then confirm the
API's request logs. JavaScript normally cannot inspect `Set-Cookie` itself:
it is a forbidden response header, even if a server exposes other headers.

**Recap:** Cross-site deployment adds privacy restrictions. Protect state-changing
requests at the server; a hidden response is not proof of a blocked action.

**Check yourself (C3):** Does a rejected cross-origin response prove that no
state was changed?

<details>
<summary>Answer</summary>

No. A request without preflight can reach the server before response sharing
fails. Check the request and server logs; use a real CSRF defense and validate
the action server-side.

</details>

Sources checked: [MDN CORS guide](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/CORS),
[MDN cookie guide](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Cookies),
[MDN Set-Cookie](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Set-Cookie),
[MDN Request credentials](https://developer.mozilla.org/en-US/docs/Web/API/Request/credentials),
and [MDN Site](https://developer.mozilla.org/en-US/docs/Glossary/Site).

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| Browser versus Node | Browser enforces browser CORS and cookie policies; Node's `Request` metadata test does not simulate them. | Browser Fetch versus Node v22.14.0 |
| Same-site, cross-origin | Shop and API subdomains may need CORS and `include`, yet a `Lax` cookie can be eligible. | HTTPS subdomains of one registrable domain |
| Cross-site | `SameSite=None; Secure` may make a cookie eligible, but privacy controls can still block it. | Browser and configuration dependent |
| Implicit versus explicit `Lax` | Some default-`Lax` implementations allow a recent-cookie top-level `POST` exception. | Browser dependent |
| Preflight caching | A later call may not issue another `OPTIONS`; browser caps can shorten the server's max age. | Browser dependent |

## Compared With What You Know

| Aspect | SameSite | CORS |
| --- | --- | --- |
| Boundary | Site and request context | Origin and response sharing |
| Main decision | Cookie eligibility | Script access to a cross-origin response, plus preflight permission |
| Server control | Cookie attribute | Response headers |

Tell them apart: ask whether the question is **cookie eligibility** or **page
access to a response**.

| Aspect | Web Storage | Cookie |
| --- | --- | --- |
| Sent automatically in matching HTTP requests | No | Potentially, subject to cookie rules |
| JavaScript access | Script-accessible | `HttpOnly` cookies are not script-readable |
| Typical purpose | Client-side data | Small state the server needs |

Tell them apart: storage does not automatically ride on each request; cookies can.

| Aspect | Bearer token header | Session cookie |
| --- | --- | --- |
| How it reaches API | Application explicitly supplies the header | Browser may attach eligible cookie |
| CORS consideration | `Authorization` normally triggers preflight | Credentialed sharing needs exact origin and credentials permission |
| Security focus | Token exposure and handling | Ambient-cookie abuse, including CSRF |

Tell them apart: ask who attaches the credential and whether it is ambient.

## Where It's Used

- **Illustrative:** Shop cart API on a sibling subdomain: host-only `Lax` cookie
  plus credentialed CORS avoids broadening the cookie to every subdomain.
- **Illustrative:** Public product catalog: a non-credentialed cross-origin
  response can use a broader sharing policy without granting session access.
- **Illustrative:** Checkout `POST` with JSON: preflight permits the intended
  method and headers, while the actual request still validates the session and
  the action.
- **Illustrative:** A cross-site embedded widget: a partitioned design may suit
  per-site state, but it is not global shared login; check target browser support.

No personal code was supplied at intake, so none is attributed to the learner.

## Misconceptions & Traps

1. **“Same site means same origin.”** It seems right because the company name is
   shared. `shop.example.com` and `api.example.com` have different hosts: they
   are cross-origin but same-site. Use origin for CORS and site for `SameSite`.
2. **“The shop needs to read the API's cookie to send it.”** It seems right
   because the shop initiated the call. A host-only API cookie can be attached
   to an eligible request whose destination is the API; `HttpOnly` blocks
   script access, not automatic attachment.
3. **“`include` forces the cookie through.”** It seems right because of the name.
   The browser still checks domain, path, `Secure`, `SameSite` and privacy
   policy. Treat it as permission to include eligible credentials.
4. **“A CORS error means the API never saw the request.”** It seems right because
   `fetch()` rejects. The local `/deny` observation above recorded the `GET`
   and its cookie before the response was blocked. A failed preflight is the
   contrasting case.
5. **“`SameSite=None` makes a cookie work everywhere.”** It seems right because
   `None` permits cross-site use at that gate. It also requires `Secure`, and
   browser privacy rules can still block or partition the cookie.
6. **“CORS is CSRF protection.”** It seems right because the attacker cannot
   read a rejected reply. A qualifying form-like request may still reach the API.
   Protect the state-changing action itself.

## Limits & Trade-offs

| Cost or limit | When it matters | Decision |
| --- | --- | --- |
| Request bytes | Eligible cookies are repeated on matching requests. A 500-byte cookie on 100 such requests adds about `500 × 100 = 50,000` bytes before transport overhead. | Keep session values small and scope narrowly. |
| Extra round trip | A preflight cache miss adds one request-response exchange before the actual request. | Permit and cache necessary preflights; do not weaken security to avoid them. |
| Deployment friction | Cross-site cookies depend on browser privacy policies. | Prefer a same-site deployment where practical, or design a supported alternative. |
| Cookie secrecy | `HttpOnly` prevents script reads, but a compromised page may still initiate eligible requests. | Combine it with server-side authorization and appropriate CSRF defenses. |

Cookies and CORS solve different problems and must be configured together.
Choose the narrowest cookie scope and explicit origin policy compatible with the
product, then test the actual browser and deployment.

## Interview Notes

Start with “which page origin, API origin, and top-level site?” Then trace
storage, attachment, preflight, the actual response and server-side checks.
For follow-ups, explain why the default credentials mode fails across origins,
why `*` fails with `include`, and why a blocked response does not imply a
blocked action. For a concise answer, use the ticket analogy, then name these
separate gates and one CSRF trade-off; do not claim that CORS authenticates users.
