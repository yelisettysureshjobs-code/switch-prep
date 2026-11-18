# React Reconciliation — Practice

> **Track:** React · **Type:** concept · **Scheduled:** Week 6 · **Generated:** 2026-11-16

## How to Use This File

Use your own study method; this workbook adds no new method or time budget.
Try each item from memory before opening its `<details>`.
React/browser snippets are marked Not run; explain expected behavior, not an observed output.
Log your attempt in your own notes, in your own words.

## Warm-Up

### W1 — Same row, new text

```jsx
// Not run — paste into a React sandbox.
function App({ title }) {
  return <TaskRow title={title} />;
}
```

Explain whether changing `title` alone means the `TaskRow` must lose its local state.

<details>
<summary>Expected behavior and why</summary>

It does not have to lose state. The same component type remains in the same position; a changed prop does not by itself create a new identity. **Not run:** React example; verify in a React sandbox.

</details>

### W2 — One row becomes another type

```jsx
// Not run — paste into a React sandbox.
return isEditing ? <TaskEditor /> : <TaskRow />;
```

What happens to state owned by the replaced child?

<details>
<summary>Expected behavior and why</summary>

The child type at that position changes, so React treats it as a different component and resets the replaced subtree's state. **Not run:** React example; verify in a React sandbox.

</details>

### W3 — A list after a sort

```jsx
// Not run — paste into a React sandbox.
tasks.map((task, index) =>
  <TaskRow key={index} task={task} />
)
```

Name one condition under which this choice can cause a bug.

<details>
<summary>Expected behavior and why</summary>

If items are inserted, removed, or reordered, the same index can now describe a different task. Stateful rows or uncontrolled inputs can appear attached to the wrong task. **Not run:** React example; verify in a React sandbox.

</details>

### W4 — UI calculation and screen change

```jsx
// Not run — paste into a React sandbox.
function Clock({ time }) {
  return <><h1>{time}</h1><input /></>;
}
```

Does calling `Clock` mean React recreates the input DOM node?

<details>
<summary>Expected behavior and why</summary>

No. Rendering calculates the next UI; commit applies necessary DOM changes. If the input stays in the same place in the output, React need not replace it. **Not run:** React example; verify in a React sandbox.

</details>

## Spot It

### S1 — The checkmark moved

After sorting a list of stateful task rows, the text order is correct but a checkmark appears beside a different task. Identify the likely issue and where you would inspect first.

<details>
<summary>Diagnosis</summary>

Inspect the mapped child keys. Index keys can identify slots rather than tasks, so state can be associated with the wrong item after sorting. Use a stable data ID among those siblings.

</details>

### S2 — The input vanished

A row has a text input. After each parent render, the cursor jumps and the input resets. The row's `key` is `Math.random()`. Which idea explains this?

<details>
<summary>Diagnosis</summary>

The key changes on every render, so React cannot match the new child to the old one; it may recreate the row and its DOM, losing input state. Keep a stable key for the item's lifetime.

</details>

### S3 — “I used memo”

A candidate says, “The wrong checkbox moves after sorting, so I wrapped the row in `React.memo`.” Is that addressing the cause?

<details>
<summary>Diagnosis</summary>

No. Memoization concerns skipping some renders; the bug is incorrect child identity during matching. Fix the list key first. The scheduled Week 9 React performance topic is related but distinct.

</details>

### S4 — Two different questions

A component function ran again after a state update, but the browser shows no visible change. Is that impossible? Name the concepts involved.

<details>
<summary>Diagnosis</summary>

It is possible. Rendering calls components to calculate UI; reconciliation compares results, and commit applies necessary DOM changes. A render does not guarantee a DOM mutation.

</details>

## Build It

### B1 — Nested comments from data

*Scheduled: Week 7 · “MC: nested comments (recursive render)” · Mode: from memory*

**Task.** In your React sandbox, render a nested comment tree from an array. Give each comment row a stable ID-based key among its siblings. Add a local reply draft to each row, then reorder two sibling comments and explain which draft should remain with which comment.

<details>
<summary>Hint 1 — where to look</summary>

Which value stays the same when a comment moves to a different position?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

The key must describe the comment, not its current slot in the array.

</details>

<details>
<summary>Solution</summary>

**Approach.** Render each sibling collection recursively and key each row by the comment's stable ID. A reply draft should stay with its comment after a reorder. The behavior contract is explained in [deep-dive.md](deep-dive.md), Level 2 and Level 3.

```jsx
// Not run — paste into a React sandbox with the documented comment shape.
import { useState } from "react";

function CommentList({ comments }) {
  return (
    <ul>
      {comments.map(comment => (
        <CommentRow key={comment.id} comment={comment} />
      ))}
    </ul>
  );
}

function CommentRow({ comment }) {
  const [draft, setDraft] = useState("");

  return (
    <li>
      <p>{comment.text}</p>
      <textarea
        aria-label={`Reply to ${comment.author}`}
        value={draft}
        onChange={event => setDraft(event.target.value)}
      />
      <CommentList comments={comment.replies} />
    </li>
  );
}
```

**Not run:** React/DOM component. Paste into a React sandbox with comment data whose items have stable `id`, `text`, `author`, and `replies` fields.

**Edge cases handled.** Reordering sibling comments keeps the same IDs; each recursive list matches only its own siblings. Empty `replies` renders an empty list.

**Uses ideas:** #5, #6, #7, #8

</details>

### B2 — React performance after the identity check

*Scheduled: Week 9 · “React: perf — memo, useMemo/useCallback, lazy, Suspense, Profiler” · Mode: explain from memory*

**Task.** Given a product grid whose rows show the wrong local selection after sorting, write a short diagnosis before proposing any memoization. Then name one separate performance question that profiling or memoization could address.

<details>
<summary>Hint 1 — where to look</summary>

Does the symptom say that too much work happened, or that state followed the wrong item?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Resolve which child is which before asking whether a render can be skipped.

</details>

<details>
<summary>Solution</summary>

First inspect whether each product row has a stable key derived from its product ID. A memoization wrapper does not repair an incorrect key. Separately, profiling can investigate whether unchanged rows are doing unnecessary work.

**Not run:** This is a reasoning exercise; no React runtime is installed in the workspace.

**Uses ideas:** #5, #6, #7

</details>

### B3 — Product grid and virtualized list

*Scheduled: Week 10 · “Project: product grid + virtualized list” · Mode: explain from memory*

**Task.** Describe how you would keep a product row's local state associated with the same product as the visible window changes and products are sorted. State what identity the key should represent and what a key cannot guarantee.

<details>
<summary>Hint 1 — where to look</summary>

Separate the product's identity from its current visible slot.

</details>

<details>
<summary>Hint 2 — the key idea</summary>

A key helps match siblings; it does not prevent rendering or guarantee a particular private diff algorithm.

</details>

<details>
<summary>Solution</summary>

Use a stable product ID for the product row among its current siblings. Do not use the row's position in a moving window as the product's identity. Keys help React match items, but they do not prevent renders, guarantee a performance improvement, or persist state for a component removed from the tree.

**Not run:** This is a reasoning exercise; no React runtime is installed in the workspace.

**Uses ideas:** #3, #4, #5, #6

</details>

## Self-Check Questions

### Q1 — A description and a node

What is the difference between a React element and a DOM node?

<details>
<summary>Answer</summary>

A React element is a description of UI; a DOM node is an object in the browser document. React can compare descriptions and then commit necessary DOM changes. The two are related but are not the same object.

</details>

### Q2 — The process name

What question does reconciliation answer, and why is it not just another word for rendering?

<details>
<summary>Answer</summary>

Rendering calls components to calculate the next UI. Reconciliation determines how that result relates to the prior tree and what can be reused or changed. Separating them explains why a component can render without a DOM update.

</details>

### Q3 — Same type, same place

Why can a component keep local state when its props change?

<details>
<summary>Answer</summary>

When the same component type remains at the same tree position, React can treat it as the same component identity. Props may change without replacing that identity. A different type or removal can reset the state.

</details>

### Q4 — What does the key identify?

Where must a key be unique, and does the child receive it as a prop?

<details>
<summary>Answer</summary>

It must be unique among siblings in the collection being rendered, not globally across the application. React uses `key` as a matching hint; it is not passed as `props.key`. Pass the ID separately if the component needs it.

</details>

### Q5 — Stable IDs

Why is a stable data ID usually better than an array index for a list that can change?

<details>
<summary>Answer</summary>

An index changes meaning when an item is inserted, removed, or moved. A stable data ID continues to identify the same logical item, helping React match it to the previous child and keep its state with the right row.

</details>

### Q6 — Duplicate or changing keys

What two different problems can duplicate sibling keys and newly generated keys cause?

<details>
<summary>Answer</summary>

Duplicate keys make sibling matching ambiguous. A key that changes every render prevents a child from matching its previous identity and can lead to remounting and lost local state or input.

</details>

### Q7 — Render without visible change

Why can a function component run while the DOM remains unchanged?

<details>
<summary>Answer</summary>

The component call calculates the next UI. React then compares it with the prior result and commits only necessary DOM changes; if the output is equivalent in the relevant parts, there may be no visible mutation.

</details>

### Q8 — Resetting on purpose

What is one deliberate way to reset a component's state when switching between two records?

<details>
<summary>Answer</summary>

Use a key that changes with the record identity, or render a different component type, when a reset is intended. Changing identity also discards the old component state, so do not do this accidentally.

</details>

### Q9 — Keys versus memoization

Why is “add `React.memo`” not a complete response to a stateful row reorder bug?

<details>
<summary>Answer</summary>

The bug is that the wrong child identity is being matched to a position. Memoization may skip some rendering work, but it does not tell React which logical item a row represents. Fix identity with stable keys first.

</details>

## Explain It Back

### E1 — The two-minute explanation

Explain reconciliation to a new teammate, starting with the cubby story and using the two-task reorder.

<details>
<summary>Rubric</summary>

- Elements describe UI; they are not DOM nodes.
- Reconciliation relates a new tree to the previous tree.
- Component type and tree position help determine identity and state preservation.
- Stable sibling keys identify logical items when they move.
- Index keys can attach state to the wrong item after a reorder.
- Rendering and committing are distinct.

</details>

### E2 — Defend the key choice

An interviewer asks why you used `key={product.id}` rather than the array index. Answer out loud.

<details>
<summary>Rubric</summary>

- The product ID remains stable when order changes.
- The key lets React match sibling children across list updates.
- It helps preserve the row's state with the same product.
- An index names a current position, not a logical product.
- Keys are sibling-scoped and are not passed as ordinary props.

</details>
