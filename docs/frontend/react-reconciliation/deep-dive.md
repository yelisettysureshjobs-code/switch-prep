# React Reconciliation — Deep Dive

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Runtime:** Node v22.14.0 · **Generated:** 2026-11-16

## Why It Exists

Imagine two draft tasks in a list. Each row has a checkbox whose state belongs to that row. After sorting, the names are in the right order but a checkmark appears on the wrong task. The data changed correctly; the UI reused the old row state by position.

This is the problem reconciliation helps React solve: decide what in the rendered tree can be kept and what must change. The JSX alone does not say which repeated row is the same logical item after a reorder.

The official React docs describe state as associated with a component's place in the UI tree and explain that keys help match list items as they move, are inserted, or are deleted. Sources consulted: [Preserving and Resetting State](https://react.dev/learn/preserving-and-resetting-state) and [Rendering Lists](https://react.dev/learn/rendering-lists).

## Level 1 — Intuition

The brief's cubby-label story is our analogy. Imagine the teacher rearranges two children's cubbies. A name label lets the teacher keep each child's things with that child; relying on “first cubby” and “second cubby” can swap them.

For our two task rows, `A` and `B`, the checked state should follow the task when their order changes. A stable key is a label for matching siblings; it does not draw the rows or store their check state.

```jsx
// Not run — paste into a React sandbox.
tasks.map(task => <TaskRow key={task.id} task={task} />)
```

**Recap:** The same-looking row may represent a different task after a reorder.  
Stable identity helps React keep each task's state with the right row.

**Check yourself (C1):** What could go wrong if the row is identified only as “the first one”?

<details>
<summary>Answer</summary>

Its state can stay at the first position and become attached to a different task after the list changes. A stable key identifies the task among its siblings.

</details>

## Level 2 — How It Actually Works

*(Idea 1)* Start with the visible result: a component returns a description of UI. React elements are those descriptions; they are not the DOM nodes themselves. A tree of these descriptions is what React can compare between renders. See your own React/component notes if you have them; this primer is only the distinction needed here.

*(Idea 2)* When a render produces a new description, **reconciliation** is React deciding how that new tree relates to the previous one. If the result is unchanged, rendering need not mean changing the DOM. React's [Render and Commit](https://react.dev/learn/render-and-commit) page separates calling components to calculate UI from applying changes to the DOM.

Use the running example: two task rows, `A` and `B`; task `A` is checked and task `B` is not. Then the user sorts the rows into `B`, `A`.

*(Idea 3)* The tree position and element type matter when React decides whether a component can continue as the same component. If a `TaskRow` remains at the same position with the same type, React can preserve its identity; replacing it with a different type or removing it resets that component's state. Changing ordinary props, such as a title, does not by itself mean it is a new component.

*(Idea 4)* State is associated with that identity in the rendered tree. It does not automatically travel with a JavaScript task object. With unkeyed rows, the first row can be reused for the new first task, so old first-row state can appear beside task `B`.

*(Idea 5)* A **key** is a label React uses to match children in one sibling collection across renders. It is not a regular prop and is not passed to `TaskRow`; pass `task.id` separately if the component also needs that value. Keys need only be unique among siblings, not across the whole application.

*(Idea 6)* Give each row its stable data ID. When the same tasks move, React can match `A` with `A` and `B` with `B`, so the checked state remains associated with the same logical task.

The following short Node program is a matching model, **not React's renderer**. It contrasts positional matching with looking up the same stable ID. It was run under Node v22.14.0.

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

The first line models state staying at each slot; the second models it following the ID. React's documented behavior is that a well-chosen key helps it match list items when their order changes. This hand-written model does not execute React and does not specify React's internal algorithm.

**Recap:** React compares descriptions to determine what can be reused.  
For changing sibling lists, stable keys help keep component identity with an item.

**Check yourself (C2):** If a task's text changes but its `id` stays the same, should its row's state necessarily reset?

<details>
<summary>Answer</summary>

No. The same row type with the same stable key can remain the same component while its props change. A different key or component type can instead cause state to reset.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
|---|---|---:|
| A cubby label | A key on a child in a sibling collection | 5 |
| The child whose things are in the cubby | A component identity whose state React associates with a tree position | 3, 4 |
| Moving labeled cubbies | Reordering children while matching stable keys | 6 |
| The teacher deciding what to move | Reconciliation | 2 |

**Where the analogy breaks:**
- React's matching uses element types, tree structure, and keys; it is not a person reading a label.
- A key is local to siblings, not a global ID that guarantees identity everywhere.
- React can preserve state only while the matching component remains in the rendered tree. Removing it destroys that state.

## Level 3 — The Formal Picture

*(Idea 7)* An array index is a description of a position, not an item's durable identity. If the list is reordered, index keys can cause the component at a position to be reused for a different item. This is especially visible when each row has local state or an uncontrolled input. Use an item's stable ID when the data has one. If the array is truly static and never reordered, inserted into, or deleted from, positional identity may not create that particular mismatch; stable IDs are still clearer.

*(Idea 8)* Keys should be unique among siblings and should not change between renders. Duplicate sibling keys make matching ambiguous; generating a new key each render makes the previous child fail to match and can remount it, losing local state and DOM input. React's list-rendering guidance explicitly warns against generating keys on the fly. A `key` is a React hint, not a prop available as `props.key`.

*(Idea 9)* **Rendering** means React calls components to calculate what the UI should be. **Committing** is the step where React applies necessary changes to the DOM. A component can render even when React ultimately makes no DOM change. Do not equate “render happened” with “every DOM node was recreated.” The official [Render and Commit](https://react.dev/learn/render-and-commit) guide describes these as separate steps.

There is an important boundary: React's public learning docs describe the matching behavior developers should rely on, not a permanent promise about the reconciler's private data structures or a universal minimal-edit algorithm. This lesson therefore does not claim a particular Big-O bound or exact DOM operation sequence.

**Recap:** Indexes identify slots; stable keys identify data items among siblings.  
Render calculates; commit applies DOM changes when needed.

**Check yourself (C3):** Why can a stable key fix a stateful row reorder bug, while `React.memo` is not the fix?

<details>
<summary>Answer</summary>

A key helps React match the same logical child across renders, preserving the correct identity when its position changes. `React.memo` is a performance optimization about whether a component render can be skipped; it does not supply the missing item identity.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
|---|---|---|
| Browser React app | React commits necessary changes to the browser DOM after rendering. | React's Render and Commit guide; no version boundary asserted |
| Node.js | Node can run the pure JavaScript matching model above, but this workspace has no React package or browser DOM, so React behavior was not executed here. | Node v22.14.0; React examples below are not run |
| React key behavior | This document relies on the current official React learning docs for state position and list keys, not private reconciler implementation details. | Docs consulted 2026-11-16 |

## Compared With What You Know

No React experience or notes were reported at intake. These are brief distinctions, not full lessons.

| Aspect | Rendering | Reconciliation |
|---|---|---|
| The question | What UI does calling the component produce? | How does the new result relate to the previous tree? |
| Observable clue | A component function may be called. | Existing child identity may be retained or reset. |
| Tell them apart | A render can happen without a DOM change. | Reconciliation determines reuse/updates; it is not a synonym for calling the component. |

| Aspect | A `key` | A prop |
|---|---|---|
| The question | Which sibling is this across renders? | What data does the component receive? |
| Observable clue | React uses it for matching; the component does not receive it as `props.key`. | The component reads it from its props. |
| Tell them apart | Put `key={task.id}` on the mapped child. | Pass `taskId={task.id}` separately if the component needs the ID. |

| Aspect | Reconciliation identity | Memoization |
|---|---|---|
| The question | Which existing child corresponds to this one? | Can a render be skipped when inputs are unchanged? |
| Observable clue | A reorder moves state with the correct keyed item. | A performance optimization may skip some component work. |
| Tell them apart | Keys fix identity matching in sibling lists. | Memoization is not a substitute for stable identity. |

| Aspect | Array position | Item identity |
|---|---|---|
| The question | What is currently first or second? | Which task is this regardless of order? |
| Observable clue | Sorting changes the index. | A stable task ID stays the same when sorted. |
| Tell them apart | Index keys represent position. | A stable data key represents the logical item among siblings. |

## Where It's Used

- **A filtered or sorted task list — Illustrative.** Map each task to a row with `key={task.id}` so its local state follows the task when sibling order or membership changes.
- **A comment thread — Illustrative.** Use a stable comment ID for each sibling comment; nested lists need their own stable sibling keys.
- **A form that switches between two different component types — Documented.** React's state guide shows that rendering a different component at the same position resets the previous component's state. See [Preserving and Resetting State](https://react.dev/learn/preserving-and-resetting-state).
- **A list with uncontrolled inputs — Illustrative.** Reordering rows with index keys can associate the existing input DOM/state with the wrong data item; stable keys communicate the intended match.
- **The learner's own code — No example surfaced.** No code was pasted at intake.

## Misconceptions & Traps

**“React moves state with my JavaScript object automatically.”**  
*Why it seems right* — The rendered row receives that object as a prop.  
*Why it is wrong* — State belongs to component identity in the rendered tree; the object is not automatically an identity instruction. With positional matching, the model above prints `B:true` after reordering even though `B` was unchecked.  
*The correct model* — Use a stable sibling key derived from the data item's ID when the item can move. React behavior is documented in [Rendering Lists](https://react.dev/learn/rendering-lists).

**“The array index is a stable key because it is a number.”**  
*Why it seems right* — The number is unique in the current array.  
*Why it is wrong* — Its meaning changes when items are inserted, removed, or reordered.  
*The correct model* — Uniqueness for the current snapshot is not the same as stable identity across snapshots.

**“A key is passed into the component as a normal prop.”**  
*Why it seems right* — It is written next to other JSX attributes.  
*Why it is wrong* — React consumes `key` as a matching hint; it is not available as `props.key`.  
*The correct model* — Pass the same ID again as a normal prop if the component itself needs it.

**“A new key each render forces a helpful refresh.”**  
*Why it seems right* — A fresh key guarantees React sees a difference.  
*Why it is wrong* — It prevents matching the old child and can recreate its component and DOM, losing local state or input.  
*The correct model* — Keep the key stable for the logical item's lifetime; change it deliberately only when a reset is intended.

**“If a component rendered, React changed its DOM.”**  
*Why it seems right* — The UI is being recalculated.  
*Why it is wrong* — The official Render and Commit guide distinguishes calling components from applying DOM updates; unchanged output need not cause a DOM change.  
*The correct model* — Rendering calculates; committing applies necessary changes.

**“Keys make lists faster.”**  
*Why it seems right* — Keys help React match items efficiently.  
*Why it is wrong* — The primary promise taught here is correct matching, not a guarantee of faster rendering. A new key every render may cause extra work.  
*The correct model* — First choose keys for stable identity and correctness; evaluate performance separately.

## Limits & Trade-offs

- Reconciliation still has work to do when a list or subtree changes; keys do not eliminate rendering.
- A key only identifies among siblings. Reusing the same key in a different sibling collection does not create one global component identity.
- Removing a component from the rendered tree discards its state; adding it back starts it again.
- React's public behavior guides do not promise a specific internal diff implementation or exact edit count. Avoid defending a private algorithm as a stable API contract.
- `React.memo` and related performance work are scheduled separately for Week 9; they should not be used to paper over incorrect keys.

The practical choice is simple: use stable IDs for changeable collections, and use component type and tree position to reason about state resets. Treat implementation-level details as an implementation detail unless a version-specific source says otherwise.

## Interview Notes

The question often opens as “Why do list items need keys?” Start with the visible failure: a stateful row can display another item's state after a reorder. Then explain that a key helps React match a child among siblings, and distinguish stable item identity from array position.

Likely follow-ups:
- **What if I use the index?** It may work for a fixed list, but insertions, deletions, and reorders can associate state with the wrong item.
- **Can the child read `key`?** No; pass the ID separately as an ordinary prop.
- **Does every render update the DOM?** No; rendering and committing are distinct.
- **How is this different from memoization?** Matching identity versus skipping work are different concerns.

For the full explanation, use the same two-task example and cubby analogy from [brief.md](brief.md). The scheduled slot is Week 6; the next direct practice context is Week 7's MC: nested comments (recursive render) and Week 9's React: perf — memo, useMemo/useCallback, lazy, Suspense, Profiler.
