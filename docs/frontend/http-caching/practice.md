# HTTP Caching — Practice

> **Track:** SD · **Type:** concept · **Scheduled:** Week 7 · **Runtime:** Node v22.14.0 · **Generated:** 2026-12-07

## How to Use This File

Use your study method for concept practice. Work from memory; answer the explain-back
items out loud. Answers and hints are collapsed. Log your own results in your notes,
in your own words. The warm-up programs are deliberately simplified reasoning models,
not implementations of an HTTP cache.

## Warm-Up

### W1 — Three visits

Assume the only reuse condition is freshness and `max-age=60`. Predict the output.

```js
const ages = [0, 59, 60];
console.log(ages.map((age) => age < 60));
```

<details>
<summary>Output and why</summary>

```text
[ true, true, false ]
```

In this model, a response is fresh only while its current age is strictly less
than the lifetime. Real caches also check request and response rules. Uses idea #4.

</details>

### W2 — Two comparisons

These are only exact single-tag comparisons in a simplified `GET` model. Predict
the output.

```js
const savedTag = '"v1"';
console.log(savedTag === '"v1"' ? 304 : 200);
console.log(savedTag === '"v2"' ? 304 : 200);
```

<details>
<summary>Output and why</summary>

```text
304
200
```

The first current tag matches the saved tag; the second does not. Real
`If-None-Match` also supports lists, `*` and weak comparison. Uses ideas #7–8.

</details>

### W3 — A clock

The model has a 60-second lifetime, a 30-second extra window, no earlier validation
and no conflicting directive. Predict the output; the labels describe intervals,
not guaranteed cache actions.

```js
const state = (age) => age < 60 ? "fresh" : age < 90 ? "window" : "outside";
console.log([59, 65, 91].map(state));
```

<details>
<summary>Output and why</summary>

```text
[ 'fresh', 'window', 'outside' ]
```

The extra window follows the lifetime; age 91 is beyond it. Whether stale content
is actually served depends on the cache and other rules. Uses ideas #4 and #9.

</details>

### W4 — Two stops

Assume negligible network delay and a 60-second lifetime. Predict the output.

```js
const ageOnArrival = 45;
const localSeconds = 10;
console.log(Math.max(0, 60 - ageOnArrival - localSeconds));
```

<details>
<summary>Output and why</summary>

```text
5
```

The simplified age is `45 + 10 = 55`, leaving `60 - 55 = 5` seconds.
The downstream cache does not restart the lifetime. Uses idea #10.

</details>

## Spot It

### S1 — Same address, different reader

An English catalog is shown to a Hindi-language request at the same URL. What
should you inspect first?

<details>
<summary>Answer</summary>

Inspect whether the server varies the representation by `Accept-Language` and
whether the response's `Vary` identifies that header. The cache must select the
matching variant; see idea #3.

</details>

### S2 — A private screen

Two signed-in users receive one another's order details through a CDN. What is the
likely category of failure, and what should be checked immediately?

<details>
<summary>Answer</summary>

Shared caching may be storing or selecting a personalized response incorrectly.
Restrict the policy and verify the actual CDN configuration and keys; a cookie
alone is not a privacy directive. Uses ideas #2 and #11.

</details>

### S3 — An unexpected old price

A catalog changes at the server, but a client still sees the previous price 10
seconds into a 60-second lifetime. Why can this happen?

<details>
<summary>Answer</summary>

An eligible fresh response can be reused without checking the origin, even after
the origin changes. Choose a lifetime or validation policy matching the acceptable
staleness. Uses ideas #4 and #12.

</details>

### S4 — The app chooses the response

Application code in a service worker explicitly retrieves and returns a saved
response. Is this decision necessarily made by the browser's HTTP cache?

<details>
<summary>Answer</summary>

No. The service-worker Cache API is controlled by application code and can coexist
with the separate HTTP cache. Inspect which layer returned the response first.

</details>

### S5 — A fast database lookup

A server keeps a computed catalog result in Redis, then constructs an HTTP response
for every request. Is that Redis entry an HTTP response cache?

<details>
<summary>Answer</summary>

Not necessarily: in this scenario Redis stores application data, while HTTP caching
concerns response messages and their reuse rules. The two can be combined but their
keys and invalidation are separate.

</details>

## Build It

### B1 — Product listing page at scale

*Scheduled: Week 10 · Mode: from memory*

**Task.** Propose response headers for `/catalog`, a public listing that can tolerate
60 seconds of unvalidated reuse, and `/orders/me`, whose contents must not be stored
in HTTP caches. Explain what happens when the catalog changes at second 10 and how
an unchanged catalog can avoid retransferring its body.

<details>
<summary>Hint 1 — where to look</summary>

Who is allowed to see each response, and how much delay in seeing changes is acceptable?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Choose freshness and storage separately from the validator used after a check.

</details>

<details>
<summary>Solution</summary>

**Approach.** Give the public catalog a bounded lifetime and a validator; use
`no-store` for the sensitive endpoint. A fresh catalog can remain old after the
second-10 change; after validation, an unchanged representation can use `304`.

Not run — illustrative response-header fragments; configure and inspect your own server.

```http
Cache-Control: public, max-age=60
ETag: "v1"
```

```http
Cache-Control: no-store
```

Expected: the catalog policy applies only if the response is truly safe to share;
the order policy instructs conforming HTTP caches not to store it. Add `Vary` for
request headers that select different catalog representations. Test actual CDN
behavior and authentication separately.

**Edge cases addressed:** changed catalog while fresh; unchanged conditional response;
personalized content. The header fragments were not run.

**Uses ideas:** #2, #3, #4, #5, #6, #7, #8, #11, #12.

</details>

### B2 — Design an image-heavy feed

*Scheduled: Week 11 · Mode: from memory*

**Task.** A public image's bytes must never change under the same URL. Propose a
cache policy and a rollout for an updated image. What happens to clients still
referencing the old URL?

<details>
<summary>Hint 1 — where to look</summary>

What does a client use to distinguish the old image from the new one?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Use distinct versioned URLs and allow old clients to continue fetching the old one.

</details>

<details>
<summary>Solution</summary>

**Approach.** Publish a new versioned URL whenever the bytes change; update the
feed response to reference it and retain the old asset for existing references.

Not run — illustrative response-header fragment; configure and inspect your own server.

```http
Cache-Control: public, max-age=31536000, immutable
```

Expected: a supporting cache can reuse the public asset while fresh; `immutable`
does not make the URL change and does not purge old copies. Test deployment and
retention with the actual CDN.

**Edge cases addressed:** changed asset; old feed referencing the earlier URL.
The header fragment was not run.

**Uses ideas:** #1, #4, #5, #12.

</details>

### B3 — Caching strategies — HTTP, SW, in-memory, stale-while-revalidate

*Scheduled: Week 14 · Mode: out loud, from memory*

**Task.** For a public catalog, choose the layer to control HTTP response freshness,
the layer for application-selected offline responses, and the layer for an
application-computed in-memory result. Then propose a bounded stale window and say
what happens if no request arrives during it.

<details>
<summary>Hint 1 — where to look</summary>

What is stored at each layer, and who makes the selection?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

An HTTP stale window is a response-cache permission, not an instruction to run a
permanent background timer.

</details>

<details>
<summary>Solution</summary>

**Approach.** Use HTTP response directives for HTTP caches; application-controlled
service-worker storage for its own offline strategy; and application memory for
computed data. They are separate policies and may coexist.

Not run — illustrative response-header fragment; verify support and configuration.

```http
Cache-Control: public, max-age=60, stale-while-revalidate=30
```

Expected: absent conflicting directives, a supporting cache may serve stale within
the additional interval while attempting a non-blocking check. No traffic in the
window means no check is assured; do not assume stale reuse after it.

**Edge cases addressed:** unsupported extension; no request during the window;
different caching layers. The header fragment was not run.

**Uses ideas:** #1, #5, #9.

</details>

### B4 — A conditional request

*Scheduled: Week 7 · Mode: from memory*

**Task.** Produce a local `GET` exchange that demonstrates an initial response, an
unchanged conditional request and a changed conditional request. Identify which
part is a cache, if any.

<details>
<summary>Hint 1 — where to look</summary>

What can the client send to describe the copy it already saw?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Send the earlier entity tag as the condition for each later request.

</details>

<details>
<summary>Solution</summary>

**Approach.** Run the complete Node example in [deep-dive.md](deep-dive.md), Level 2 —
How It Actually Works. It sends its condition explicitly; it is not an HTTP cache
and does not implement the full conditional-request grammar.

**Edge cases handled:** the exact matching single tag and a changed single tag were
run; lists, wildcard and weak comparison are deliberately not implemented.

**Uses ideas:** #6, #7, #8.

</details>

## Self-Check Questions

### Q1 — Why keep a response?

<details>
<summary>Answer</summary>

An eligible stored response can satisfy a later matching request without a new
upstream body transfer. That can reduce network traffic and origin work, but
storage and reuse are not guaranteed. Uses idea #1.

</details>

### Q2 — Who shares a copy?

<details>
<summary>Answer</summary>

A private cache is dedicated to one user; a shared cache may serve multiple users.
The distinction matters because a personalized response must not be exposed through
an incorrectly configured shared cache. Uses ideas #2 and #11.

</details>

### Q3 — Why can one URL need multiple entries?

<details>
<summary>Answer</summary>

A resource can produce different representations for different request headers,
such as language. The response's `Vary` tells caches which request fields must
match, preventing reuse of the wrong variant. Uses idea #3.

</details>

### Q4 — What does a fresh copy guarantee?

<details>
<summary>Answer</summary>

It is within the applicable freshness lifetime, not necessarily identical to the
origin's latest state. Other request or response rules can still require validation.
Uses idea #4.

</details>

### Q5 — What is the storage difference?

<details>
<summary>Answer</summary>

Unqualified response `no-cache` allows storage but requires successful validation
before reuse. `no-store` instructs conforming HTTP caches not to store the request
or response; it does not purge older entries. Uses ideas #5 and #11.

</details>

### Q6 — What travels during a check?

<details>
<summary>Answer</summary>

For an ETag-based conditional `GET`, a cache can send its saved tag in
`If-None-Match`. A matching current representation permits a bodyless `304`;
otherwise the server normally returns the current representation in a `200`.
Uses ideas #6–8.

</details>

### Q7 — Can weak tags be used?

<details>
<summary>Answer</summary>

Yes: `If-None-Match` uses weak comparison, so a weak tag can support cache
validation. Weak equivalence does not promise byte-for-byte identity; some other
operations need stronger guarantees. Uses idea #7.

</details>

### Q8 — What if the cache is quiet?

<details>
<summary>Answer</summary>

If no request arrives during the stale-while-revalidate window, no background
validation is assured. Once outside that window, the cache cannot use this
extension alone to justify stale reuse. Uses idea #9.

</details>

### Q9 — Why does the clock not restart?

<details>
<summary>Answer</summary>

A response may already be old when a downstream cache receives it. Age calculation
accounts for upstream and local time, so ignoring upstream age would extend reuse
beyond the intended lifetime. Uses idea #10.

</details>

### Q10 — What if a shared cache sees `s-maxage`?

<details>
<summary>Answer</summary>

It uses that lifetime instead of `max-age` for the shared cache. RFC 9111 also
incorporates shared-cache revalidation after the response becomes stale, so do not
assume a stale extension automatically overrides it. Uses ideas #5 and #9.

</details>

### Q11 — Can a new header erase old copies?

<details>
<summary>Answer</summary>

No. Sending `no-store` on a later response does not itself remove an earlier
response already held by another cache. Versioned URLs, short lifetimes, or
cache-specific purge mechanisms address different parts of rollout. Uses ideas #11–12.

</details>

## Explain It Back

### E1 — A new teammate

Explain the catalog in two minutes, starting from the borrowed-book analogy.

<details>
<summary>Rubric</summary>

- Matching request and representation.
- Fresh reuse versus checking an old copy.
- Entity tag, conditional request, `304` and stored body.
- Bounded stale window and its trade-off.
- One limit of the analogy.

</details>

### E2 — A difficult product decision

Explain out loud how you would choose policies for public catalog data and
personal order details, including update and failure considerations.

<details>
<summary>Rubric</summary>

- Separates public and personalized audiences.
- Names freshness and the risk of older data.
- Distinguishes `no-cache` and `no-store`.
- Discusses versioned assets or a validation strategy.
- Does not promise stale behavior when directives conflict or support is unknown.
- Notes that policy headers are not authorization.

</details>
