# React Render, Commit, Batching and StrictMode — Deep Dive

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Node v22.14.0, React and React DOM 19.2.0, jsdom 26.1.0 · **Generated:** 2026-11-23

## Why It Exists

A counter begins at `0`. One click requests a replacement and then an increment;
the handler still reads `0`, yet the button ends at `2`. A console message from
calling the component does not itself tell you when the button changed.

Run this complete example with the versions in the metadata and the development
build of React. It uses a simulated DOM, not a browser: it does not observe paint.
`act` is a test helper that flushes the updates before the test reads the DOM;
it is not how production code should force batching.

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

Observed in three runs, without `StrictMode`:

```text
render: 0
commit: 0
handler: 0
render: 2
commit: 2
DOM: 2
```

The names in the log are labels, not built-in React events. In this example the
layout-effect callback reads the already-updated DOM; it is not a universal counter
for every commit. See [Brief](brief.md), Glossary, for terms used below.

**Prerequisite primer** (requested; at most eight lines):

- A function component returns a description of its part of the interface.
- JSX is a syntax for creating that description; it is not the browser DOM itself.
- `useState` gives the component a value and a setter that requests an update.
- A hook is a React function such as `useState`; call it at the component's top level.
- The browser DOM is the document tree that React DOM can update.

Prerequisites: see your own closure and event-loop notes. Method: use your
concept-study method; the exercises are in [Practice](practice.md).

## Level 1 — Intuition

Remember the card story in [Brief](brief.md), Explain It Like I'm 5.
Our counter is the number on the card.

*(Idea 1)* First someone works out what the card should say. That work can happen
without changing the card on the board.

*(Idea 2)* Only when the chosen card is put on the board does the board change.
Even then, if it already says the same thing, there may be nothing to change.

```text
request change -> work out card -> put chosen changes on board -> screen may paint
                    render                  commit                 browser
```

If working out a card changed the board immediately, work that gets discarded
could leave the user seeing an unfinished result.

**Recap:** Work out the next picture first; apply selected changes afterwards.
Calling the component is not proof that the screen changed.

**Check yourself (C1):** Can the component be called without changing the DOM?

<details>
<summary>Answer</summary>

Yes. The resulting description can match the current DOM, or work can be
abandoned before commit. Rendering and DOM mutation are different observations.

</details>

## Level 2 — How It Actually Works

*(Idea 3)* The handler in the example was made when `count` was `0`. That render's
**state snapshot** remains `0` inside that handler even after the setter is called.
A later render receives a later value and creates a new handler. This is why the
handler log is not a read of the newly committed button.

*(Idea 4)* React processes the **update queue** in order. A value says “replace”;
an **updater function** says “compute from the preceding queued result.”

The output above was observed. This trace explains it; the queue column is a
reasoned model, not an instrumented view into React:

```text
Step  Action                      Queue/result       Observed       Why
1     Initial component call      count = 0          render: 0      Initial render
2     Apply initial button        DOM = 0            commit: 0      Layout effect
3     Click: replace with 1       [1]                -              Snapshot is 0
4     Queue increment             [1, n => n + 1]   -              Updater is queued
5     Handler logs                unchanged local 0  handler: 0     Same snapshot
6     Process 1, then increment   0 -> 1 -> 2       render: 2      Ordered updates
7     Apply chosen button text    DOM = 2            commit: 2     Effect reads DOM
8     Test reads button           DOM = 2            DOM: 2        act has flushed
```

This is the simple same-priority case. React can schedule different kinds of
updates separately; do not treat the diagram as a promise about internal queues.

*(Idea 5)* **Batching** lets React group updates into work rather than applying a
new screen after each setter. In this example both setters occur in one click.
The [React 18 upgrade guide](https://react.dev/blog/2022/03/08/react-18-upgrade-guide)
documents broader automatic batching with `createRoot`, including timers,
promises and native handlers. This does not mean every update in an entire
event-loop turn must share one commit: priorities, `flushSync`, and later
interactions matter. React handles separate intentional clicks separately.

*(Idea 6)* A render must be **pure**: given the same inputs it must return the
same description without changing pre-existing objects or causing observable
side effects. React can repeat or discard this calculation. Making a request or
mutating a shared array in the component body can therefore do extra work or
leak work from a result that is never shown. Use an event handler for an action
caused by that event, and an effect when synchronization with an external system
is actually needed.

**Recap:** The handler reads its own snapshot; queued replacements and functions
compose in order. Batching saves work, but does not make render-side effects safe.

**Check yourself (C2):** If the queue is “replace with `1`, then add `1`,” what is
the result, and what does the current handler read?

<details>
<summary>Answer</summary>

The result is `2`; the handler created with `count` equal to `0` still reads `0`.
The updater receives the preceding queued result rather than the handler's snapshot.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
|---|---|---|
| Work out the card | Call a component to calculate a description | 1 |
| Put the chosen card on the board | Commit needed host changes | 2 |
| A copy of the old card | A render's state snapshot | 3 |
| Instructions to replace, then add | Ordered state update queue | 4 |
| Collect requests before working | Batch compatible updates | 5 |
| Discard an unfinished draft | Abandon an interruptible render | 6, 9 |

Where the analogy breaks:

- React can calculate a whole tree and apply only its differences, not replace a
  single physical card.
- A commit may have no DOM mutation, and the browser may paint later.
- Some work can be interrupted; the story does not model priorities or timing.
- The development checks described below have no exact card-story equivalent.

## Level 3 — The Formal Picture

*(Idea 7)* The counter's `useLayoutEffect` is a **layout effect**: its setup runs
after the DOM is updated and before browser repaint. A **passive effect**
(`useEffect`) synchronizes with an external system after commit; React generally
lets the browser paint first for non-interaction updates, but may run it before
paint for interaction-driven updates. Do not equate `useEffect` with “always
after paint.” Effects run only on the client. A changed dependency causes the
old cleanup to run before the new setup; the complete lifecycle is Week 7.
Layout effects block paint, so prefer passive effects when no before-paint
measurement is needed. See the [useEffect](https://react.dev/reference/react/useEffect)
and [useLayoutEffect](https://react.dev/reference/react/useLayoutEffect) references.

*(Idea 8)* **StrictMode** adds development-only checks within its wrapped tree.
It calls functions expected to be pure extra times, including component bodies
and state updater functions; it does not double-call event handlers as a
StrictMode purity check. At a root StrictMode boundary, React also tests effect
cleanup by an extra setup → cleanup → setup cycle on initial mount. Current
React docs describe an extra callback-ref check too. With a non-root boundary,
current React docs say the extra initial effect cycle is not enabled, because
double-firing only child effects without parent effects would be impossible in
production. Do not generalize that placement rule to every historical release;
check the version in use.

The observed root-boundary sequence and complete test are in [Practice](practice.md),
W4. The extra setup is not evidence that a click fired twice. Proper cleanup
undoes the setup; suppressing the second setup with a flag can hide a leak.
See [StrictMode](https://react.dev/reference/react/StrictMode).

*(Idea 9)* With a **concurrent render**, React can pause, resume, or abandon
rendering before commit. React 18 introduced the concurrent renderer; its
behavior is enabled by concurrent features such as transitions, not simply by
wrapping a tree in StrictMode. React waits until the selected work is ready
before applying its DOM changes. Interruptibility is not a promise that every
render yields, runs in another thread, or will be abandoned.
See [React 18](https://react.dev/blog/2022/03/29/react-v18).

*(Idea 10)* A render-body log counts observed calls in that run, not DOM
mutations, commits, paints, or user actions. In our example the layout effect
shows the button's text after React has applied it, while the final read shows
the test's DOM value. To investigate real cost, measure committed work with
React DevTools or [Profiler](https://react.dev/reference/react/Profiler), and
measure browser painting separately. Development checks add diagnostic work;
compare production-like measurements before optimizing.

**Recap:** Rendering is repeatable calculation; commit applies selected changes.
Effects, StrictMode checks and browser paint each have distinct boundaries.

**Check yourself (C3):** Why can a passive effect not be used as proof that the
browser has already painted?

<details>
<summary>Answer</summary>

React may run an interaction-driven passive effect before paint. It is after
commit, but its position relative to paint is not an unconditional guarantee.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
|---|---|---|
| React 18 with `createRoot` | Automatic batching covers timers, promises and native handlers too. | React 18+ modern roots |
| React 18 legacy root | Retains React 17-like behavior during migration; do not assume modern-root batching. | React 18 legacy API |
| Development root StrictMode | Extra render-purity and effect-cleanup checks are enabled. | React 18+; observed here on 19.2 |
| StrictMode below root | Current docs exclude the extra initial effect cycle at that boundary; other checks still apply. | Current React documentation |
| Production build | StrictMode's extra development checks do not run. | React StrictMode |
| Server rendering | Effects do not run; there is no client DOM commit in server rendering. | React DOM server |
| jsdom test versus browser | jsdom lets this test inspect DOM text, not actual browser layout or paint. | This Node test versus browser |

## Compared With What You Know

| Aspect | Reconciliation | Render and commit |
|---|---|---|
| Question | How can React match parts of the old and new trees? | When is work calculated and when are changes applied? |
| Relationship | Matching informs what changes are needed. | Rendering prepares work; commit applies selected changes. |

Tell them apart: matching is not the same question as when the DOM is updated.

| Aspect | Effects | Render and commit |
|---|---|---|
| Job | Synchronize with an external system when needed. | Calculate and apply the interface. |
| Timing | Effects are outside render and tied to committed work. | Render may be discarded before commit. |

Tell them apart: a component-body log is not an effect setup.

| Aspect | JavaScript strict mode | React StrictMode |
|---|---|---|
| Scope | JavaScript language execution rules. | Development checks for a React subtree. |
| Signal | A `"use strict"` directive or strict language context. | A `StrictMode` component boundary. |

Tell them apart: a React wrapper is not the JavaScript strict-mode directive.

## Where It's Used

No learner code was supplied at intake; these examples are illustrative, not
claims about their code.

- **Illustrative:** A counter with several updates in one click uses updater
  functions when each update depends on the previous queued value; replacing
  from the same snapshot repeatedly would lose increments.
- **Illustrative:** A virtualized list calculates a visible slice during render;
  it avoids modifying shared data there so retries do not corrupt the list.
- **Illustrative:** A nested-comments component listens to an external source in
  an effect with cleanup, rather than subscribing in its render body.
- **Illustrative:** A developer uses a profiler and DOM inspection to distinguish
  component calls from committed work before attempting a performance fix.

## Misconceptions & Traps

No prior explanation or code was supplied at intake, so none of these are
attributed to the learner.

1. **“Calling the setter changes `count` right now.”** The setter requests an
   update, which feels like assignment. The complete counter run above observed
   `handler: 0` and later `DOM: 2`: the current handler retains its snapshot.
2. **“Two identical replacements add twice.”** It looks like two increments.
   The complete W1 run in [Practice](practice.md) observed `DOM: 1`: both
   replacements use the same `0` snapshot.
3. **“Two updater functions still both see the old value.”** They are passed in
   the same handler, but the complete W2 run observed `DOM: 2`: each updater
   receives the result of the previous queued operation.
4. **“The first queued operation always determines the final value.”** In W3,
   the complete run observed `DOM: 5`: the later replacement overrides the
   increment. The order and kind of each queued operation matter.
5. **“Every render log means the DOM changed.”** The complete W4 run logged
   `render` twice and ended with one button showing `0`. These call counts
   alone cannot prove two DOM mutations or two commits.
6. **“StrictMode fires the click twice in production.”** W4's extra calls were
   observed during development mounting without any click. StrictMode's extra
   checks are development-only and do not double-invoke event handlers as a
   purity check; real duplicate actions must be investigated separately.

## Limits & Trade-offs

| Cost or limit | Concrete condition and response |
|---|---|
| Component calculation | W4 observed two calls instead of one during this development mount; do not treat that as a production measurement. |
| Unnecessary commits | Two separate `flushSync` calls can force separate synchronous work; use it only when an external integration requires an updated DOM immediately. |
| Paint delay | A long layout effect blocks browser repaint; use a passive effect unless before-paint measurement is essential. |
| Leaked external work | An effect that subscribes without cleanup can accumulate subscriptions on remount; return matching cleanup. |
| Incomplete visibility | jsdom does not prove browser paint timing; test a real browser for visible flicker. |

React's split between calculation and commit enables more flexible scheduling;
it is not itself an optimization switch. Measure the actual bottleneck, keep
render pure, and use synchronization escape hatches only when needed.

## Interview Notes

An interviewer may begin with “why did my component log twice?” or “why did
three setters add only one?” A strong answer first separates a component call
from a DOM change, then checks the render's snapshot and update queue.

Follow-ups: distinguish a functional updater from a replacement; explain why
StrictMode is development-only and why cleanup matters; state that passive
effects are not guaranteed after paint; distinguish interruptible work from a
committed update. For a two-year-experience interview, explain the observable
contract and one trade-off rather than guessing scheduler internals.

In under two minutes: start with the card story, map calculation to render and
application to commit, trace `0 -> 1 -> 2`, then explain the development checks
and the fact that a render log is not a commit count.
