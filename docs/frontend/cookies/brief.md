# Cookies, SameSite, CORS Preflight & Credentials — Brief

> **Track:** SD · **Type:** concept · **Scheduled:** Week 7 · **Runtime:** Node v22.14.0 · **Generated:** 2026-12-07

## Explain It Like I'm 5

A shop has two rooms. A helper keeps your claim ticket. When you ask for your
things, the helper checks whether the ticket may go to the other room. That
room also decides whether the helper may show you its answer.

In real terms: cookies, SameSite, Fetch credentials and CORS govern different
parts of a browser-to-API request.

## What It Is & Where It Shows Up

These are browser and HTTP mechanisms for carrying scoped state and controlling
cross-origin response sharing. Confusing their separate checks makes a signed-in
request look anonymous or makes an unreadable response look like an unsent
request. They appear in login, cart APIs and checkout; interviewers often ask
why a cross-origin request fails despite a cookie or correct CORS headers.

## Glossary

| Term | In plain words | Precise definition |
| --- | --- | --- |
| HTTP request / response | A question and the server's reply | HTTP messages carrying a method or status, headers and optionally a body. |
| Session | The server's record of a visit | Server-side state associated with a session identifier. |
| Origin | One exact address boundary | Scheme, host and port, with default ports normalized. |
| Site | A broader address boundary | Usually scheme and registrable domain for schemeful same-site checks; ports do not distinguish sites. |
| Cookie | A small saved name and value | Browser-managed state set by a server or script and sent only when applicable rules permit. |
| Host-only cookie | A value for one host | A cookie set without `Domain`, matching the host that set it. |
| `Secure` | Use a protected connection | Cookie attribute restricting transmission to HTTPS, subject to localhost exceptions. |
| `HttpOnly` | Hide the value from scripts | Cookie attribute preventing JavaScript access through APIs such as `document.cookie`. |
| `SameSite` | Rules for sending across sites | Cookie attribute controlling eligibility in same-site and cross-site request contexts. |
| Credentials mode | Whether the browser may carry identity | Fetch setting controlling browser-managed credentials and whether `Set-Cookie` is respected. |
| CORS | Permission to show a reply | HTTP-header-based browser protocol for cross-origin response sharing and preflight checks. |
| Preflight | Ask before making some requests | Browser-generated `OPTIONS` request checking permission for an actual method and headers. |
| Third-party cookie | A saved value used on another site | Cookie used in a cross-site context; browser privacy policies may restrict it. |
| CSRF | An unwanted action using someone's browser | An attack inducing an authenticated browser to send an unwanted request. |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
| --- | --- | --- | --- | --- | --- |
| 1 | Origins and sites | basic | Different boundaries answer different questions. | [Deep Dive](deep-dive.md), Level 1 | W3, W4, S1, Q1 |
| 2 | Cookies across requests | basic | A saved cookie may later be attached to a matching request. | [Deep Dive](deep-dive.md), Level 1 | S5, Q2, B1 |
| 3 | Cookie scope and lifetime | intermediate | Host, path, expiry and attributes limit use. | [Deep Dive](deep-dive.md), Level 2 | S2, Q2, Q3, B1 |
| 4 | SameSite | intermediate | Request context affects cookie eligibility. | [Deep Dive](deep-dive.md), Level 2 | S1, Q4, B2 |
| 5 | Fetch credentials | intermediate | Mode governs browser-managed credentials and cookie acceptance. | [Deep Dive](deep-dive.md), Level 2 | W1, W2, S2, Q5 |
| 6 | CORS purpose | basic | The browser controls cross-origin response sharing. | [Deep Dive](deep-dive.md), Level 2 | S1, S3, B2 |
| 7 | Request versus response | intermediate | A blocked response can follow a received request. | [Deep Dive](deep-dive.md), Level 2 | S3, Q8, B3 |
| 8 | Preflight | intermediate | Some requests need prior permission for method and headers. | [Deep Dive](deep-dive.md), Level 2 | S4, S6, Q7 |
| 9 | Credentialed CORS | intermediate | Exact allowed origin and credentials permission must agree. | [Deep Dive](deep-dive.md), Level 2 | Q6, B1, B3 |
| 10 | Independent gates | intermediate | A passed check does not imply the others passed. | [Deep Dive](deep-dive.md), Level 2 | S2, Q5, B1 |
| 11 | Privacy limits | advanced | Browser policy can block or partition cross-site cookies. | [Deep Dive](deep-dive.md), Level 3 | Q9, E2 |
| 12 | Diagnosis and security | advanced | Trace each gate and protect state-changing actions. | [Deep Dive](deep-dive.md), Level 3 | Q10, B2, B3 |

Exercises are in [practice.md](practice.md).

## Know This Cold

1. Origin is scheme, host and port; schemeful site is generally scheme plus
   registrable domain.
2. Cookie destination, path, expiry and attributes decide eligibility.
3. Explicit `Lax` excludes cross-site `fetch()` but can allow a safe top-level
   navigation; `None` requires `Secure`.
4. Fetch defaults to `same-origin`; `include` permits eligible cross-origin
   credentials but does not override cookie or privacy rules.
5. Credentialed CORS needs the exact allowed origin and
   `Access-Control-Allow-Credentials: true`; `*` is not enough.
6. Failed preflight prevents the actual call; failed response sharing can occur
   after the API received it.
7. CORS is not authentication or complete CSRF protection.

The following is request configuration, not a browser CORS test:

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

## Costs & Limits

| What it costs | When it bites |
| --- | --- |
| Repeated request bytes | A 500-byte cookie on 100 matching requests adds about `500 × 100 = 50,000` bytes before transport overhead. |
| Extra exchange | A preflight cache miss adds one request-response exchange before the actual request. |
| Cross-site fragility | Browser privacy settings may block or partition cookies even with `SameSite=None; Secure`. |

`HttpOnly` does not stop scripts from initiating eligible requests; `Path` is
not a security boundary. A non-browser client may not enforce CORS.

## Connections

- **Prerequisites:** HTTP requests and responses, origin and sessions (no notes
  yet); the short HTTP/session primer is in [deep-dive.md](deep-dive.md).
- **Confusables:** SameSite controls cookie eligibility; CORS controls
  cross-origin response sharing. Web Storage is not automatically sent with
  requests; cookies can be. A bearer header is explicitly supplied; a cookie
  can be ambient.
- **Unlocks:** Week 8 — XSS, CSRF, CSP, auth on the frontend; Week 9 — tested
  products API; Week 15 — checkout flow.

## Mastery Checklist

- [ ] You can distinguish origin and site without notes.
- [ ] You can trace whether a host-only cookie is stored and sent without notes.
- [ ] You can contrast `Strict`, `Lax` and `None; Secure` without notes.
- [ ] You can configure a credentialed cross-origin call without notes.
- [ ] You can distinguish failed preflight from a blocked response without notes.
- [ ] You can explain privacy limits and a CSRF boundary without notes.
- [ ] You can explain it to someone else in two minutes, starting from the analogy.

## 2-Minute Revision

- Different origin does not necessarily mean different site.
- Store cookie → match destination and attributes → check credentials and privacy.
- Cross-origin credentialed Fetch needs `include` and matching CORS headers.
- `None` needs `Secure`; explicit `Lax` blocks cross-site `fetch()` cookies.
- Preflight asks first; failed preflight means no corresponding actual request.
- Response CORS failure can happen after the server received the request.
- CORS does not authenticate users or replace CSRF defenses.
