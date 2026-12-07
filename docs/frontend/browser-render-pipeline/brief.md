# Browser Rendering Pipeline — Brief

> **Track:** SD · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Chromium 150.0.7871.250 (Electron 43.8.9) · **Generated:** 2026-11-23

## Explain It Like I'm 5

You are making a picture from a list of instructions. First you find the pieces,
choose how they should look, and decide where they fit. Then you draw them and put
the pieces together. If one piece gets wider, other pieces may have to move; if it
only changes color, they may stay put. You can show part of your picture before
every piece is ready.

In real terms: the browser rendering pipeline turns page content and styles into
visible updates, sometimes in several rounds.

## What It Is & Where It Shows Up

The browser rendering pipeline is the browser's work to turn document and style
information into a displayed page and update it as inputs change. Its stages are a
useful model, not an obligatory one-pass sequence.

This explains why a product card's width, color and visual position can have
different consequences. Without the distinction, it is easy to blame the wrong
operation or optimize a visible effect while breaking layout.

Look for it when expanding a card, animating a panel, or measuring a large product
grid. Interviewers often ask how HTML becomes pixels and how reflow differs from
repaint.

## Glossary

| Term | In plain words | Precise definition |
| --- | --- | --- |
| Parsing | Reading instructions into a usable form | Processing HTML or CSS input into browser representations. |
| DOM | The page's content tree | Document object model: objects representing document content and relationships. |
| CSSOM | The page's styling rules | CSS object model: objects representing stylesheets and rules. |
| Critical rendering path | The work needed for a first picture | Dependencies and processing needed to produce the initial visible result. |
| Style calculation | Choosing how pieces should look | Determining applicable style values for elements from rules, inheritance and state. |
| Layout | Figuring out where boxes fit | Calculating box sizes and positions. |
| Reflow | Figuring out positions again | A subsequent layout calculation for affected content. |
| Paint | Preparing what to draw | Producing drawing information for visual content. |
| Repaint | Drawing a changed part again | Updating affected painted content; it is distinct from layout. |
| Compositing | Putting image pieces together | Combining separately managed content into a final image. |
| Compositing layer | A separately handled picture piece | An implementation-managed unit that can sometimes be combined independently. |
| Invalidation | Marking information for a fresh look | Flagging previously calculated information for reconsideration after a change. |
| Forced synchronous layout | Asking for a size before updates can wait | Layout performed immediately when a current geometry read requires pending work. |
| Layout thrashing | Making the same size work happen repeatedly | Repeated layout work caused by alternating invalidating writes and geometry reads. |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
| --- | --- | --- | --- | --- | --- |
| 1 | Incremental rendering | basic | Some content may appear before all resources finish. | [Deep Dive](deep-dive.md), Level 1 | Q1, S5 |
| 2 | Parsing and dependencies | basic | HTML and CSS inputs and resources affect the first result. | [Deep Dive](deep-dive.md), Level 2 | Q1, Q2 |
| 3 | Style calculation | basic | Applicable rules determine style values. | [Deep Dive](deep-dive.md), Level 2 | W2, Q3 |
| 4 | Layout | basic | Geometry changes can affect other boxes. | [Deep Dive](deep-dive.md), Level 2 | W1, W4, Q4 |
| 5 | Paint | basic | Visual changes do not always change geometry. | [Deep Dive](deep-dive.md), Level 2 | W2, Q5 |
| 6 | Compositing | intermediate | Separately managed content can be combined. | [Deep Dive](deep-dive.md), Level 2 | W3, Q6 |
| 7 | Invalidation | intermediate | Different changes may need different work. | [Deep Dive](deep-dive.md), Level 3 | S1, Q7 |
| 8 | Scheduling and forced layout | intermediate | A current geometry read can force pending work. | [Deep Dive](deep-dive.md), Level 3 | S2, Q8 |
| 9 | Optimization tradeoffs | intermediate | Batch when correct; transforms change visual semantics. | [Deep Dive](deep-dive.md), Level 3 | B1, Q9 |
| 10 | Measurement | intermediate | A trace, not a property name, identifies the bottleneck. | [Deep Dive](deep-dive.md), Level 3 | B3, Q10 |

## Know This Cold

1. Parsing and necessary resources feed style, layout and visual work; rendering can
   be incremental.
2. Reflow recalculates geometry; repaint updates visual content.
3. Different changes invalidate different work; the pipeline is not always rerun.
4. A geometry read after a write can force pending layout; repeated pairs can thrash.
5. Batch reads before writes when doing so preserves the required result.
6. A transform can change visual position without changing layout flow; compositor-only
   behavior is not guaranteed.
7. Record and compare the actual interaction before claiming a performance win.

The browser-console example and observed output below are identical to the example in
[deep-dive.md](deep-dive.md), Why It Exists. It replaces the current page's body.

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

These are observed geometry values, not proof of internal paint or layer events.

## Costs & Limits

| What it costs | When it bites |
| --- | --- |
| Layout time | A change affects complex geometry, particularly with repeated forced reads. |
| Paint/raster work | Large or frequently changing visual regions require updates. |
| Layer memory | Many or large surfaces are promoted. |
| Main-thread time | Long scripts compete with work needed for responsiveness. |

At `60 Hz`, `1,000 ms ÷ 60 ≈ 16.67 ms` per display interval; at `120 Hz`,
`1,000 ms ÷ 120 ≈ 8.33 ms`. Neither interval belongs exclusively to JavaScript.
Costs and layer decisions vary by page, device and browser; no timing for the example
was measured.

## Connections

- **Prerequisites:** DOM structure and CSS box model/positioning — no notes yet;
  short primers are in [deep-dive.md](deep-dive.md), Level 1. Event loop — see your
  own notes.
- **Confusables:** React reconciliation chooses React UI updates; browser rendering
  processes the resulting page. CSR/SSR concerns where markup is produced; the
  browser pipeline concerns how received content becomes visible.
- **Unlocks:** virtualized list (windowing, from scratch), Week 6; React perf, Week 9;
  product grid + virtualized list, Week 10; Core Web Vitals, Week 14; a real perf
  pass, Week 15; Lighthouse before/after, Week 16.

## Mastery Checklist

- [ ] You can explain incremental rendering and its resource dependencies without notes.
- [ ] You can trace the card through style, layout, paint and compositing without notes.
- [ ] You can distinguish reflow, repaint and visual transforms without notes.
- [ ] You can explain forced layout and safe read/write batching without notes.
- [ ] You can diagnose an interaction using a performance recording without notes.
- [ ] You can distinguish browser rendering from React reconciliation and CSR/SSR
      without notes.
- [ ] You can explain it to someone else in two minutes, starting from the analogy,
      without notes.

## 2-Minute Revision

- Content can appear incrementally; needed resources can delay it.
- HTML/CSS → DOM/CSSOM → style → layout → paint → composite is a model, not a fixed trace.
- Layout/reflow is geometry; paint/repaint is drawing.
- A transform can move the visual card while its layout box stays put.
- Write then read current geometry can force work; repeated pairs can thrash.
- Batch only when correct; profile before and after.
- Trap: a transform does not guarantee compositor-only work.
- Trap: React reconciliation and CSR/SSR are not the browser pipeline.
