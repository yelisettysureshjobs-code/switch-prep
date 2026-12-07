# React Context — Deep Dive

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, React 19.2.0, jsdom 26.1.0 · **Generated:** 2026-12-07

## Why It Exists

*(Idea 1)* A page has a theme choice at the top and a label several components
below it. Without a shared channel, the theme can be passed through every
intermediate component, even when those components do not use it:

```text
App --theme--> Page --theme--> Panel --theme--> Label
                                      intermediates only forward it
```

Context gives descendants a way to read a shared value without this forwarding.
It does not make ordinary props bad: for a short path, explicit props are often
simpler. For the story used throughout, see [brief.md](brief.md), Explain It
Like I'm 5.

**Short prerequisite primer — no notes were confirmed:** A component is a
function that describes part of the UI; props are inputs supplied by its parent.
State is a component's remembered value; its setter requests an update.
Rendering means React calls components to work out the next UI; committing
applies necessary changes. Hooks are React functions such as `useState`; call
them at the top level of a component. For closures, see your own notes.

## Level 1 — Intuition

*(Idea 2)* Imagine the label below has a nearby shared theme, while a different
part of the page has its own theme. The label reads the closest matching shared
value above it, not a value from a sibling or from below. If none exists, it
uses the fallback chosen when the channel was created.

```text
App
  Theme provider: light
    Page
      Label A            reads light
      Theme provider: dark
        Label B          reads dark
```

The closer value changes what `Label B` reads; it does not change `Label A`.

**Recap:** A shared value flows down a component tree.
The nearest matching provider wins; no provider means the fallback.

**Check yourself (C1):** What does `Label B` read if the outer value changes to
`"blue"` while the inner value remains `"dark"`?

<details>
<summary>Answer</summary>

It reads `"dark"`: the closer provider still supplies its value.

</details>

## Level 2 — How It Actually Works

*(Idea 3)* Paste the following entire file into `App.jsx` in a React app. The
channel is created once outside the component. `App` owns the theme in state,
the provider offers it, and the consumer `Label` reads it. Context distributes
the value; it does not independently store or update `theme`.

```jsx
import { createContext, memo, useContext, useState } from "react";

const ThemeContext = createContext("light");

const Label = memo(function Label() {
  const theme = useContext(ThemeContext);
  return <p>Theme: {theme}</p>;
});

export default function App() {
  const [theme, setTheme] = useState("light");
  const [count, setCount] = useState(0);

  return (
    <ThemeContext.Provider value={theme}>
      <button onClick={() => setTheme(theme === "light" ? "dark" : "light")}>
        Switch theme
      </button>
      <button onClick={() => setCount(count + 1)}>Other: {count}</button>
      <Label />
    </ThemeContext.Provider>
  );
}
```

Observed DOM snapshots: React 19.2.0 development build, jsdom, no Strict Mode;
the test mounted `App`, clicked each button once, and read the DOM after each
interaction. These lines are test-harness output, not `console.log` calls in
`App.jsx`:

```text
initial: Theme: light; Other: 0
switch: Theme: dark; Other: 0
other: Theme: dark; Other: 1
```

*(Idea 4)* `useContext` reads **and subscribes** `Label` to that context.
Changing the provider's `value` causes React to compare the old and new values
with `Object.is`. When they differ, readers under that provider receive the new
value. Without this subscription, the memoized label could stay stale.

*(Idea 5)* An update to `App` can also lead to ordinary descendant renders.
That is a different cause from a changed context. `memo` can usually skip a
child when its props are unchanged, but cannot block fresh context for a
component that reads it. In this example `Label` is memoized and has no props;
the changed theme still reaches it. The DOM snapshots do not by themselves
prove how many times a component function ran.

```text
step       value       other  visible label  why
mount      light       0      light          provider supplies current state
switch     dark        0      dark           changed value reaches reader
other      dark        1      dark           unrelated state changes instead
```

This is a trace of committed UI, not a promise about exact render counts. A
render can be repeated or abandoned, and a render need not change the DOM.

**Recap:** State owns the value; the provider distributes it.
Changed context and ordinary parent rendering are separate reasons for work.

**Check yourself (C2):** If `Label` is wrapped in `memo`, can it receive
`"dark"` when the provider changes from `"light"`?

<details>
<summary>Answer</summary>

Yes. `memo` can skip some parent-driven work, but it does not prevent a
component from receiving a changed context it reads.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| A teacher's sign | Provider value | 1, 3 |
| A child looks at the nearest sign | Consumer reads the closest provider | 2 |
| The teacher changes the sign | State update changes the provided value | 3, 4 |
| Children who look notice a new sign | Context readers receive a changed value | 4 |

Where the analogy breaks:

- React compares values with `Object.is`; it does not compare the words
  inside two separate objects.
- A component can render for other reasons, even if its context did not change.
- A render is computation; it is not necessarily a change to the visible DOM.

## Level 3 — The Formal Picture

*(Idea 6)* Suppose `App` supplies an object containing the theme. A fresh object
created on every `App` render has a different identity even if its contents
look unchanged. Because `Object.is` compares object identity, this can cause
context-driven updates on unrelated `App` renders. A stable primitive such as
the example's `"dark"` compares equal to the same primitive.

The comparison is on the **whole provided value**, not on the field that a
consumer happens to read. A consumer that reads only `theme` from one combined
object still subscribes to that whole context; a new object for a cart change
can affect it. Conversely, mutating an existing object and passing the same
reference does not create a changed context value. Mutating React state is not
a reliable update strategy; create a new state value instead.

The fallback passed to `createContext` is static and is used only when there is
no matching provider above the reader. A matching provider with `value={undefined}`
supplies `undefined`; it does not activate the fallback. A provider returned
by the same component is below that component's `useContext` call, not above it.
Provider and reader must use the exact same context object.

**Recap:** `Object.is` compares the whole provider value.
Fallback, provider position and context-object identity decide what is read.

**Check yourself (C3):** A new `{ theme: "dark" }` is passed on every unrelated
render. Why might readers update even though the theme text stayed the same?

<details>
<summary>Answer</summary>

Each object is a different reference, so `Object.is` reports different values.
The subscription is to the whole context value, not just its `theme` field.

</details>

## Variants & Environment Differences

*(Idea 7)* Change the structure before adding caching: keep state close to its
users and separate values that change for unrelated reasons. For example, a
theme context and a cart context let a theme-only reader avoid a **cart
context-driven** update. It can still render because of its parent, props or
its own state. If one context must carry an object, `useMemo` can reuse that
object while all relevant dependencies stay equal; a function inside it must
also be stable when appropriate. Include all reactive dependencies: an omitted
dependency can leave the value stale. `useMemo` and `memo` are optimizations,
not correctness guarantees.

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| Provider spelling | The example's `ThemeContext.Provider` works in both versions. | React 18 and 19 |
| Short provider spelling | `ThemeContext` itself may be rendered as a provider. | React 19+ |
| Development Strict Mode | Extra development checks can call render logic again; do not treat logs as production counts. | React development |
| React Compiler | It can apply memoization automatically; profile before adding manual memoization. | Compiler-enabled apps |

## Compared With What You Know

*(Idea 9)* Pick the tool by who owns a value, how it changes, and what needs to
observe it. No React-specific prior notes or code were supplied at intake.

| Aspect | Props | Context |
| --- | --- | --- |
| Path | Passed explicitly from parent to child | Read by matching descendants |
| Best fit | A short, clear data path | Shared value across distant branches |

Tell them apart: props make a dependency explicit at each boundary; context
removes intermediate forwarding.

| Aspect | Local state | Context |
| --- | --- | --- |
| Job | Remembers a component's changing value | Makes a value available below a provider |
| Relationship | Can own the value | Can distribute that state and its setter |

Tell them apart: the same feature can use both; context alone is not the owner.

| Aspect | Selector-based store | Context |
| --- | --- | --- |
| Subscription | A library may compare a selected slice | `useContext` subscribes to the whole value |
| Cost | Library and selector complexity | Simpler API, potentially broader updates |

Tell them apart: choose a store when measured granular subscription needs justify
it, not merely because the application has shared state.

| Aspect | Server-state tool | Context |
| --- | --- | --- |
| Primary job | Coordinates remote data, caching and synchronization | Distributes a supplied value |
| Missing piece | Still needs a UI state strategy | Does not itself fetch, cache or invalidate |

Tell them apart: a shared remote result does not give Context cache semantics.

## Where It's Used

- **Illustrative:** a theme used by many distant components; choose Context over
  long forwarding paths when its updates are infrequent enough for the tree.
- **Illustrative:** a screen-wide locale or session display value; use a scoped
  provider when several branches need it. Authentication enforcement still
  belongs on the server.
- **Documented:** React's task example uses separate task and dispatch contexts
  with a reducer; see [React: Scaling Up with Reducer and Context](https://react.dev/learn/scaling-up-with-reducer-and-context).
- **Illustrative:** a kanban feature can scope a board provider to its own
  subtree; independent local hover state need not become shared state.

No example from your own code was supplied at intake.

## Misconceptions & Traps

You reported no prior Context model or code, so these are common traps rather
than findings about your code.

1. **“Context is the state.”** The provider looks like a container for data.
   In the running example `useState` owns it; Context distributes it. Without
   an owner or another update source, the value does not change by itself.
2. **“A fallback wins when the provider value is empty.”** A fallback sounds
   like a missing-data default. A provider with `undefined` is still present,
   so readers receive `undefined`; the fallback is for no matching provider.
3. **“Memo stops every Context update.”** It often avoids work from a parent
   render. The observed `light` to `dark` switch reaches memoized `Label`;
   changed context is a separate reason to render.
4. **“Only readers of the changed field update.”** Destructuring looks like a
   selector. The subscription is to the whole context value, so a new combined
   object can affect all its consumers.
5. **“Same contents mean the same value.”** Two printed objects can look
   identical. The identity exercises in [practice.md](practice.md), W2 and W3,
   run `Object.is` and show otherwise.
6. **“Splitting contexts prevents all renders.”** It prevents a consumer from
   subscribing to the other context, not parent-, prop-, or state-driven work.
   Verify the actual tree rather than asserting zero renders.
7. **“A render is always a DOM rewrite.”** React must calculate a next result,
   but it commits only necessary DOM changes. Measure both work and user impact.

## Limits & Trade-offs

*(Idea 8)* Consider an **illustrative**, not measured, tree with 10 readers of
one combined theme-and-cart context. Five separately committed cart changes
each produce a new provider value: `10 × 5 = 50` reader-update opportunities.
This is not 50 guaranteed function calls, DOM writes, or milliseconds. Batching,
the tree, nested providers and React scheduling change what occurs.

If 8 of those readers need only theme, separating the contexts removes those
`8 × 5 = 40` **cart-context-driven** opportunities in the same model; it does
not rule out other render causes. Conversely, splitting adds providers,
dependencies and maintenance cost. Measure representative interactions with
React DevTools Profiler; compare commits and `actualDuration` before and after,
and verify correctness. Profiling adds overhead and is disabled in ordinary
production builds; React provides a special profiling build.

Context is a sound default for genuinely shared, relatively stable values.
For rapidly changing data with many independent readers, first isolate state
and measure; a selector-based store may then be worth its complexity. For
remote data, use a cache designed for fetching and invalidation when needed.

## Interview Notes

A common opening asks how Context avoids prop drilling, then asks what happens
when a provider changes. State the nearest-provider rule, `Object.is` on the
whole value, and the difference between a render and a DOM change. Follow-ups
often probe `memo`, new object identities, split providers, and the difference
between a context and a state owner.

A concise answer: “Context delivers a provider value to matching descendants
without intermediate props. Readers update when that value changes under
`Object.is`; memoization does not block a context update. Keep state near its
users, avoid needless new values, split independent subscriptions, and profile
before choosing a selector store or remote-data cache.”

Primary sources opened for this lesson: [useContext](https://react.dev/reference/react/useContext),
[createContext](https://react.dev/reference/react/createContext),
[memo](https://react.dev/reference/react/memo),
[useMemo](https://react.dev/reference/react/useMemo),
[Render and Commit](https://react.dev/learn/render-and-commit), and
[Profiler](https://react.dev/reference/react/Profiler).
