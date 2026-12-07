# React Context — Practice

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, React 19.2.0, jsdom 26.1.0 · **Generated:** 2026-12-07

## How to Use This File

Use your concept-study method; solve the short items from memory before opening
their answers. Build from a blank file and explain your decisions out loud.
Each answer and hint is collapsed. Log your own results in your own notes.

## Warm-Up

Predict each result before running it. These are JavaScript identity checks,
not independent React render-count tests.

### W1 — Two comparisons

```js
console.log(Object.is("light", "light"));
console.log(Object.is("light", "dark"));
```

<details>
<summary>Output and why</summary>

```text
true
false
```

Equal string values compare equal; different ones do not. This is the
comparison React uses for a provider value (Idea 4).

</details>

### W2 — Two containers

```js
const a = { theme: "light" };
const b = { theme: "light" };
console.log(Object.is(a, b));
console.log(Object.is(a.theme, b.theme));
```

<details>
<summary>Output and why</summary>

```text
false
true
```

The objects are distinct references; their string fields have equal values.
Passing either whole object through Context compares the objects (Idea 6).

</details>

### W3 — A copy

```js
const value = { theme: "light" };
const same = value;
console.log(Object.is(value, same));
console.log(Object.is(value, { ...value }));
```

<details>
<summary>Output and why</summary>

```text
true
false
```

`same` refers to the original object; spreading creates a new object (Idea 6).

</details>

### W4 — A function inside

```js
const flip = () => "dark";
const first = { flip };
const second = { flip };
console.log(Object.is(first.flip, second.flip));
console.log(Object.is(first, second));
```

<details>
<summary>Output and why</summary>

```text
true
false
```

The function reference is shared but the outer objects differ. Stabilizing just
one field does not stabilize the provided object (Ideas 6 and 7).

</details>

## Spot It

Name the likely issue or appropriate tool in one minute. No code is needed.

### S1 — The missing wrapper

A label has no matching provider above it. The channel was created with
`"light"`. What value does it read?

<details>
<summary>Answer</summary>

The static `"light"` fallback, because there is no matching provider above
the reader (Idea 2).

</details>

### S2 — The nearby wrapper

An outer theme provider supplies `"light"`, and an inner provider supplies
`"dark"` around one label. Which value reaches that label?

<details>
<summary>Answer</summary>

`"dark"`: it comes from the nearest matching provider above the label (Idea 2).

</details>

### S3 — A crowded channel

A combined theme-and-cart object changes on every cart action. Theme-only
readers become expensive. What might be happening, and what would you check?

<details>
<summary>Answer</summary>

The whole provided object changed, so its Context readers are eligible for
updates even if they only use theme. Profile the interaction and consider
separating subscriptions; also check ordinary parent-driven renders
(Ideas 6–8).

</details>

### S4 — One step away

A parent passes one label string directly to its immediate child. Is Context
necessarily the simplest choice?

<details>
<summary>Answer</summary>

No. A direct prop is explicit and avoids introducing a provider for a short
path (Ideas 1 and 9).

</details>

### S5 — Remote catalog

A catalog needs request deduplication, stale-data handling, and invalidation
after a server update. Does a Context provider supply these behaviors by itself?

<details>
<summary>Answer</summary>

No. A remote-data cache is designed for those responsibilities; Context may
distribute a value but does not implement that cache (Idea 9).

</details>

### S6 — One control's text

A single search input owns its transient text and no other component needs it.
Where should you start?

<details>
<summary>Answer</summary>

Start with local state. Context distributes values; it does not make an
unshared input easier to own (Ideas 3 and 9).

</details>

## Build It

### B1 — Kanban board with drag-drop

*Scheduled: Week 8 · Mode: from memory*

**Task.** Build a small state slice of the scheduled kanban board with drag-drop:
two lanes, one card, and a Context-backed move operation. Dragging the card to
the other lane moves it; a button must also move it without dragging. Do not
implement persistence or a full multi-card board.

<details>
<summary>Hint 1 — where to look</summary>

Which component must know the current lane, and which descendants need to
request a change?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Keep the lane in a state owner and provide both the current value and an
operation through a board-scoped context.

</details>

<details>
<summary>Solution</summary>

**Approach.** A board provider owns the lane; each lane reads it and can request
a move. The drop handler accepts the known card ID, while the button offers the
same operation without a drag.

Paste this complete file into `App.jsx` in a React app. Verified with React
19.2.0 and jsdom: the button and a simulated drag/drop each move the card.

```jsx
import { createContext, useContext, useState } from "react";

const BoardContext = createContext(null);

function Lane({ name, other }) {
  const { lane, setLane } = useContext(BoardContext);
  return (
    <section
      aria-label={name}
      onDragOver={(event) => event.preventDefault()}
      onDrop={(event) => {
        event.preventDefault();
        if (event.dataTransfer.getData("text/plain") === "task-1") {
          setLane(name);
        }
      }}
    >
      <h2>{name}</h2>
      {lane === name && (
        <div
          draggable
          onDragStart={(event) => event.dataTransfer.setData("text/plain", "task-1")}
        >
          Task 1
          <button onClick={() => setLane(other)}>Move to {other}</button>
        </div>
      )}
    </section>
  );
}

export default function App() {
  const [lane, setLane] = useState("Todo");
  return (
    <BoardContext.Provider value={{ lane, setLane }}>
      <Lane name="Todo" other="Done" />
      <Lane name="Done" other="Todo" />
    </BoardContext.Provider>
  );
}
```

**Edge cases handled:** button-based move; unknown dragged IDs are ignored;
dropping into the current lane leaves the lane unchanged. No persistence,
multi-card ordering, or drag announcement is claimed.

**Uses ideas:** #1, #3, #4, #6, #9.

</details>

### B2 — Cart + optimistic UI with rollback

*Scheduled: Week 12 · Mode: from memory*

**Task.** Build a small cart slice: a reader shows quantity and an action starts
an optimistic increment. Simulate a failed save, show a clear error, restore the
previous quantity, and prevent a second request while the first is pending.
Keep this a local simulation, not a production checkout.

<details>
<summary>Hint 1 — where to look</summary>

What must be remembered before starting the save, and what can happen before
the save finishes?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Save the previous quantity, update optimistically, then restore it on failure;
disable the action while the request is pending.

</details>

<details>
<summary>Solution</summary>

**Approach.** State stays in the cart provider, which gives its descendants the
current quantity and action. A ref keeps an immediate in-flight flag, including
before the next render disables the button. The rejected simulated save
exercises the rollback path; production networking and conflict resolution are
out of scope.

Paste this complete file into `App.jsx` in a React app. Verified with React
19.2.0 and jsdom: the pending state appears, a second click is disabled, and
the failed save restores the initial quantity with an error.

```jsx
import { createContext, useContext, useRef, useState } from "react";

const CartContext = createContext(null);
const saveCart = () => new Promise((resolve, reject) => {
  setTimeout(() => reject(new Error("Save failed")), 100);
});

function CartView() {
  const { quantity, pending, error, add } = useContext(CartContext);
  return (
    <>
      <p>Quantity: {quantity}</p>
      <button disabled={pending} onClick={add}>Add item</button>
      {pending && <p>Saving...</p>}
      {error && <p role="alert">{error}</p>}
    </>
  );
}

export default function App() {
  const [quantity, setQuantity] = useState(0);
  const [pending, setPending] = useState(false);
  const [error, setError] = useState("");
  const inFlight = useRef(false);

  const add = async () => {
    if (inFlight.current) return;
    inFlight.current = true;
    const previous = quantity;
    setQuantity(previous + 1);
    setPending(true);
    setError("");
    try {
      await saveCart();
    } catch (failure) {
      setQuantity(previous);
      setError(failure instanceof Error ? failure.message : "Save failed");
    } finally {
      inFlight.current = false;
      setPending(false);
    }
  };

  return (
    <CartContext.Provider value={{ quantity, pending, error, add }}>
      <CartView />
    </CartContext.Provider>
  );
}
```

**Edge cases handled:** failure restores the previous value; repeated calls are
ignored while pending; the next attempt clears the previous error. This
single-operation example does not solve server-side conflicts.

**Uses ideas:** #1, #3, #4, #6, #9.

</details>

## Self-Check Questions

### Q1 — Who remembers?

Where is the theme stored in the running example?

<details>
<summary>Answer</summary>

`App` owns it through `useState`; Context distributes the current value.
This distinction tells you where an update must originate (Idea 3).

</details>

### Q2 — Which value?

What happens if the nearest provider supplies `undefined`?

<details>
<summary>Answer</summary>

The reader gets `undefined`, not the fallback. The fallback applies only when
no matching provider is above the reader (Idea 2).

</details>

### Q3 — How does a reader know?

What does `useContext` do beyond returning the current value?

<details>
<summary>Answer</summary>

It subscribes the component to that context. A different provider value makes
the reader eligible to receive the new value (Idea 4).

</details>

### Q4 — What changed?

Why might an unrelated parent update render a descendant even if its context
value is equal?

<details>
<summary>Answer</summary>

Ordinary parent-driven rendering is separate from Context propagation. A
component may also render because its own state or props changed (Idea 5).

</details>

### Q5 — Same wrapper, new contents?

Why is mutating an existing provider object a bad way to communicate a change?

<details>
<summary>Answer</summary>

The object reference remains equal under `Object.is`, so it does not signal a
changed context value by itself. Treat state as immutable and provide a new
value when the actual state changes (Idea 6).

</details>

### Q6 — What does memo protect?

Why can a memoized theme reader still receive a changed theme?

<details>
<summary>Answer</summary>

`memo` can skip some work when props are unchanged; it does not block context
changes consumed by that component. Fresh context is a separate update source
(Idea 5).

</details>

### Q7 — What should be split?

Why might theme and a frequently changing cart need separate contexts?

<details>
<summary>Answer</summary>

Consumers of only theme no longer subscribe to the cart context. They may
still render for other reasons, so measure the result (Ideas 7 and 8).

</details>

### Q8 — An optimization backfires

What goes wrong if a memoized provider object omits a changing dependency?

<details>
<summary>Answer</summary>

It can keep an old value or function closure after the underlying data changes.
List all reactive dependencies and use memoization only as an optimization
(Idea 7).

</details>

### Q9 — Prove it helps

How would you decide whether a Context change actually improved performance?

<details>
<summary>Answer</summary>

Profile the same representative interaction before and after the change,
compare committed work and duration, and check correctness. Render counts in
development are not a substitute for user-facing measurements (Idea 8).

</details>

### Q10 — Another tool

When might a selector-based store be a better fit than one combined Context?

<details>
<summary>Answer</summary>

When frequent updates affect many independent readers and profiling shows
broad subscription work is material, a store with slice subscriptions may
help. It introduces its own API and complexity, so it is not automatically
better for a small tree (Ideas 8 and 9).

</details>

## Explain It Back

### E1 — Teach a teammate

Explain the theme example in two minutes, starting with the story.

<details>
<summary>Rubric</summary>

- The provider supplies a value and a descendant reads it.
- The closest matching provider or fallback determines the value.
- State owns the value and a setter requests an update.
- A changed context reaches readers even through `memo`.
- A render does not necessarily change the DOM.

</details>

### E2 — Defend a choice

An interviewer asks whether Context is enough for a frequently updated shared
cart. Answer out loud without assuming a performance problem.

<details>
<summary>Rubric</summary>

- Ask who needs each value and how frequently it changes.
- Describe whole-value identity and possible broad subscriptions.
- Distinguish Context updates from parent-driven renders.
- Consider scoped or split providers, then profile.
- Explain when a selector store or remote-data cache would earn its complexity.

</details>
