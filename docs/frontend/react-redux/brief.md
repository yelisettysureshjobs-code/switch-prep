# React: Redux Toolkit vs Zustand — Brief

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, @reduxjs/toolkit 2.16.0, zustand 5.1.0 · **Generated:** 2026-12-07

## Explain It Like I'm 5

Your family keeps one shopping list on the fridge. There is a rule: nobody writes on it. If you want milk, you give a little note, "add milk", to the list keeper. The list keeper never goes shopping and never guesses; they just copy the list onto a fresh sheet, add milk, and pin the new sheet up. Everyone only checks their own line. When a new sheet appears, Grandma glances at her line: still the same? She goes back to her tea. Did it change? She reads it again. Because there is only one list and only one way to change it, nobody ever argues about what the list says.

In real terms: a Redux store is the fridge list, actions are the notes, the reducer is the list keeper, and selectors are "checking your own line".

## What It Is & Where It Shows Up

1. **What it is.** Redux Toolkit and Zustand are libraries for a single store of shared client state, outside React, that components subscribe to through selectors and re-render from only when the selected value changes by reference.
2. **What it solves.** When far-apart components (header badge, product page, cart drawer, checkout) need the same data, passing it through props is painful, and a shared mutable object can't tell React that something changed. A store gives one place for the data, one doorway for changes, and a new reference on every change. Without these ideas you get stale badges, totals that disagree, and pages that re-render on every keystroke.
3. **Where it shows up.** A shop's cart and filters; a kanban board's columns and cards (your Week 8 build); a cart with optimistic updates (Week 12 project). It is asked as "How does data flow in Redux?", "Context vs Redux vs Zustand?", "Why is this component re-rendering?", or as a machine-coding round where you must manage the board's or cart's state.

## Glossary

| Term | In plain words | Precise definition |
| --- | --- | --- |
| Reference equality | "Is this the very same thing?", not "does it look the same?" | `a === b` on objects: true only if both point to the same object in memory |
| Immutable update | Make a changed copy instead of changing the original | Build a new object for the changed path; the old object is never written to |
| Store | The one fridge list everyone shares | The object holding the whole state, with `getState`, `dispatch` and `subscribe` |
| Action | A note saying what happened | A plain object `{ type, payload }`; `type` is a string such as `"cart/itemAdded"` |
| Dispatch | Handing the note in | `store.dispatch(action)`: runs the reducers and then notifies subscribers, synchronously |
| Reducer | The list keeper who writes the new list | A function `(state, action) → newState` |
| Pure function | Same question, same answer, nothing else touched | Output depends only on the inputs; no side effects, no outside changes |
| Action creator | A pad that prints the note for you | A function returning an action, e.g. `itemAdded(payload)` |
| Slice | One section of the list with its own keeper | One feature's part of the state plus its reducer and action creators, made by `createSlice` |
| Subscriber | Someone who wants to hear when the list changes | A function passed to `store.subscribe`, called after every dispatch |
| Structural sharing | The new sheet reuses every untouched section | Only objects on the changed path are new; every unchanged subtree keeps its reference |
| Re-render | Redrawing a part of the screen | React calling a component function again to get its UI |
| Hook | A way for a component to plug into React | A function named `use…` called at the top level of a component (`useState`, `useSelector`) |
| Selector | "Just show me my line" | A function `state → the piece you need`; `useSelector` re-renders when its result changes by `===` |
| Draft | A practice sheet whose scribbles become a fresh copy | Immer's stand-in for state inside a slice reducer; edits are recorded and turned into a new immutable state |
| Memoized selector | A helper who remembers the last answer | A selector from `createSelector` that returns its cached result while its inputs are `===` to last time |
| Normalized state | Each thing written once, found by its name tag | Records stored once in `entities` keyed by id, with an `ids` array for order |
| Entity adapter | A ready-made filing system for that | `createEntityAdapter()`: the `{ ids, entities }` shape plus reducers (`addOne`, `updateOne`…) and selectors |
| Middleware | A checkpoint every note passes on its way in | A function wrapping `dispatch` that sees each action before the reducers |
| Thunk | A note that says "go do this errand, then report back" | A function dispatched instead of an action; the thunk middleware calls it with `dispatch` and `getState` |
| Payload creator | The errand itself | The async function you give `createAsyncThunk`; its return value becomes the `fulfilled` payload |
| `extraReducers` | A section keeper also listening for other notes | The part of `createSlice` that handles action types defined elsewhere (e.g. a thunk's lifecycle) |
| Status field | A sticky note: "waiting", "done", "failed" | Stored request state, `idle \| loading \| succeeded \| failed`, set by the thunk's actions |
| Context | Shouting a value to everyone below you | React's way to pass a value down the tree; every consumer re-renders when the value changes |
| Zustand store | The same fridge, but you write the fresh sheet yourself | A store made by `create((set, get) => …)` that holds both state and the functions that call `set`; no Provider |
| Server-state cache | A notebook copying what the shop told you, with dates | A library (RTK Query, TanStack Query) that fetches, caches, dedupes and refreshes server data |

## Core Ideas

| # | Idea | Level | In one line | Taught in | Tested by |
| --- | --- | --- | --- | --- | --- |
| 1 | One store, actions only | basic | Shared state lives in one store; it changes only by dispatching actions | [deep-dive.md](deep-dive.md), Level 1 — Intuition | S6, B3, Q1, E1 |
| 2 | Reducers are pure | basic | `(state, action) → newState`, with no side effects, so replays and tests agree | [deep-dive.md](deep-dive.md), Level 2 | B2, B3, Q2 |
| 3 | `createSlice` | basic | One object generates the reducer, the action creators and `"slice/case"` types | [deep-dive.md](deep-dive.md), Level 2 | W1, B1, B2 |
| 4 | Immer drafts | intermediate | Mutate the draft *or* return new state, never both; `state = …` does nothing | [deep-dive.md](deep-dive.md), Level 3 | W2, S3, Q4, B5 |
| 5 | New reference = changed | intermediate | Each update copies only the changed path; unchanged parts keep their reference | [deep-dive.md](deep-dive.md), Level 2 | W3, Q3, Q10 |
| 6 | The `useSelector` rule | intermediate | Selector re-runs after every dispatch; re-render when the result fails `===` | [deep-dive.md](deep-dive.md), Level 2 | W4, S1, Q3 |
| 7 | Derived stays derived | intermediate | Store the minimum; compute totals and lists with `createSelector` | [deep-dive.md](deep-dive.md), Level 3 | W4, S2, Q5, B2, B4 |
| 8 | Normalized shape | intermediate | Records once by id plus an `ids` order array (`createEntityAdapter`) | [deep-dive.md](deep-dive.md), Level 3 | B1, B2, Q6 |
| 9 | Async via thunks | intermediate | `createAsyncThunk` dispatches pending/fulfilled/rejected; handle them in `extraReducers` with a status | [deep-dive.md](deep-dive.md), Level 3 | W5, B5, Q7, Q10 |
| 10 | Zustand's model | intermediate | Store = state + functions calling `set`; no Provider; `set` merges one level; same `===` rule | [deep-dive.md](deep-dive.md), Compared With What You Know | W6, B4, Q8, E3 |
| 11 | Choosing per piece of state | advanced | Local → `useState`; slow-changing → Context; shared client state → store; server data → query cache | [deep-dive.md](deep-dive.md), Limits & Trade-offs | S4, S5, S6, Q9, E3 |

## Know This Cold

**The rules:**

1. State changes only by `dispatch(action)`; actions describe what happened.
2. Reducers are pure: no fetches, timers, random values or outside writes.
3. In a slice reducer, mutate the draft **or** return a new value; never both, and never `state = …`.
4. Every update gives a new reference along the changed path; untouched parts keep theirs.
5. `useSelector` (and a Zustand hook) re-renders only when the selector's result fails `===`, so don't build new arrays or objects in a plain selector.
6. Store the minimum, normalized by id; derive totals and lists with `createSelector`.
7. Async lives in thunks: `pending` → `fulfilled` | `rejected`, with a stored `status`.

**The canonical snippet** (from `deep-dive.md` → Level 2):

```js
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: {} },
  reducers: {
    itemAdded: (state, action) => {
      const { id, price } = action.payload;
      const item = state.items[id];
      if (item) item.qty += 1;
      else state.items[id] = { id, price, qty: 1 };
    },
    itemRemoved: (state, action) => {
      delete state.items[action.payload];
    },
  },
});

const { itemAdded, itemRemoved } = cartSlice.actions;
const store = configureStore({ reducer: { cart: cartSlice.reducer } });

console.log(itemAdded({ id: "shoe", price: 999 }));
const before = store.getState();
store.dispatch(itemAdded({ id: "shoe", price: 999 }));
store.dispatch(itemAdded({ id: "shoe", price: 999 }));
const after = store.getState();
console.log(after.cart.items.shoe);
console.log(before === after, before.cart.items);
store.dispatch(itemRemoved("shoe"));
console.log(store.getState().cart.items);
```

```text
{ type: 'cart/itemAdded', payload: { id: 'shoe', price: 999 } }
{ id: 'shoe', price: 999, qty: 2 }
false {}
{}
```

## Costs & Limits

| What it costs | When it bites |
| --- | --- |
| A selector that returns a new array or object | Every dispatch anywhere re-renders that component: 20 such components × 10 keystrokes = `200` wasted re-renders (counted in `deep-dive.md` → Level 2) |
| Stored derived values | Any reducer that forgets to update them leaves the UI wrong (the ₹999 empty cart) |
| RTK indirection | A click becomes action → middleware → reducer → selector: more files and concepts than the data may need |
| Zustand's one-level merge, no Immer | Nested updates must be spread by hand; one miss silently drops fields |
| Context as a store | Every consumer re-renders on each value change; there is no per-field selection |

**Hard limits:** state from `getState()` is frozen (writes throw, in production too); `createSelector` caches only the last inputs by default; the serializability warning is development-only; `dispatch(asyncThunk)` never rejects (use `.unwrap()`); server data is better served by a query cache than by a hand-written slice.

## Connections

- **Prerequisites:** closures — see your own closures notes (the hand-written store in `practice.md` → B3 is one closure). Promises and async/await — see your own promises and event-loop notes (thunk ordering). Context — see your React Context topic docs (`topics/react-context/`). React render cycle (no notes yet; Week 6), hooks (no notes yet; Week 7), reference equality and immutability (no notes yet): short primers are in `deep-dive.md`.
- **Confusables:**
  - `useState`: if only one component and its children read it, it is local state, not store state.
  - Context + `useReducer`: Context re-renders every consumer, so it suits values that rarely change; a store with selectors suits values that change often.
  - Zustand vs RTK: same subscribe-and-compare core; RTK adds actions, slices and middleware, Zustand puts the update functions in the store.
  - Server-state caches (RTK Query, TanStack Query): if the server owns the data, cache it; don't write a slice for it.
- **Unlocks:** Week 8 MC kanban board with drag-drop · Week 9 React perf (memo, selectors) · Week 11 filters, sort, URL-synced state · Week 12 cart + optimistic UI with rollback, testing (reducers are pure, so easy to test) · Week 14 offline cart with IndexedDB. GraphQL client caches are out of scope.

## Mastery Checklist

- [ ] You can write a `createSlice` cart (add, remove, change qty) with `configureStore` from a blank file, without notes.
- [ ] You can predict, without notes, whether a given selector re-renders its component after an unrelated action, and say why.
- [ ] You can name the four Immer rules and show the `state = …` trap without notes.
- [ ] You can add a `createAsyncThunk` with a status field and explain why `dispatch` returns before the data arrives, without notes.
- [ ] You can normalize a list with `createEntityAdapter` and say why without notes.
- [ ] You can rewrite the cart in Zustand and name two differences from RTK, without notes.
- [ ] You can place any piece of state into `useState`, Context, a store or a server cache with a reason, without notes.
- [ ] You can explain it to someone else in two minutes, starting from the fridge list.

## 2-Minute Revision

```text
fridge list: one store · notes (actions) · keeper (pure reducer) · fresh sheet each time
dispatch → middleware → reducers → subscribers            (all synchronous)
new reference = changed; unchanged parts are shared       (structural sharing)
useSelector: re-run after EVERY dispatch, re-render if result !== last
Immer: mutate draft OR return new value · never both · never `state = …`
derive with createSelector · normalize { ids, entities } · status for requests
thunk: pending (sync, before dispatch returns) → fulfilled | rejected; .unwrap() throws
Zustand: create((set, get) => ({ ...state, ...fns })) · no Provider · set merges 1 level
local → useState · rarely changes → Context · shared client → store · server → query cache
trap 1: selector returning filter()/map()/Object.values() → re-render on every action
trap 2: storing a total → the empty cart that still costs ₹999
```
