# React Render, Commit, Batching and StrictMode — Brief

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Node v22.14.0, React and React DOM 19.2.0, jsdom 26.1.0 · **Generated:** 2026-11-23

## Explain It Like I'm 5

You have a number card on a board. Before changing it, you work out a new card
on paper. You can erase a draft and try again without touching the board. When
you like the card, you put only the needed change on the board. A helper may ask
you to try the draft again to see if you made a mistake.

In real terms: React calculates a render, commits selected changes, groups
updates where possible, and uses StrictMode to check development behavior.

## What It Is & Where It Shows Up

React's render and commit phases separate calculating the next interface from
applying selected changes; batching groups compatible updates, and StrictMode
adds development-only checks.

The distinction explains why a setter does not change the current handler's
value, why a render log is not proof of a DOM change, and why development logs
may repeat. It appears in counters, effects and expensive lists. Interviewers
often ask why repeated setters add only once or why a component logs twice.

## Glossary

| Term | In plain words | Precise definition |
|---|---|---|
| render | Work out the next picture. | React calls components to calculate an interface description. |
| commit | Put the chosen changes in place. | React applies the selected work to the host environment, including needed DOM changes. |
| state snapshot | A value captured for one turn of work. | The state value given to one render and retained by functions created in it. |
| update queue | A list of requested changes. | Ordered state updates React processes to determine a later state. |
| updater function | A change based on what came before. | A function that calculates the next state from the preceding queued state. |
| batching | Collect changes before doing work. | React groups compatible updates for processing rather than necessarily rendering after each setter. |
| pure render | Working without changing things outside the work. | For the same inputs, a component returns the same description without observable side effects. |
| layout effect | Work after changes but before the picture is shown. | `useLayoutEffect` setup runs after DOM updates and before browser repaint. |
| passive effect | Work for keeping an outside thing in step. | `useEffect` setup runs after commit; its ordering relative to paint is not unconditional. |
| StrictMode | An extra practice check. | A React boundary enabling additional development-only checks within its tree. |
| concurrent render | Work that can pause or be dropped. | A render using React's concurrent capabilities that may be interrupted or abandoned before commit. |
| reconciliation | Match old and new parts. | React's process for determining how tree parts correspond across updates. |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
|---|---|---|---|---|---|
| 1 | Rendering | basic | Calling components calculates a description. | [Deep Dive](deep-dive.md), Level 1 | W4, Q1 |
| 2 | Committing | basic | Apply selected changes; a DOM mutation is not guaranteed. | [Deep Dive](deep-dive.md), Level 1 | W4, Q1 |
| 3 | State snapshots | basic | A handler retains the value from its render. | [Deep Dive](deep-dive.md), Level 2 | W1, Q2 |
| 4 | Update queues | intermediate | Replacements and updater functions compose in order. | [Deep Dive](deep-dive.md), Level 2 | W2, W3, Q3 |
| 5 | Batching | intermediate | Compatible updates can be grouped, not all updates everywhere. | [Deep Dive](deep-dive.md), Level 2 | W1, Q4 |
| 6 | Render purity | intermediate | Repeated or discarded render work must not leak side effects. | [Deep Dive](deep-dive.md), Level 2 | Q5, S5 |
| 7 | Effects and the commit | intermediate | Effect timing differs from rendering and browser paint. | [Deep Dive](deep-dive.md), Level 3 | S3, Q6, Q7 |
| 8 | StrictMode checks | intermediate | Extra development checks depend on boundary and version. | [Deep Dive](deep-dive.md), Level 3 | W4, Q8 |
| 9 | Concurrent rendering | advanced | Work may be paused or abandoned before commit. | [Deep Dive](deep-dive.md), Level 3 | S5, Q9 |
| 10 | Observation and cost | intermediate | Calls, commits, DOM changes and paint are distinct measurements. | [Deep Dive](deep-dive.md), Level 3 | S1, Q10 |

## Know This Cold

1. Render calculates; commit applies selected changes; browser paint is separate.
2. A handler retains its render's state snapshot.
3. Process queued replacements and updater functions in order.
4. Batching groups compatible work, not necessarily every update in a turn.
5. Render must be pure because work can be repeated or abandoned.
6. StrictMode's extra checks are development-only; effects require proper cleanup.
7. An effect is not a render log; `useEffect` is not guaranteed after paint.

The complete example is copied from [Deep Dive](deep-dive.md), Why It Exists.
Its `act` calls are test helpers; jsdom does not observe browser paint.

```js
const { JSDOM } = require("jsdom");
const dom = new JSDOM("<div id='root'></div>");
global.window = dom.window;
global.document = dom.window.document;
global.IS_REACT_ACT_ENVIRONMENT = true;
const { act, createElement, useLayoutEffect, useState } = require("react");
const { createRoot } = require("react-dom/client");
const root = createRoot(document.getElementById("root"));

function Counter() {
  const [count, setCount] = useState(0);
  console.log("render:", count);
  useLayoutEffect(() => {
    console.log("commit:", document.querySelector("button").textContent);
  });
  return createElement("button", {
    onClick: () => {
      setCount(count + 1);
      setCount(n => n + 1);
      console.log("handler:", count);
    }
  }, String(count));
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

```text
render: 0
commit: 0
handler: 0
render: 2
commit: 2
DOM: 2
```

## Costs & Limits

| What it costs | When it bites |
|---|---|
| Extra component calls | W4 observed two in this development mount; that is not a production measurement. |
| Synchronous work | Repeated `flushSync` calls can force separate synchronous updates and hurt responsiveness. |
| Delayed paint | A long layout effect blocks browser repaint. |
| Unreleased subscriptions | An effect without matching cleanup can leak when it remounts. |

React 18's wider automatic batching requires a modern root. Effects do not run
during server rendering; jsdom cannot verify real browser paint.

## Connections

- **Prerequisites:** see your own closures and event-loop notes; React function
  components, state and hooks (no notes yet; short primer in the Deep Dive).
- **Confusables:** reconciliation matches tree parts; render/commit describes
  calculation and application. Effects synchronize outside render; render
  calculates the interface. JavaScript strict mode is a language context;
  React StrictMode is a development-check boundary.
- **Unlocks:** virtualized list (Week 6); useEffect timing/cleanup and useRef
  (Week 7); memo, useMemo/useCallback and Profiler (Week 9).

## Mastery Checklist

- [ ] You can distinguish render, commit and paint without notes.
- [ ] You can trace mixed queued updates and a handler's snapshot without notes.
- [ ] You can explain batching boundaries and separate clicks without notes.
- [ ] You can identify a render-side effect and explain the risk without notes.
- [ ] You can explain StrictMode and the root-placement caveat without notes.
- [ ] You can distinguish effect timing from paint and diagnose logs without notes.
- [ ] You can explain it to someone else in two minutes, starting from the analogy, without notes.

## 2-Minute Revision

- Card draft = render; chosen changes on the board = commit; paint is separate.
- A click sees its render's snapshot: `0`; its queued `1`, then `+1`, yields `2`.
- Repeated replacement from the same snapshot is not repeated addition.
- Batching groups compatible updates, not necessarily an entire event-loop turn.
- Render must be pure; work may be repeated or abandoned.
- Root StrictMode checks run in development, not as production click duplication.
- `useEffect` is after commit, not necessarily after paint.
- Render logs are not counts of DOM mutations, commits or paints.
