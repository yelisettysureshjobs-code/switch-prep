# Browser Rendering Pipeline — Deep Dive

> **Track:** SD · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Chromium 150.0.7871.250 (Electron 43.8.9) · **Generated:** 2026-11-23

## Why It Exists

A product card is 100 pixels wide. Change its width and immediately ask for the new
width: the browser must answer with a current value, even if it had planned to postpone
some work. Do that between many writes, and the browser may repeatedly have to bring
its calculations up to date instead of grouping the work.

The following complete example ran in the browser named above. Paste it into a browser
console on an empty page; it replaces that page's body.

```js
document.body.innerHTML = `<div id="card" style="width: 100px; height: 20px"></div>`;
const card = document.querySelector("#card");
const startLeft = card.getBoundingClientRect().left;
console.log(`initial width: ${card.offsetWidth}`);
card.style.width = "160px";
console.log(`updated width: ${card.offsetWidth}`);
card.style.transform = "translateX(40px)";
console.log(`layout width: ${card.offsetWidth}`);
console.log(`visual shift: ${card.getBoundingClientRect().left - startLeft}px`);
```

```text
initial width: 100
updated width: 160
layout width: 160
visual shift: 40px
```

These are geometry observations, **not** a recording of internal rendering stages.
In particular, the last two lines do not prove which work the browser skipped.

## Level 1 — Intuition

See the picture-making story in [brief.md](brief.md), Explain It Like I'm 5. The card
starts narrow, becomes wider, then appears shifted. A browser keeps enough information
to work out what a change affects; it need not start the whole picture again.

```text
Instructions for the card
         |
         v
what it is -> how it looks -> where it fits -> picture -> combine
                                                    ^
                                         later changes can return here
```

**Requested prerequisite primers**

- **DOM:** The browser represents page content as a tree of objects.
- A parent object can contain child objects; JavaScript can change them.
- **CSS box model:** An element's box has content, padding, border and margin.
- Box sizes and relationships help determine how elements fit together.
- For the event loop, see your own event-loop notes.

*(Idea 1)* The browser can show available content while later content or resources are
still arriving. There may be multiple updates, not one final pass; blocking resources
and other dependencies can delay particular updates.

**Recap:** The card's width and its apparent position can change separately.
The browser can make and update parts of a picture over time.

**Check yourself (C1):** Must the whole page and every image arrive before anything can
appear?

<details>
<summary>Answer</summary>

No. The browser can render incrementally, although resources needed for a particular
render can delay it.

</details>

## Level 2 — How It Actually Works

The following is a **conceptual dependency map**, not an observed trace of our run.
Browsers can overlap, skip, repeat or implement these operations differently.

```text
HTML bytes -> DOM -------+
                         +-> style -> layout -> paint -> composite -> screen
CSS bytes  -> CSSOM -----+       ^        ^       ^          ^
                                  |        |       |          |
                             later changes enter at the needed work
```

### Input and rules

*(Idea 2)* Parsing turns incoming HTML into the document object model, or **DOM**, and
CSS into a CSS object model, or **CSSOM**. The DOM represents content and relationships;
the CSSOM represents style rules. The **critical rendering path** is the set of work
and dependencies needed to produce the initial visible result. Relevant stylesheets
can block initial rendering; a classic parser-blocking script can pause HTML parsing.
The browser may fetch other resources concurrently. Without these dependencies being
ready when needed, the browser may have insufficient information for the intended
appearance. See [MDN's browser overview](https://developer.mozilla.org/en-US/docs/Web/Performance/Guides/How_browsers_work)
and [render-blocking CSS](https://web.dev/articles/critical-rendering-path/render-blocking-css).

*(Idea 3)* **Style calculation** determines applicable values for elements from rules,
the cascade and inherited values. In our example the card starts with a specified
`width` of `100px`; setting its inline `width` to `160px` changes the input for later
work. The browser needs style information before it can determine a styled box's
geometry and appearance. Computed values and actual geometry are related, not
interchangeable.

### Geometry, drawing and combining

*(Idea 4)* **Layout** determines box sizes and positions. The initial `offsetWidth`
read reported `100`; after the width write the next read reported `160`. Both reads
ask for layout width, including padding and borders and rounded to an integer. A
subsequent geometry calculation is often called **reflow**. A width change can affect
other boxes too, because their positions or sizes can depend on it.

*(Idea 5)* **Paint** produces drawing information for visual content, such as text,
backgrounds and borders. A **repaint** updates affected visual content; it is not the
same operation as recalculating geometry. A color change can require visual updating
without changing box dimensions. The console example alone does not establish whether
a paint occurred; a performance recording is needed to investigate actual work.

*(Idea 6)* **Compositing** combines separately managed painted content into the final
image. A **compositing layer** is an implementation-managed piece that can sometimes be
combined independently. After `translateX(40px)`, our card's `offsetWidth` remained
`160`, while its visual left edge moved `40px`. This demonstrates different layout
and visual geometry, not proof of layer creation or a compositor-only update.

**Recap:** Input and styles feed geometry and drawing; compositing can combine pieces.
The sequence is a useful model, not a promise that every step runs on every change.

**Check yourself (C2):** If the card's text color changes, must its width change?

<details>
<summary>Answer</summary>

No. A color change need not change box geometry. The browser still has to make the
visual change visible, but the exact work should be checked in a trace.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| Instructions describe a picture | HTML and CSS are parsed | 2 |
| Choose each piece's look | Style calculation | 3 |
| Decide where pieces fit | Layout and reflow | 4 |
| Draw a piece | Paint and repaint | 5 |
| Put separate sheets together | Compositing | 6 |
| Change only what is needed | Invalidation and scheduled work | 7, 8 |

Where the analogy breaks:

- The browser is not necessarily using literal sheets or one layer per element.
- It can work incrementally and can revisit earlier work, unlike a fixed assembly line.
- A visible movement does not establish which internal operations were skipped.
- Scripts, resources and browser scheduling affect when changes become visible.

## Level 3 — The Formal Picture

### Changes and dependencies

*(Idea 7)* **Invalidation** means marking previously calculated information as needing
reconsideration after a change. It is not a guarantee of how much work will result.

| Change to the card | Typical work to investigate | Important qualification |
| --- | --- | --- |
| `width` changes | Style, layout, then visual update | Dependent boxes can also be affected. |
| `color` changes | Style and visual update | Geometry need not change; paint depends on context. |
| `transform` changes | Style and potentially compositing | It can avoid layout for movement, but layer promotion and avoiding paint are not guaranteed. |

Reflow concerns geometry; repaint concerns visual content. A reflow can lead to paint,
but a repaint need not require reflow. Some changes are optimized or produce no
visible change. The CSS rendering model is not a requirement that every browser expose
the same internal stages.

### When work happens

*(Idea 8)* Browsers can defer work until a rendering opportunity. A **forced synchronous
layout** occurs when code requests up-to-date geometry after invalidating it and the
browser must calculate it before returning the answer. In the card example the width
read after the write requests the current value; the console output does not itself
measure or prove the internal work.

Repeated write/read pairs can cause **layout thrashing**: repeated synchronous work
within one interaction. `requestAnimationFrame` requests a callback before a future
repaint, but does not guarantee a paint immediately after the callback or make
write-then-read safe. The [HTML Standard's event-loop processing model](https://html.spec.whatwg.org/multipage/webappapis.html#update-the-rendering)
describes updating rendering; [MDN's requestAnimationFrame documentation](https://developer.mozilla.org/en-US/docs/Web/API/Window/requestAnimationFrame)
describes the callback. Timing, visibility and scheduling remain browser-dependent.

### Reducing and measuring work

*(Idea 9)* When an interaction can use the current geometry, read all necessary
values first, then make the writes. If the correct answer genuinely requires geometry
*after* a change, a later read may still require layout; do not use stale values just
to avoid it. A `transform` can move a card visually without changing normal layout
geometry, but it does not reserve the card's new visual space for neighbours.
Promoting many layers can consume memory; use it only when a trace justifies it.

*(Idea 10)* Record the same interaction before and after a change in the browser's
performance tool, on comparable content and device conditions. Inspect the main-thread
events, their duration, relevant layout/paint events, and frame timing; check a forced
reflow insight if available. Repeat and compare rather than infer a win from a property
name. For a `60 Hz` display the interval is `1,000 ms ÷ 60 ≈ 16.67 ms`; at `120 Hz`
it is `1,000 ms ÷ 120 ≈ 8.33 ms`. These are entire display intervals, **not** budgets
reserved exclusively for JavaScript or layout. Missing one does not by itself identify
the cause.

The example's timings and internal events were **not measured** for this document.
See [web.dev on forced layout](https://web.dev/articles/avoid-large-complex-layouts-and-layout-thrashing)
and the [Chrome 129 Performance panel tutorial](https://developer.chrome.com/docs/devtools/performance);
the panel's UI can differ in other versions.

**Recap:** Work depends on what became invalid and on browser scheduling.
Read/write ordering and measurement are more reliable than property-name folklore.

**Check yourself (C3):** Why can a width write followed by a geometry read be costly?

<details>
<summary>Answer</summary>

The read needs current geometry, so the browser may have to apply pending style and
layout work immediately. Repeating that pattern can prevent useful batching.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| Chromium vs Firefox | DevTools labels and engine internals differ; Firefox often calls layout work reflow. | Browser-specific; verify in the target browser. |
| Foreground vs hidden document | Animation callbacks may be paused in hidden tabs; a callback is not a reliable background clock. | Most browsers, per MDN's `requestAnimationFrame` documentation. |
| Classic blocking script vs `async`/`defer` | Parsing and execution scheduling differ; CSS dependencies can also affect execution. | Browser HTML processing; see your script-loading notes when available. |
| `offsetWidth` vs `getBoundingClientRect()` | The first reports integer layout width; the latter reports a visual bounding rectangle that reflects transforms. | Browser DOM APIs; see Warm-Up W3. |

## Compared With What You Know

| Aspect | React reconciliation | Browser rendering pipeline |
| --- | --- | --- |
| Main concern | React determines and applies UI changes. | The browser turns document/style state into visual updates. |
| Relationship | React may change DOM properties. | DOM changes may cause browser rendering work, depending on the change. |

Tell them apart: React chooses UI updates; the browser handles resulting page rendering.
See your React reconciliation notes when you reach them.

| Aspect | CSR/SSR rendering strategies | Browser rendering pipeline |
| --- | --- | --- |
| Main concern | Where and when application markup is produced. | How the browser processes content into an image. |
| Relationship | Either strategy can deliver content to a browser. | Both still require browser-side rendering of displayed content. |

Tell them apart: CSR/SSR chooses where markup is produced; the pipeline describes
browser-side visual work.

## Where It's Used

- **Illustrative:** A product grid expands a card. Investigate layout if neighbours
  move, rather than assuming this is just a color repaint.
- **Illustrative:** A virtualized list keeps its live DOM bounded. It can reduce the
  amount of content a browser needs to consider; verify actual costs and accessibility.
- **Illustrative:** An animated card uses `transform` when only its visual position
  should change. Use layout-affecting positioning instead if surrounding content must
  actually reserve the new space.
- **Documented:** Chrome DevTools' Performance tutorial demonstrates recording and
  inspecting a slow animation, including frame and CPU activity; its screenshots and
  UI refer to Chrome 129. See the [tutorial](https://developer.chrome.com/docs/devtools/performance).

No learner code was supplied, so none is attributed to you.

## Misconceptions & Traps

No prior model or code was supplied in the intake; these are general traps.

1. **“Every change repeats the entire pipeline.”** It seems reasonable because the
   pipeline is drawn as a line. Different changes invalidate different information,
   and browsers can optimize work. The diagram is a dependency model, not a trace.
2. **“Repaint and reflow are synonyms.”** Both can follow a CSS change. Reflow concerns
   geometry; repaint concerns drawing. The color example in Warm-Up W2 keeps the
   card's observed layout width unchanged.
3. **“A transform changes layout width.”** The card looks different, so its layout box
   can seem different too. Warm-Up W3 shows a `100` layout width and a `200` visual
   bounding width for a scale of two. The surrounding layout still uses layout geometry.
4. **“Every transform is compositor-only.”** Some transform animations can be
   composited independently, but layer allocation and paint work depend on browser
   and context. Verify with a trace.
5. **“Reading geometry is always free.”** It can be cheap when current calculations
   are already valid. Following a geometry-changing write, it can force pending work
   before returning; the returned number alone does not measure that cost.
6. **“`requestAnimationFrame` guarantees 60 frames per second.”** It asks for a callback
   before a future repaint, not a guaranteed frame rate. A busy main thread or a hidden
   tab can change when callbacks happen.

## Limits & Trade-offs

| Cost or limit | When it matters | Response |
| --- | --- | --- |
| Layout work | Complex or numerous affected boxes, especially repeated forced reads | Batch where semantics permit; measure affected work. |
| Paint and raster work | Large or frequently changing visual regions | Inspect paint activity and reduce affected work if the trace supports it. |
| Layer memory | Many or large promoted surfaces | Avoid blanket promotion; compare memory and rendering behavior. |
| Visual vs layout position | A transform moves pixels without changing surrounding flow | Use a geometry change when neighbours must reflow. |
| Main-thread contention | Long scripts leave less time for visual updates and interaction | Inspect the recording; reduce or split the actual long work. |

The pipeline is not an optional feature to turn off. Choose an optimization for the
desired behavior and verify that it improves the measured bottleneck without breaking
layout, usability or accessibility.

## Interview Notes

A common opening asks how a browser turns HTML and CSS into pixels, then asks what
happens when a property changes. A useful answer names incremental parsing, style,
layout, paint and compositing, then separates reflow from repaint and explains the
write/read trap. Follow-ups typically probe whether transforms always avoid paint,
how to diagnose jank, and why React rendering is not the same as browser rendering.

For a two-minute answer, start with the picture analogy, follow the card's width and
visual shift, then describe one measured tradeoff. Say explicitly that a diagram of
stages is a model, not a guarantee of a fixed engine implementation.
