# HTTP Caching — Deep Dive

> **Track:** SD · **Type:** concept · **Scheduled:** Week 7 · **Runtime:** Node v22.14.0 · **Generated:** 2026-12-07

## Why It Exists

Imagine a product listing whose public catalog response is 100 KB. If the same browser
downloads it ten times, that is `10 × 100 KB = 1,000 KB` of response bodies. If one
download can safely satisfy the next nine requests, it transfers `100 KB` of bodies
instead: `900 KB` less. This is an illustrative count, not a measured network benchmark;
headers, compression and other users are excluded.

**Requested HTTP primer:** A client sends an HTTP request to a server and receives a
response. A URL identifies the requested location; an origin is its scheme, host and
port. `GET` asks to retrieve a resource. Headers carry request or response information;
the response status summarizes the result, and a response can also have a body.

## Level 1 — Intuition

Use the borrowed-book story in [brief.md](brief.md), Explain It Like I'm 5. A reader
keeps a copy, checks the version when needed, and sometimes accepts an older copy
while a check happens. This example uses one catalog; its freshness rules are made
precise below.

```text
reader  --->  nearby copy  --->  catalog owner
               keep it           confirm or replace
```

**Recap:** Keeping a suitable copy can save a repeat download.  
An old copy needs a rule for checking or temporarily using it.

**Check yourself (C1):** What would you ask before trusting the old catalog?

<details>
<summary>Answer</summary>

Whether this copy is for the same request, how old it is allowed to be, and whether
the owner needs to check it first.

</details>

## Level 2 — How It Actually Works

*(Idea 1)* The browser asks for `/catalog`, and the origin returns the content and
instructions. An **HTTP cache** keeps eligible response messages for possible reuse;
the **origin server** is the server authoritative for this resource. A cache hit can
avoid sending that request farther upstream. A cache is not required to retain a
particular response: eviction, configuration and request rules matter.

*(Idea 2)* A **private cache** is dedicated to one user, usually in a browser. A
**shared cache** can reuse content for several users, for example a CDN HTTP cache.
The same stored content is safe to share only when it is appropriate for every
request it will answer.

*(Idea 3)* The cache selects by at least method and target URL. A **cache key** is
the information used for selection. If `/catalog` returns different text for
`Accept-Language`, the response needs `Vary: Accept-Language`: a cache must match
that request header too. `Vary` identifies request fields affecting selection; it
does not make personalized content safe to share.

*(Idea 4)* If a copy has `Cache-Control: max-age=60`, its **freshness lifetime** is
60 seconds. Its **current age** accounts for time since generation or successful
validation, including upstream time and local residence; **fresh** means current
age is strictly less than the applicable lifetime. At age 60 it is **stale**.
Fresh is permission to reuse without validation when other requirements also permit
it, not proof the origin has not changed.

*(Idea 5)* The response **Cache-Control** header carries cache directives. The
following are unqualified response directives; `N` is seconds.

| Response directive | Effect |
| --- | --- |
| `max-age=N` | Freshness lifetime for caches, unless a more specific rule overrides it. |
| `s-maxage=N` | Shared-cache lifetime, overriding `max-age` there; it also requires shared-cache validation once stale. |
| `no-cache` | Storage is allowed, but successful validation is required before reuse. |
| `no-store` | A conforming HTTP cache must not store this request or response. |
| `private` | A shared cache must not store this response; private storage can be allowed. |
| `public` | Explicitly permits shared storage in cases that otherwise prohibit it; it does not make personal content safe. |
| `must-revalidate` | Once stale, successful validation is required before reuse. |

These are not equivalent to request directives with the same spelling. Missing
`Cache-Control` is not a guarantee of no caching: eligible responses can get
heuristic freshness. For `s-maxage` and stale serving, see Level 3.

*(Idea 6)* To **revalidate**, a cache asks whether its stored response still matches
the origin's current one. A **conditional request** carries a condition expressing
the version it holds. Validation costs a request but can avoid retransferring the
body; without a usable validator, a cache may need a full response instead.

*(Idea 7)* The response's **ETag** is an opaque identifier chosen by the origin for
a representation version. The cache sends it in the request header **If-None-Match**.
A strong tag such as `"v1"` supports byte-level comparison; a weak tag such as
`W/"v1"` can denote semantically equivalent representations that are not
byte-identical. `If-None-Match` uses weak comparison, including for a strong tag.

*(Idea 8)* For this `GET`, a matching tag produces **304 Not Modified**, with no
response body; the cache uses its stored body and updates applicable stored
metadata from the 304. If the representation changed, the origin sends **200 OK**
and the new body. A browser cache can combine the 304 with its stored body, so the
application-facing response need not expose the network's 304.

The complete example below is a real Node HTTP server and a client issuing three
sequential requests. It demonstrates conditional responses, **not an HTTP cache**:
the client explicitly sends the header and does not store or automatically reuse
the body. The server deliberately accepts only the exact single tag used here; it
is teaching code, not a production implementation of `If-None-Match` lists,
wildcards, weak comparison, methods or routing.

```js
const http = require("node:http");

let version = 1;
const server = http.createServer((request, response) => {
  const etag = `"v${version}"`;
  response.setHeader("ETag", etag);
  response.setHeader("Cache-Control", "public, max-age=60");

  if (request.headers["if-none-match"] === etag) {
    response.writeHead(304).end();
    return;
  }
  response.writeHead(200).end(`catalog v${version}`);
});

server.listen(0, "127.0.0.1", async () => {
  const url = `http://127.0.0.1:${server.address().port}/catalog`;
  const show = async (response) => {
    const body = await response.text();
    console.log(response.status, response.headers.get("etag"), body || "(empty)");
  };
  try {
    const first = await fetch(url);
    const etag = first.headers.get("etag");
    await show(first);
    await show(await fetch(url, { headers: { "If-None-Match": etag } }));
    version = 2;
    await show(await fetch(url, { headers: { "If-None-Match": etag } }));
  } finally {
    server.close();
  }
});
```

Observed in Node v22.14.0, three runs:

```text
200 "v1" catalog v1
304 "v1" (empty)
200 "v2" catalog v2
```

```text
step  observed                reason
1     200 "v1" catalog v1     no condition was sent; the server sends the body
2     304 "v1" (empty)        the explicitly sent tag equals the current tag
3     200 "v2" catalog v2     the server changed version; the old tag differs
```

**Recap:** Match the request and its policy before reusing a stored response.  
Validation can avoid a body transfer, but the live example is not itself a cache.

**Check yourself (C2):** Why can a `304` still lead to an application seeing a body?

<details>
<summary>Answer</summary>

A cache that has the matching stored response can use its existing body after the
network's bodyless `304`, while updating applicable metadata. The Node example has
no such cache, so it displays an empty `304` body instead.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| A reader keeps a copy | An eligible response is stored | 1 |
| A copy for one reader or many | Private or shared cache | 2, 11 |
| The correct language edition | Key and `Vary` select the representation | 3 |
| A time limit on using the copy | Freshness lifetime and current age | 4, 10 |
| A note describing when to check | Cache directives | 5 |
| Ask whether the edition changed | Conditional validation | 6, 8 |
| A revision sticker | `ETag` and `If-None-Match` | 7 |
| Read the older copy during a check | Bounded stale-while-revalidate | 9 |
| Get a newly named edition | A versioned asset URL | 12 |

Where the analogy breaks:

- The age clock includes upstream time; it does not simply start when the reader
  receives the copy.
- Validation can update response metadata without downloading a new body.
- Different caches and explicit restrictions can change which reuse is permitted.
- A sticker's exact protocol comparison rules are more specific than a book label.

## Level 3 — The Formal Picture

*(Idea 9)* A response **stale-while-revalidate** extension gives a supporting cache
permission to serve an otherwise eligible stale response for a bounded additional
interval while it attempts background validation. The cache may ignore an unknown
extension; it is not guaranteed to store, serve stale, or refresh automatically.

For an illustrative `max-age=60, stale-while-revalidate=30`, with no conflicting
directive and no successful earlier refresh:

| Current age | Interpretation |
| --- | --- |
| 0–59 seconds | Fresh, subject to all other reuse rules. |
| 60–89 seconds | In the extra 30-second window; a supporting cache may serve stale and should attempt non-blocking validation. |
| 91 seconds | Outside that window; it cannot rely on this extension to serve stale. |

At the exact end boundary, implementation handling and other permissions matter;
do not build correctness on a single instant. An incoming request during the window
usually triggers the work; if no request arrives, no background check is assured.
Once validation succeeds, a new age/lifetime calculation applies; a changed
representation can replace the stored one. A failed check is not a promise that
stale content will be available indefinitely.

`no-cache` requires validation before reuse, and `must-revalidate` forbids reuse
while stale without successful validation. Under RFC 9111, `s-maxage` incorporates
`proxy-revalidate` for shared caches. Do not assume that combining those directives
with stale-while-revalidate permits a shared cache to serve stale; verify the exact
cache's documented extension and precedence behavior before relying on it.

*(Idea 10)* A shared cache returning an older response can send **Age**, an estimate
in seconds since generation or successful validation. If a browser receives
`max-age=60` with `Age: 45`, and another 10 seconds pass locally, the simplified
age is `45 + 10 = 55`, leaving `60 - 55 = 5` seconds of freshness. This ignores
network delay and clock correction; RFC 9111's age algorithm accounts for them.
Absence of `Age` does not prove an origin request occurred.

*(Idea 11)* A cookie alone does not make a response private. For a personalized
catalog, `private, no-cache` permits private storage but requires validation;
`no-store` is appropriate when storage must be avoided. Choose based on actual
sensitivity and account switching. Neither directive is access control or a guarantee
against malicious caches, logs, screenshots or previously stored copies. In
particular, adding `no-store` later does not purge a response already held elsewhere.

*(Idea 12)* To change a long-lived static asset, publish a new content-versioned URL
and update the document that refers to it; retain old URLs for clients still using
them. A versioned URL is a new key, not a magic purge of old copies. For a mutable
catalog at the same URL, a shorter freshness lifetime or validation limits reuse
without an origin check. A managed CDN purge may help, but does not automatically
clear browser or other caches.

**Recap:** Stale serving is bounded and conditional; a cache may choose not to do it.  
Correctness depends on age, audience, variants and how updates reach each cache.

**Check yourself (C3):** A CDN delivered a 45-second-old response with a 60-second
lifetime. Is it still fresh after 20 seconds in the browser?

<details>
<summary>Answer</summary>

No: the simplified current age is `45 + 20 = 65` seconds, which is not less than
60. The browser does not get a fresh 60-second lifetime just by receiving it.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| Browser private cache | Can keep private responses; developer tools and reload behavior can alter requests. | Browser implementation and configuration. |
| CDN or proxy HTTP cache | Can serve multiple users; shared directives and cache configuration matter. | Deployed cache implementation. |
| Unsupported extension | An unrecognized `stale-while-revalidate` directive is ignored. | RFC 9111 extension handling; verify deployed support. |
| Back/forward navigation | A history snapshot may be restored without an ordinary HTTP revalidation. | Browser history cache; see MDN Cache-Control. |
| Node example | `fetch` sends explicit headers but the sample does not implement caching. | Node v22.14.0, verified above. |

## Compared With What You Know

| Aspect | Service-worker Cache API | HTTP cache |
| --- | --- | --- |
| Decision maker | Application code can explicitly store and select responses. | HTTP caching rules and implementation decide reuse. |
| Relationship | Can coexist with and intercept requests around network fetching. | Operates on eligible HTTP response messages. |

Tell them apart: ask whether application code chooses the response or an HTTP
cache applies response and request rules.

| Aspect | Application or Redis cache | HTTP cache |
| --- | --- | --- |
| Stored object | Application-chosen data or computed results. | HTTP responses and associated metadata. |
| Control | Application policy and cache implementation. | HTTP directives, validation and cache configuration. |

Tell them apart: ask whether the cached unit is application data or an HTTP response.

## Where It's Used

- **Illustrative:** A public product listing can use a short lifetime and `ETag`;
  it reduces repeated transfers without requiring every visit to download the body.
- **Illustrative:** An image-heavy feed can use versioned image URLs with long
  lifetimes; changing the URL is safer than silently replacing bytes under the old one.
- **Illustrative:** A user's order details can use `no-store` when the product's
  sensitivity policy rules out HTTP storage, rather than a shared public cache.
- **Documented:** MDN's [HTTP caching guide](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Caching)
  documents response reuse, variant selection and validation.

The intake supplied no personal code to use as an example.

## Misconceptions & Traps

1. **“`no-cache` means do not store.”** It sounds like the name forbids caching.
   Consider the response directive `no-cache`: storage is allowed, but every reuse
   requires successful validation. To disallow storage by conforming HTTP caches,
   choose `no-store` instead.
2. **“A fresh response is guaranteed to match the server right now.”** The clock
   makes the response eligible for reuse, not magically synchronized. If the catalog
   changes at age 10 under `max-age=60`, a cache can still reuse the earlier response
   while fresh. Use validation or a shorter lifetime if that risk is unacceptable.
3. **“`304` returns the old body.”** It seems so when the page still appears.
   The observed second request in Level 2 returned `304` with an empty body; a real
   cache supplies its previously stored body. The demonstration client has no cache.
4. **“A new ETag immediately fixes every client.”** The tag is checked only when a
   request reaches a validator. In the illustrative age-10 update above, a fresh
   cache can keep serving the old response without seeing the new tag.
5. **“A cookie makes a response private.”** A login often uses a cookie, but the
   cache cannot infer a safe audience from that alone. Explicitly apply appropriate
   response policy and test the deployed shared-cache configuration.
6. **“Stale-while-revalidate refreshes forever in the background.”** The name sounds
   like a recurring timer. With a 60-second lifetime and 30-second window, an idle
   cache might see no request in that window; a later request cannot rely on this
   extension for stale reuse. Support and other directives also matter.

## Limits & Trade-offs

| Choice | Benefit | Cost or condition |
| --- | --- | --- |
| Fresh reuse | Avoids an upstream request and body transfer for that hit. | May show an earlier version until freshness ends. |
| Conditional validation | A `304` avoids the representation body. | Still performs a request and the server must evaluate the condition. |
| Stale-while-revalidate | Can hide validation latency. | Temporarily serves older data; cache support and request timing matter. |
| `Vary` | Separates request-dependent representations. | More variants can reduce reuse and occupy more cache space. |
| Versioned URLs | New asset has a distinct cache key. | Old assets and references need a rollout and retention policy. |

For public, change-tolerant content, a measured freshness window can be useful.
For sensitive or correctness-critical responses, choose restrictive policy and
validate actual end-to-end behavior; a header alone is not a security boundary.

## Interview Notes

A common opening is: explain what happens on a repeated `GET`. Start with cache
matching and freshness, then contrast a fresh hit with conditional validation. A
follow-up may ask why `304` has no body, how `no-cache` differs from `no-store`,
or whether stale-while-revalidate is safe for a personalized response.

For a two-minute answer, use the book analogy, walk through the three observed
requests, and end with one trade-off: speed and reduced transfer versus an older
representation. Distinguish the live conditional-request demonstration from the
behavior of an actual browser or CDN cache.

Sources checked: [RFC 9111 — HTTP Caching](https://www.rfc-editor.org/rfc/rfc9111.html),
[RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110.html),
[RFC 5861 — stale controls](https://www.rfc-editor.org/rfc/rfc5861.html),
[MDN Cache-Control](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Cache-Control),
[MDN ETag](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/ETag),
[MDN If-None-Match](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/If-None-Match),
and [MDN Vary](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers/Vary).
