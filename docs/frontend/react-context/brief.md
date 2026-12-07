# React Context — Brief

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, React 19.2.0, jsdom 26.1.0 · **Generated:** 2026-12-07

## Explain It Like I'm 5

A teacher puts a color sign up for the children in a room. A child can look at
the sign without asking every child in between. Another room can have a closer
sign with a different color. When the teacher changes the sign, the children
looking at it can see the new color.

In real terms: React Context lets components read a shared value from the
closest matching provider above them.

## What It Is & Where It Shows Up

React Context is a mechanism for providing a value to descendants without
passing it through each intermediate component.

It helps with shared values such as a theme or locale; it does not itself own
state or implement a remote-data cache. Without understanding its update
behavior, you may misdiagnose renders or make one large value update too broadly.
Interviewers often ask: “What re-renders when the provider value changes?”

## Glossary

| Term | In plain words | Precise definition |
| --- | --- | --- |
| Component | A piece of the screen | A function that describes part of a React UI. |
| Props | Inputs from the parent | Values supplied to a component by its parent. |
| State | A remembered value | Data React maintains for a component across renders. |
| Render | Work out what to show | React calls component functions to calculate the next UI. |
| Commit | Apply the needed changes | The phase in which React applies calculated changes. |
| Hook | A React function for a component | An API such as `useState` or `useContext`, called at the component's top level. |
| Context | A shared channel | An object identifying a value that matching providers and readers can share. |
| Provider | The place offering a value | A component-tree boundary supplying a context value to descendants. |
| Consumer | A component looking at a value | A component that reads and subscribes using `useContext`. |
| Fallback | The value if there is no sign | The static `createContext` default used when no matching provider is above. |
| `Object.is` | A way to check if two values match | JavaScript's same-value comparison, used for Context values. |
| Identity | Whether an object is the same one | For objects, the reference used to distinguish distinct object instances. |
| `memo` | A way to sometimes skip repeated work | React optimization that can skip parent-driven rendering when props are unchanged. |
| `useMemo` | A way to reuse a calculation | React optimization caching a value between renders while dependencies match. |
| Selector | A way to pick one part | A function selecting a slice from a store for a subscription or calculation. |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
| --- | --- | --- | --- | --- | --- |
| 1 | Sharing | basic | Readers avoid intermediate forwarding. | [Deep Dive](deep-dive.md), Why It Exists | S4, B1 |
| 2 | Closest value | basic | Nearest matching provider wins; otherwise use fallback. | [Deep Dive](deep-dive.md), Level 1 | S1, S2, Q2 |
| 3 | Ownership | basic | State owns changes; Context distributes. | [Deep Dive](deep-dive.md), Level 2 | S6, B1, Q1 |
| 4 | Subscription | intermediate | A changed whole value reaches readers using `Object.is`. | [Deep Dive](deep-dive.md), Level 2 | W1, Q3 |
| 5 | Render causes | intermediate | Parent renders and Context changes differ; `memo` cannot block fresh Context. | [Deep Dive](deep-dive.md), Level 2 | Q4, Q6 |
| 6 | Identity | intermediate | A new object can be different even with equal fields. | [Deep Dive](deep-dive.md), Level 3 | W2, W3, W4, Q5 |
| 7 | Narrowing work | intermediate | Split independent values and stabilize only when useful. | [Deep Dive](deep-dive.md), Variants & Environment Differences | Q7, Q8 |
| 8 | Costs | advanced | Broad frequent changes can affect many readers; measure. | [Deep Dive](deep-dive.md), Limits & Trade-offs | S3, Q9, E2 |
| 9 | Choosing tools | intermediate | Match props, state, Context, store or cache to the need. | [Deep Dive](deep-dive.md), Compared With What You Know | S4, S5, S6, Q10 |

## Know This Cold

1. A reader gets the closest matching provider's value, or the fallback if none exists.
2. The state owner changes a value; Context makes it available.
3. React compares the whole provider value using `Object.is`.
4. `memo` does not prevent a consumer receiving changed context.
5. Same-looking new objects have different identity; mutation is not a state update.
6. Split independent subscriptions and profile; parent renders are separate.
7. Prefer props for short paths and a purpose-built store or cache when justified.

The following is identical to [deep-dive.md](deep-dive.md), Level 2. Paste into
`App.jsx` in a React app.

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

Observed DOM snapshots from the React 19.2.0/jsdom test, after mount and one
click on each button; these lines are test-harness output:

```text
initial: Theme: light; Other: 0
switch: Theme: dark; Other: 0
other: Theme: dark; Other: 1
```

## Costs & Limits

| What it costs | When it bites |
| --- | --- |
| Reader work | Illustrative: `10 readers × 5` separately committed changed values = `50` reader-update opportunities, not guaranteed renders. |
| Extra structure | Splitting values adds providers and dependencies; use it when the separation pays for itself. |
| Missing capabilities | Context alone does not fetch, cache, invalidate remote data, or provide field selectors. |

An equal context value does not prevent other render causes. Profiling adds
overhead; regular production builds disable React's profiler by default.

## Connections

- **Prerequisites:** closures — see your own notes; React components, state,
  hooks and render cycle (no notes yet); see the short primer in
  [deep-dive.md](deep-dive.md), Why It Exists.
- **Confusables:** props are explicit parent-to-child inputs; local state owns
  remembered values; a selector store can subscribe to a slice; a server-state
  tool manages remote-data caching and synchronization.
- **Unlocks:** Week 8 kanban board with drag-drop; Week 9 React performance and
  Profiler; Week 11 filters, sort, URL-synced state; Week 12 cart + optimistic
  UI with rollback.

## Mastery Checklist

- [ ] You can choose the nearest provider or fallback without notes.
- [ ] You can explain who owns the value and what changes it without notes.
- [ ] You can predict whole-value identity comparisons without notes.
- [ ] You can distinguish Context updates from other renders without notes.
- [ ] You can make a small scoped provider and consumer without notes.
- [ ] You can describe a measured reason to split a context or use a store without notes.
- [ ] You can explain it to someone else in two minutes, starting from the analogy.

## 2-Minute Revision

- Context distributes; state owns.
- Closest provider wins; no provider means fallback.
- `Object.is` compares the whole supplied value.
- New object identity can update readers; mutation is not a fix.
- `memo` does not block a consumed Context change.
- A render is not necessarily a DOM write.
- Split independent values, measure, then choose the simplest suitable tool.
