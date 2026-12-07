# React Render, Commit, Batching and StrictMode — Practice

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Node v22.14.0, React and React DOM 19.2.0, jsdom 26.1.0 · **Generated:** 2026-11-23

## How to Use This File

Follow your concept-study method. Try each item before opening its answer.
Warm-ups use the specified development test environment; their outputs are
observations, not promises about exact call counts in every environment.
Build from memory; answer Explain It Back aloud. Record your own result in your
own notes, in your own words.

## Warm-Up

Each complete snippet is run with React 19.2.0, React DOM 19.2.0 and jsdom
26.1.0 in Node v22.14.0. What does it print? `act` flushes the test updates.

### W1 — One click

```js
const { JSDOM } = require("jsdom");
const dom = new JSDOM("<div id='root'></div>");
global.window = dom.window;
global.document = dom.window.document;
global.IS_REACT_ACT_ENVIRONMENT = true;
const { act, createElement, useState } = require("react");
const { createRoot } = require("react-dom/client");
const root = createRoot(document.getElementById("root"));
function Counter() {
  const [count, setCount] = useState(0);
  return createElement("button", { onClick: () => {
    setCount(count + 1);
    setCount(count + 1);
    console.log("handler:", count);
  } }, String(count));
}
async function main() {
  await act(() => root.render(createElement(Counter)));
  await act(() => document.querySelector("button").click());
  console.log("DOM:", document.querySelector("button").textContent);
  await act(() => root.unmount());
  dom.window.close();
}
main().catch(error => { console.error(error); process.exitCode = 1; });
```

<details>
<summary>Output and why</summary>

```text
handler: 0
DOM: 1
```

Both replacements are calculated from the same `0` snapshot; the handler's local
value does not change. Ideas #3–5.

</details>

### W2 — Two requests

```js
const { JSDOM } = require("jsdom");
const dom = new JSDOM("<div id='root'></div>");
global.window = dom.window;
global.document = dom.window.document;
global.IS_REACT_ACT_ENVIRONMENT = true;
const { act, createElement, useState } = require("react");
const { createRoot } = require("react-dom/client");
const root = createRoot(document.getElementById("root"));
function Counter() {
  const [count, setCount] = useState(0);
  return createElement("button", { onClick: () => {
    setCount(n => n + 1);
    setCount(n => n + 1);
  } }, String(count));
}
async function main() {
  await act(() => root.render(createElement(Counter)));
  await act(() => document.querySelector("button").click());
  console.log("DOM:", document.querySelector("button").textContent);
  await act(() => root.unmount());
  dom.window.close();
}
main().catch(error => { console.error(error); process.exitCode = 1; });
```

<details>
<summary>Output and why</summary>

```text
DOM: 2
```

The queued functions apply successively: `0 -> 1 -> 2`. Ideas #4–5.

</details>

### W3 — A different order

```js
const { JSDOM } = require("jsdom");
const dom = new JSDOM("<div id='root'></div>");
global.window = dom.window;
global.document = dom.window.document;
global.IS_REACT_ACT_ENVIRONMENT = true;
const { act, createElement, useState } = require("react");
const { createRoot } = require("react-dom/client");
const root = createRoot(document.getElementById("root"));
function Counter() {
  const [count, setCount] = useState(0);
  return createElement("button", { onClick: () => {
    setCount(n => n + 1);
    setCount(count + 5);
  } }, String(count));
}
async function main() {
  await act(() => root.render(createElement(Counter)));
  await act(() => document.querySelector("button").click());
  console.log("DOM:", document.querySelector("button").textContent);
  await act(() => root.unmount());
  dom.window.close();
}
main().catch(error => { console.error(error); process.exitCode = 1; });
```

<details>
<summary>Output and why</summary>

```text
DOM: 5
```

The increment produces `1`, then the replacement calculated from snapshot `0`
replaces it with `5`. Ideas #3–4.

</details>

### W4 — The first mount

```js
const { JSDOM } = require("jsdom");
const dom = new JSDOM("<div id='root'></div>");
global.window = dom.window;
global.document = dom.window.document;
global.IS_REACT_ACT_ENVIRONMENT = true;
const { act, createElement, StrictMode, useEffect } = require("react");
const { createRoot } = require("react-dom/client");
const root = createRoot(document.getElementById("root"));
function Counter() {
  console.log("render");
  useEffect(() => {
    console.log("setup");
    return () => console.log("cleanup");
  }, []);
  return createElement("button", null, "0");
}
async function main() {
  await act(() => root.render(createElement(StrictMode, null, createElement(Counter))));
  console.log("DOM:", document.querySelector("button").textContent);
  await act(() => root.unmount());
  dom.window.close();
}
main().catch(error => { console.error(error); process.exitCode = 1; });
```

<details>
<summary>Output and why</summary>

```text
render
render
setup
cleanup
setup
DOM: 0
cleanup
```

The root StrictMode development test repeats render and the effect setup/cleanup
check; the final cleanup is the explicit unmount. It performs no click and says
nothing about browser paint. This is the observed run, not a portable call-count
contract. Ideas #1, #2, #6–8, #10.

</details>

## Spot It

### S1 — Duplicate messages

A developer sees two component-body messages on first load in a development
root and concludes a user clicked twice. What should they check first?

<details>
<summary>Answer</summary>

Check whether the root is wrapped in StrictMode and distinguish component calls
from event-handler calls and committed DOM. One observed pair of logs is not
proof of two clicks. Ideas #1, #8, #10.

</details>

### S2 — A list problem

After a list is reordered, a row keeps the wrong local state. Is “batching”
the first mechanism to investigate?

<details>
<summary>Answer</summary>

No: investigate reconciliation and whether keys identify the same item across
reorders. Batching concerns grouping updates, not which old row corresponds to a
new row. This is a confusable, not a full keys lesson.

</details>

### S3 — A connection problem

A development mount briefly opens, closes and reopens a connection. What should
the developer inspect before disabling any checks?

<details>
<summary>Answer</summary>

Inspect the root StrictMode effect check and whether cleanup truly undoes
setup. This is an effect lifecycle issue, not a component-body render call.
Ideas #7–8.

</details>

### S4 — A language directive

A plain JavaScript file has a `"use strict"` directive but no React. Does that
explain React's extra development component calls?

<details>
<summary>Answer</summary>

No. JavaScript strict mode changes language execution rules; React StrictMode
is a React subtree wrapper with development checks. Idea #8.

</details>

### S5 — A changed screen

A component logs during a slow transition, but the user never sees that
particular result. Is the log sufficient evidence of a committed screen?

<details>
<summary>Answer</summary>

No. Concurrent rendering can be interrupted or abandoned, so a render-body log
does not prove a commit. Inspect committed work and the DOM instead. Ideas #6,
#9–10.

</details>

## Build It

### B1 — Virtualized list

*Scheduled: Week 6 — virtualized list (windowing, from scratch) · Mode: from memory*

**Task.** In a React app, display 200 numbered rows of fixed height `30px` in a
`180px` scroll area. Render the visible rows plus at most one neighboring row
on each side. At the top, include rows `0` through `6`; scrolling changes the
displayed slice without changing the full scroll height.

<details>
<summary>Hint 1</summary>

Which measurements describe the visible region, and which belong to the full list?

</details>

<details>
<summary>Hint 2</summary>

Derive the slice from scroll position during render and keep the total-height
spacer independent of the number of mounted rows.

</details>

<details>
<summary>Solution</summary>

**Approach.** Store only scroll position; calculate slice boundaries from it.
Keep the calculation pure so React may repeat it safely.

Verified in jsdom after JSX compilation with esbuild 0.25.0; browser paint and
focus were not tested. Paste into a Vite React `App.jsx` sandbox to try it.

```jsx
import { useState } from "react";

const items = Array.from({ length: 200 }, (_, id) => `Row ${id}`);
const rowHeight = 30;
const viewportHeight = 180;

export default function App() {
  const [scrollTop, setScrollTop] = useState(0);
  const start = Math.max(0, Math.floor(scrollTop / rowHeight) - 1);
  const end = Math.min(items.length, Math.ceil((scrollTop + viewportHeight) / rowHeight) + 1);

  return (
    <div
      style={{ height: viewportHeight, overflowY: "auto" }}
      onScroll={event => setScrollTop(event.currentTarget.scrollTop)}
    >
      <div style={{ height: items.length * rowHeight, position: "relative" }}>
        {items.slice(start, end).map((item, index) => (
          <div
            key={item}
            style={{ position: "absolute", top: (start + index) * rowHeight, height: rowHeight }}
          >
            {item}
          </div>
        ))}
      </div>
    </div>
  );
}
```

**Edge cases tested in jsdom:** top and bottom slice bounds, a middle scroll and
the spacer height. Variable-height rows and keyboard-focus retention are
deliberately outside this exercise; a production list must address them.

**Uses ideas:** #1, #2, #6, #9–10.

</details>

### B2 — Nested comments

*Scheduled: Week 7 — nested comments (recursive render) · Mode: from memory*

**Task.** Render a parent comment and one reply. Add a button to increment the
parent's count twice per click; the reply remains visible. Starting at `0`,
one click should display `2` and a second should display `4`.

<details>
<summary>Hint 1</summary>

Where is the parent count stored, and what is fixed while its handler runs?

</details>

<details>
<summary>Hint 2</summary>

Queue two updates that each derive their result from the preceding queued value.

</details>

<details>
<summary>Solution</summary>

**Approach.** Render the tree recursively, storing the count in the parent app.
Use functional updates so both requests compose instead of replacing from the
same snapshot.

Verified in jsdom after JSX compilation with esbuild 0.25.0; not tested in a
browser. Paste into a Vite React `App.jsx` sandbox to try it.

```jsx
import { useState } from "react";

const comments = [{ id: "p", text: "Parent", replies: [
  { id: "r", text: "Reply", replies: [] }
] }];

function Comment({ comment, count, onIncrement }) {
  return (
    <li>
      {comment.text}
      {comment.id === "p" && <button onClick={onIncrement}>Count: {count}</button>}
      {comment.replies.length > 0 && (
        <ul>
          {comment.replies.map(reply => (
            <Comment key={reply.id} comment={reply} count={count} onIncrement={onIncrement} />
          ))}
        </ul>
      )}
    </li>
  );
}

export default function App() {
  const [count, setCount] = useState(0);
  const increment = () => {
    setCount(n => n + 1);
    setCount(n => n + 1);
  };
  return <ul>{comments.map(comment => (
    <Comment key={comment.id} comment={comment} count={count} onIncrement={increment} />
  ))}</ul>;
}
```

**Edge cases tested in jsdom:** a comment with no replies creates no nested
list, and the reply remains after two clicks. Loading, editing and persistence
are deliberately excluded.

**Uses ideas:** #3–5.

</details>

## Self-Check Questions

### Q1 — Two steps

How do the two main steps differ?

<details>
<summary>Answer</summary>

Render calls components to calculate a description; commit applies selected
changes. Separating them lets React discard unfinished calculations without
applying their DOM changes. Ideas #1–2.

</details>

### Q2 — A value in a handler

Why can a log immediately after a setter show the old value?

<details>
<summary>Answer</summary>

The handler retains the state snapshot from the render that created it. The
setter requests work for a later render rather than changing that local value.
Idea #3.

</details>

### Q3 — Two forms of request

What is the difference between `setCount(count + 1)` and
`setCount(n => n + 1)` when several are queued?

<details>
<summary>Answer</summary>

The first queues a replacement computed using the current snapshot; the second
queues a function applied to the preceding queue result. The latter composes
when each increment depends on the previous one. Idea #4.

</details>

### Q4 — Grouping

What does batching buy, and what boundary should you not assume?

<details>
<summary>Answer</summary>

Grouping compatible updates can avoid intermediate renders and partially
updated interfaces. It does not promise one commit for every update in an
entire event-loop turn; separate clicks, priorities and synchronous flushing
matter. Idea #5.

</details>

### Q5 — Repeating work

Why must a component avoid mutating a shared array in its body?

<details>
<summary>Answer</summary>

React can repeat or abandon render work, leaving mutations behind even if that
particular result never commits. Calculate a new value instead, and move real
external synchronization to the appropriate event or effect. Ideas #6, #9.

</details>

### Q6 — Two effects

When would a layout effect be appropriate, and why is it not the default?

<details>
<summary>Answer</summary>

Use it when a DOM measurement must affect the result before repaint, such as a
tooltip's position. Its work blocks paint, so prefer a passive effect when
before-paint work is not required. Idea #7.

</details>

### Q7 — A timing claim

Does a passive effect prove the browser painted? Why?

<details>
<summary>Answer</summary>

No. React may run an interaction-driven passive effect before paint, although
it runs after commit. The order relative to paint is not unconditional. Idea #7.

</details>

### Q8 — A development check

What does a root StrictMode effect check expose, and what changes below the root?

<details>
<summary>Answer</summary>

The extra setup/cleanup cycle reveals missing or asymmetric cleanup. Current
React docs say a non-root boundary does not repeat the initial effect cycle
without its parent; do not assume every historical version has identical
behavior. Idea #8.

</details>

### Q9 — An unfinished update

What can happen to work started by a concurrent render?

<details>
<summary>Answer</summary>

React may pause, resume or abandon it before commit. This does not imply
multiple JavaScript threads or that every update is interruptible. Idea #9.

</details>

### Q10 — Evidence

How would you distinguish expensive component calls from actual committed work?

<details>
<summary>Answer</summary>

Use render logs only as a clue and inspect commits with React DevTools or
Profiler, then measure browser painting separately if relevant. Development
StrictMode adds diagnostic work, so use a production-like comparison for real
performance decisions. Idea #10.

</details>

## Explain It Back

### E1 — Teach a teammate

Explain the counter from the card analogy in two minutes without notes.

<details>
<summary>Rubric</summary>

- The card is a description, and the board is the displayed DOM.
- Render calculates; commit applies needed changes.
- The click handler retains its `0` snapshot.
- Replacement followed by an updater yields `2`.
- A render log does not prove a DOM mutation or browser paint.

</details>

### E2 — Defend a diagnosis

An interviewer says “StrictMode causes duplicate clicks and should be removed.”
Explain your response without notes.

<details>
<summary>Rubric</summary>

- Separate event handlers from component-body calls.
- Explain the development-only root checks and their purpose.
- Describe the extra effect setup/cleanup cycle and matching cleanup.
- Mention the current non-root placement caveat.
- Verify actual click handling and committed work rather than counting logs alone.

</details>
