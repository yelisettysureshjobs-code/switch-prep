# React Reconciliation — Brief

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Node v22.14.0 · **Generated:** 2026-11-16

## Explain It Like I'm 5

A teacher puts two children's things in cubbies. If the children switch places, name labels help the teacher keep each child's things together. If the teacher only remembers “first cubby” and “second cubby,” the things can get mixed up.

In real terms: React reconciliation uses component type, tree position, and keys to decide what UI can be matched and reused.

## What It Is & Where It Shows Up

React reconciliation is the process of relating a newly rendered UI tree to the previous one so React can preserve matching components and apply necessary changes.

Without stable identity, a reorder can leave a stateful row or input associated with the wrong item. It commonly appears in mapped lists, conditional component branches, and stateful forms. Interviewers often ask why keys matter, why index keys can break lists, or whether every render changes the DOM.

## Glossary

| Term | In plain words | Precise definition |
|---|---|---|
| React element | A plan for a piece of UI | A description produced by JSX or React APIs; it is not itself a DOM node. |
| Reconciliation | Comparing the new UI plan with the previous one | React's process for determining how a newly rendered tree relates to the prior tree. |
| Component identity | Which continuing component a piece of state belongs to | React associates state with a component's place in the rendered tree, using type, position, and keys for matching. |
| State | A value a component remembers between updates | Data React associates with a component identity and preserves while that identity remains. |
| Key | A stable label for a child among its siblings | A special React hint used to match children across renders; it is not passed to the child as a normal prop. |
| Sibling | Children under the same parent | Elements that share the same parent in the rendered tree. |
| Rendering | Calculating what UI a component should return | React calling components to produce the next UI description. |
| Committing | Applying changes to the screen | The stage where React applies necessary changes to the DOM. |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
|---:|---|---|---|---|---|
| 1 | Elements describe UI | basic | React elements describe UI; they are not DOM nodes. | [deep-dive.md](deep-dive.md), Level 2 | Q1, E1 |
| 2 | Reconciliation relates trees | basic | React relates the new rendered tree to the previous tree to decide what can be reused or changed. | [deep-dive.md](deep-dive.md), Level 2 | Q2, S4 |
| 3 | Type and position shape identity | intermediate | A compatible component at the same tree position can continue; a different type can reset its state. | [deep-dive.md](deep-dive.md), Level 2 | W1, W2, Q3 |
| 4 | State follows component identity | intermediate | State is associated with a component in the rendered tree, not automatically with a data object. | [deep-dive.md](deep-dive.md), Level 2 | S1, Q3 |
| 5 | Keys match siblings | intermediate | A key helps React match a child within its sibling collection across renders. | [deep-dive.md](deep-dive.md), Level 2 | S1, Q4, E2 |
| 6 | Stable keys follow moved items | intermediate | A stable data key helps a row retain its identity when its position changes. | [deep-dive.md](deep-dive.md), Level 2 | B1, B3, Q5 |
| 7 | Index means position | intermediate | An index key can match a slot to a different item after list changes. | [deep-dive.md](deep-dive.md), Level 3 | W3, S1, Q5 |
| 8 | Keys must stay unique and stable | intermediate | Duplicate or changing keys can break matching or remount children. | [deep-dive.md](deep-dive.md), Level 3 | S2, Q6 |
| 9 | Render differs from commit | intermediate | Calling components does not mean every DOM node changes. | [deep-dive.md](deep-dive.md), Level 3 | W4, S4, Q7 |

## Know This Cold

**Rules**
1. Elements describe UI; they are not DOM nodes.
2. Reconciliation relates the new rendered tree to the previous one.
3. Component type and tree position help determine whether identity continues.
4. State follows component identity in the rendered tree.
5. Keys match children among siblings; pass the ID separately if the component needs it.
6. Use stable data IDs for lists that can move, change, or be filtered.
7. Rendering calculates UI; committing applies necessary DOM changes.

**Canonical matching model:** this runnable JavaScript illustrates positional versus stable-ID matching. It is not React's renderer.

```js
const before = [
  { id: "A", checked: true },
  { id: "B", checked: false }
];
const after = [before[1], before[0]];
const positional = after.map((item, index) => `${item.id}:${before[index].checked}`);
const keyed = after.map(item => `${item.id}:${before.find(old => old.id === item.id).checked}`);
console.log(`position match: ${positional.join(" | ")}`);
console.log(`stable id match: ${keyed.join(" | ")}`);
```

```text
position match: B:true | A:false
stable id match: B:false | A:true
```

## Costs & Limits

| What it costs | When it bites |
|---|---|
| Reconciliation work | Large or frequently changing trees still need rendering and matching work. |
| State reset | Removing a component, changing its type, or changing its key can reset local state. |
| Wrong identity | Index or unstable keys can associate a row's state or DOM input with a different item. |
| Extra work | A new key every render can prevent reuse and recreate children. |

Keys are sibling-scoped, do not stop rendering, and do not guarantee a particular private diff algorithm or performance improvement. Use memoization for a separately measured performance issue, not as a substitute for correct identity.

## Connections

- **Prerequisites:** React components/elements and props/state — no notes or experience reported; short primer included in [deep-dive.md](deep-dive.md), Level 2. JavaScript arrays and IDs — the snapshot presumes earlier-week material was studied once.
- **Confusables:**
  - Rendering is calling components; reconciliation is matching the new tree to the previous one.
  - A key is a React matching hint; a prop is data the component receives.
  - A key helps identify a child; memoization may skip some work.
  - An index names a current position; an item ID names the same logical item after a reorder.
- **Unlocks:** Week 7 — MC: nested comments (recursive render); Week 9 — React: perf — memo, useMemo/useCallback, lazy, Suspense, Profiler; Week 10 — Project: product grid + virtualized list.

## Mastery Checklist

- [ ] You can explain the difference between a React element and a DOM node without notes.
- [ ] You can trace which state should remain with a row after a reorder.
- [ ] You can choose a stable key and explain its sibling scope.
- [ ] You can explain why an index or changing key can cause a bug.
- [ ] You can distinguish reconciliation from rendering and memoization.
- [ ] You can explain it to someone else in two minutes, starting from the analogy.

## 2-Minute Revision

Elements describe UI; they are not DOM nodes.
Reconciliation relates the new UI tree to the previous tree.
State belongs to component identity in the rendered tree.
Type and position matter; a different type can reset state.
Keys help match children within one sibling collection.
Use stable data IDs when list membership or order can change.
Index keys identify a slot, not a durable item.
Changing keys can remount children; duplicate sibling keys are ambiguous.
Rendering calculates; committing applies necessary DOM changes.
The Node matching model is illustrative, not a React renderer.
