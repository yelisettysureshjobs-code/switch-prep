# Browser Rendering Pipeline — Practice

> **Track:** SD · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Chromium 150.0.7871.250 (Electron 43.8.9) · **Generated:** 2026-11-23

## How to Use This File

Use your design-question study method for the out-loud items; answers and hints are
collapsed. Predict the Warm-Up results before running them, and reload an empty page
between snippets because each replaces the body. Work the builds from memory and
record your own results in your notes. Browser observations below were made in the
runtime above; a console value does not reveal the browser's internal trace.

## Warm-Up

### W1 — A wider card

Predict the console output.

```js
document.body.innerHTML = `<div id="card" style="width: 100px"></div>`;
const card = document.querySelector("#card");
card.style.width = "160px";
console.log(card.offsetWidth);
```

<details>
<summary>Output and why</summary>

```text
160
```

The read asks for the current layout width after the write; it can require pending
work to be brought up to date (ideas #4, #8).

</details>

### W2 — A different appearance

Predict both console lines.

```js
document.body.innerHTML = `<div id="card" style="width: 100px; color: red"></div>`;
const card = document.querySelector("#card");
card.style.color = "blue";
console.log(getComputedStyle(card).color);
console.log(card.offsetWidth);
```

<details>
<summary>Output and why</summary>

```text
rgb(0, 0, 255)
100
```

The computed color changed but the reported layout width did not. This does not
reveal whether painting happened (ideas #3, #5, #7).

</details>

### W3 — A changed shape

Predict both console lines.

```js
document.body.innerHTML = `<div id="card" style="width: 100px; transform-origin: left top"></div>`;
const card = document.querySelector("#card");
card.style.transform = "scaleX(2)";
console.log(card.offsetWidth);
console.log(card.getBoundingClientRect().width);
```

<details>
<summary>Output and why</summary>

```text
100
200
```

The layout width remains `100`; the transformed visual bounding rectangle is twice
as wide. The readings do not prove which layers or paint operations were used
(ideas #4, #6, #9).

</details>

### W4 — Two ways to hide

Predict both console lines.

```js
document.body.innerHTML = `<div id="card" style="width: 100px"></div>`;
const card = document.querySelector("#card");
card.style.visibility = "hidden";
console.log(card.offsetWidth);
card.style.display = "none";
console.log(card.offsetWidth);
```

<details>
<summary>Output and why</summary>

```text
100
0
```

The hidden card still has a layout box; `display: none` removes that box. The two
changes can therefore have different layout consequences (ideas #4, #7).

</details>

## Spot It

### S1 — The expanding grid

Opening one card moves every card below it. Which rendering work should you investigate
first, and why?

<details>
<summary>Answer</summary>

Investigate layout: changed geometry can reposition dependent boxes. Confirm the
actual work in a trace rather than assuming the whole document was recalculated
(ideas #4, #7, #10).

</details>

### S2 — One repeated interaction

An interaction loops over cards; each iteration writes a width and immediately reads a
card's geometry. It becomes slow as the list grows. What pattern might be responsible?

<details>
<summary>Answer</summary>

Repeated write/read pairs can cause layout thrashing. Each geometry read may force
pending calculations; inspect the performance recording (ideas #8, #10).

</details>

### S3 — A change that does not make room

A card appears to slide over a neighboring card, but the neighbor stays where it was.
What distinction explains the behavior?

<details>
<summary>Answer</summary>

A visual transform can move the displayed card without moving its layout box or
reserving space for neighbours. If the neighbor must move, choose a layout-affecting
change and measure it (ideas #6, #9).

</details>

### S4 — A framework update

A teammate says an expensive React reconciliation and a long browser layout are the
same event. Are they?

<details>
<summary>Answer</summary>

No. React reconciliation determines React's UI updates; browser layout calculates
box geometry. A React update can cause DOM changes that lead to browser work, but
the costs are distinct (ideas #4, #7).

</details>

### S5 — Where markup comes from

A server sends ready-made product markup. A teammate says this removes the need for the
browser to perform page rendering. Is this a pipeline optimization or a different
question?

<details>
<summary>Answer</summary>

It is a different question: server-side rendering concerns where markup is produced.
The browser still processes received content and styles into a visible result
(ideas #1, #2).

</details>

## Build It

### B1 — Virtualized list

*Scheduled: Week 6 — virtualized list (windowing, from scratch) · Mode: from memory*

**Task.** Build a scrollable list of 100 numbered product cards with fixed `40px` rows
inside a `200px` viewport. Keep the rendered rows limited to the visible window and
two extra rows on each side where available. At the top the list begins with Product 1;
after scrolling, the window changes; at the bottom Product 100 remains reachable.
Keep the scroll container keyboard focusable and discuss accessibility limits.

<details>
<summary>Hint 1 — where to look</summary>

Which information about the viewport changes when the user scrolls, and what must
remain the same size?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Keep a full-height scroll space, but create only rows intersecting the window plus
overscan, positioning each at its original offset.

</details>

<details>
<summary>Solution</summary>

**Approach.** Calculate the start and exclusive end from scroll position and viewport
height, clamp both to the data, then replace only the displayed rows. This fixed-height
exercise is not a general-purpose accessible virtualization library.

Save as an HTML file and open it in a browser. This complete block was run in Chromium
150.0.7871.250: at scroll positions `0`, `400`, and `3800`, it rendered `7`, `9`, and
`7` list items respectively; the last window ended at Product 100.

```html
<!doctype html>
<meta charset="utf-8">
<title>Product list</title>
<div id="viewport" role="list" aria-label="Products" tabindex="0"
  style="height: 200px; overflow-y: auto; position: relative">
  <div id="space" style="position: relative"></div>
</div>
<script>
  const items = Array.from({ length: 100 }, (_, index) => `Product ${index + 1}`);
  const viewport = document.querySelector("#viewport");
  const space = document.querySelector("#space");
  const rowHeight = 40;
  const overscan = 2;
  space.style.height = `${items.length * rowHeight}px`;
  const render = () => {
    const start = Math.max(0, Math.floor(viewport.scrollTop / rowHeight) - overscan);
    const end = Math.min(items.length, Math.ceil((viewport.scrollTop + viewport.clientHeight) / rowHeight) + overscan);
    const rows = items.slice(start, end).map((item, index) => {
      const position = start + index;
      const row = document.createElement("div");
      row.setAttribute("role", "listitem");
      row.setAttribute("aria-setsize", String(items.length));
      row.setAttribute("aria-posinset", String(position + 1));
      row.style.cssText = `position: absolute; top: ${position * rowHeight}px; height: ${rowHeight}px; box-sizing: border-box`;
      row.textContent = item;
      return row;
    });
    space.replaceChildren(...rows);
  };
  viewport.addEventListener("scroll", render);
  render();
</script>
```

**Edge cases checked in the browser:** first window, middle window, and final window.
The fixed-height example contains no focusable row controls; replacing rows would lose
focus if controls were added. Offscreen items are absent from the accessibility tree,
so test with assistive technology and consider an accessible paginated alternative.
Variable row heights, resizing, dynamic data and focus retention are deliberate cuts.

**Uses ideas:** #4, #7, #9, #10

</details>

### B2 — Product grid + virtualized list

*Scheduled: Week 10 — product grid + virtualized list · Mode: from memory*

**Task.** Starting with your scheduled grid, constrain a demo to fixed-height rows and
make the displayed window track scroll. Check the first item, a middle window and the
last item. Compare rendered DOM counts with and without windowing and note one
accessibility limitation.

<details>
<summary>Hint 1 — where to look</summary>

What must remain scrollable even when most cards are absent from the DOM?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Use a full-size placeholder with a bounded set of positioned rows; clamp the window.

</details>

<details>
<summary>Solution</summary>

**Approach.** Adapt B1's fixed-row window to your grid; account for columns when
mapping item indexes to rows. Measure the actual DOM and inspect the first, middle,
and last positions. Do not copy the single-column example unchanged and call it a
grid.

**Edge cases to check:** incomplete last row, changing viewport width, first and last
items, keyboard focus and screen-reader access. No grid-specific code or measurements
were run here; validate your own version.

**Uses ideas:** #4, #7, #9, #10

</details>

### B3 — A real perf pass

*Scheduled: Week 15 — a real perf pass · Mode: timed on your study method*

**Task.** On a page you control, record a card interaction in the Performance panel.
Compare two versions with the same visible result: one alternates geometry writes and
reads; the other reads existing geometry before its writes when that preserves
correctness. Report the browser, workload and observed results, including if there is
no meaningful difference.

<details>
<summary>Hint 1 — where to look</summary>

What evidence in the recording can locate work inside the interaction?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Look for repeated forced layout near the write/read loop; batch only when the required
values have the same meaning.

</details>

<details>
<summary>Solution</summary>

**Approach.** Follow the measurement steps in [deep-dive.md](deep-dive.md), Level 3.
Record comparable interactions more than once, inspect relevant events and durations,
and preserve the final UI behavior. No particular speedup is promised.

**Edge cases to check:** no pending writes, a read that genuinely needs new geometry,
and a run where the trace does not show layout as the bottleneck. Your measurements
have not been run here.

**Uses ideas:** #8, #9, #10

</details>

## Self-Check Questions

### Q1 — First appearance

Must all page resources finish before any content is visible? Why?

<details>
<summary>Answer</summary>

No. Browsers can parse and render incrementally, although resources needed for a
particular render can hold it back. The exact timing depends on the page and browser
(ideas #1, #2).

</details>

### Q2 — Two inputs

What do the DOM and CSSOM contribute to rendering?

<details>
<summary>Answer</summary>

The DOM represents document content and relationships; the CSSOM represents style
rules. The browser uses these inputs to determine how content should be presented
(idea #2).

</details>

### Q3 — Choosing a look

What does style calculation contribute before box geometry can be determined?

<details>
<summary>Answer</summary>

It determines applicable style values from the rules and element state. Those values
help determine geometry and appearance; computed style alone is not a measurement of
the finished visual rectangle (idea #3).

</details>

### Q4 — A change to width

Why might making one card wider move another card?

<details>
<summary>Answer</summary>

Layout determines box sizes and positions, and boxes can depend on one another.
Recalculating the changed card's geometry may also change another box's placement
(idea #4).

</details>

### Q5 — Two kinds of work

How can a visual change happen without a change in geometry?

<details>
<summary>Answer</summary>

A change such as text color can change appearance while the layout box stays the same.
Visual updating and geometry recalculation are different kinds of work (idea #5).

</details>

### Q6 — Pieces of the image

What does compositing do, and why is one element not automatically one layer?

<details>
<summary>Answer</summary>

Compositing combines separately managed content into a final image. Layer allocation
is a browser implementation decision, so element boundaries alone do not prove which
layers exist (idea #6).

</details>

### Q7 — Starting again

Why is “every CSS change always reruns all stages” a poor mental model?

<details>
<summary>Answer</summary>

A change invalidates only information that may need reconsideration, and a browser can
skip, combine or optimize work. The exact behavior depends on context and should be
measured (idea #7).

</details>

### Q8 — An urgent question

Why can a geometry read after a write take longer than expected?

<details>
<summary>Answer</summary>

It requests current geometry, which may require the browser to calculate pending style
and layout immediately. Repeating writes and reads can repeat this work (idea #8).

</details>

### Q9 — A tempting shortcut

Why not replace every width animation with a transform?

<details>
<summary>Answer</summary>

Transforms change visual geometry without making neighbouring boxes reserve the new
space. They also do not guarantee compositor-only work; choose the semantics first
and measure (idea #9).

</details>

### Q10 — A number on a slide

At `120 Hz`, what is the display interval, and how much of it belongs exclusively to
JavaScript?

<details>
<summary>Answer</summary>

`1,000 ms ÷ 120 ≈ 8.33 ms` per display interval. None is exclusively reserved for
JavaScript; rendering and other work also need time, and actual scheduling varies
(idea #10).

</details>

## Explain It Back

### E1 — Teach a teammate

Explain the card and the picture analogy out loud in two minutes.

<details>
<summary>Rubric</summary>

- Content can appear incrementally; needed resources may delay it.
- Parsing and style feed geometry and drawing.
- Reflow and repaint describe different work.
- Visual movement can differ from layout geometry.
- The diagram is a model, not proof of actual engine events.
- Explain one analogy limitation.

</details>

### E2 — Defend a choice

Explain how you would investigate a janky card interaction and defend one change.

<details>
<summary>Rubric</summary>

- Describe the interaction and capture a comparable baseline.
- Locate the expensive event rather than guessing from the CSS property.
- Explain the potential write/read problem.
- Batch only if the values retain the required meaning.
- Check layout semantics, visual behavior and accessibility.
- Repeat the measurement and report an inconclusive result honestly.

</details>
