# React: Redux Toolkit vs Zustand — Deep Dive

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, @reduxjs/toolkit 2.16.0, zustand 5.1.0 · **Generated:** 2026-12-07

Summary layer: `brief.md`. Exercises: `practice.md`. Every output block below was printed by running the snippet above it, whole, under the runtime on the metadata line. Snippets that need React are labelled `Not run`.

## Why It Exists

A cart lives in one place, but many parts of a shop page need it: the header badge, the product page's "Added" button, the cart drawer, the checkout total. The obvious first try is one shared object that everybody changes directly:

```js
const cart = { items: [] };
const lastSeen = cart;

cart.items.push("shoe");

console.log(cart.items);
console.log(cart === lastSeen ? "same object: looks unchanged" : "changed");
```

```text
[ 'shoe' ]
same object: looks unchanged
```

The cart now holds a shoe, but anyone who checks "did the cart change?" by comparing to what they saw last time is told **no**. React decides whether to re-render by exactly this kind of comparison, so the badge keeps showing 0. Two more problems follow: any file can change the cart, so when the total is wrong there is no single place to look; and nobody is told that a change happened at all.

Redux Toolkit (RTK) and Zustand are two answers to those three problems: **one place** that holds the shared data, **one doorway** through which changes go in, and **a new object** every time something changes so "did it change?" is a cheap `===`.

> **Primer — reference equality and immutability (no notes yet).** In JavaScript, `===` on two objects asks "is this the *same* object in memory?", not "do they hold the same values?". `{ a: 1 } === { a: 1 }` is `false`; `cart === cart` is `true` even after you push into it. So if you change an object *in place* (mutate it), the reference stays the same and an `===` check cannot see the change. An *immutable update* never edits the old object: it builds a new one with the change (`{ ...cart, items: [...cart.items, "shoe"] }`). Now `old === new` is `false`, and that single comparison tells you something changed. That is all this topic needs from the idea.

## Level 1 — Intuition

The story in `brief.md` → Explain It Like I'm 5 is the fridge list: one shopping list on the fridge, nobody writes on it directly, you hand a note to the list keeper, and the list keeper pins up a fresh copy with your change. Hold on to it; everything below is that story with real names.

*(Idea 1)* **One store; change only goes in through actions.** All the shared state lives in a single object called the **store** (the fridge). Components read from it. Nobody edits it. To change it, you **dispatch** an **action**: a plain object that describes *what happened*, such as "a shoe was added to the cart". The store hands that note to a function that decides the new state, and then tells everyone who is watching.

The whole interaction, as a fragment of the program in Level 2 (not a program on its own):

```js
store.dispatch({ type: "cart/itemAdded", payload: { id: "shoe", price: 999 } });
store.getState().cart.items.shoe; // the shoe, with qty 1 (see the Level 2 run)
```

```text
   component                store (the fridge)                 watchers
  ───────────            ──────────────────────            ───────────────
  "shoe added"  ──note──▶  list keeper writes a   ──"new──▶  header badge
   (an action)             NEW list with the       list!"    cart drawer
                           shoe on it                         checkout total
```

Why the note instead of just editing? Because every change now passes one doorway: you can log it, replay it, and find out which note made the total wrong. Because the list keeper always pins up a *new* sheet, a watcher can tell something changed with one glance (`===`), which is exactly what failed in the shared-object attempt above.

**Recap:** shared state lives in one store; you never edit it, you dispatch an action describing what happened. A fresh state object after every change is what makes "did it change?" cheap.

**Check yourself (C1):** In the fridge story, who is the action, and why is it a note rather than the person writing on the list themselves?

<details>
<summary>Answer</summary>

The action is the note ("add a shoe"). It is a note because the list keeper (the reducer) is the only one allowed to produce the new list. That gives one place where every change happens, so changes can be logged and bugs traced, and the keeper always pins up a fresh sheet, so watchers can detect the change by reference.

</details>

## Level 2 — How It Actually Works

This is the running example used in every file of this topic: a cart that holds a shoe (₹999) and a cap (₹299).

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

### The reducer — the list keeper

*(Idea 2)* A **reducer** is a function `(state, action) → newState`. It must be a **pure function**: same inputs, same output, and nothing else happens. That means no API calls, no timers, no `Math.random()` and no changes to anything outside it. Why so strict? Because the store calls it synchronously inside `dispatch`, and the whole "replay the notes to find the bug" promise depends on the same notes always producing the same list. A reducer that fetched data would give a different answer on replay, and one that changed an outside variable would make changes nobody dispatched. Side effects get their own place, covered in Level 3.

### `createSlice` — one object, three outputs

*(Idea 3)* Writing Redux by hand means three separate things that must agree: the action type strings, the functions that build actions (**action creators**), and the reducer that switches on the type. `createSlice` generates all three from one object. The first output line above shows it: `itemAdded({ id: "shoe", price: 999 })` returns `{ type: "cart/itemAdded", payload: … }`. The type is `name + "/" + case name`, and the argument becomes `payload`. A **slice** is one feature's share of the store (here `state.cart`). `configureStore` combines slices under the keys you give it, so the cart reducer only ever sees `state.cart`.

The reducers above look like they *mutate* (`item.qty += 1`, `delete …`). They do not; RTK runs them through a library called Immer, which turns those edits into a brand-new object. `before === after` printing `false` is the proof. The exact rules of that trick, and its traps, are in Level 3.

### One dispatch, step by step

*(Idea 5)* To see what changes and what doesn't, add a second slice and a **subscriber** (a function the store calls after every dispatch):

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
  },
});
const userSlice = createSlice({
  name: "user",
  initialState: { name: "Asha" },
  reducers: {
    renamed: (state, action) => {
      state.name = action.payload;
    },
  },
});

const store = configureStore({
  reducer: { cart: cartSlice.reducer, user: userSlice.reducer },
});
store.subscribe(() => console.log("subscriber: state changed"));

const s0 = store.getState();
console.log("dispatching");
store.dispatch(cartSlice.actions.itemAdded({ id: "shoe", price: 999 }));
console.log("dispatch returned");
const s1 = store.getState();

console.log("root  :", s0 === s1);
console.log("cart  :", s0.cart === s1.cart);
console.log("user  :", s0.user === s1.user);
```

```text
dispatching
subscriber: state changed
dispatch returned
root  : false
cart  : false
user  : true
```

```text
prints: dispatching / subscriber… / dispatch returned / false / false / true

step  what runs                         state after             why now
1     dispatch(itemAdded(shoe))         s0                      the note is handed in
2     cart reducer(s0.cart, action)     new cart object         its slice key matches
3     user reducer(s0.user, action)     s0.user, untouched      no case for this type
4     root object rebuilt               s1 = { cart', user }    a child changed
5     subscribers called                s1                      after every dispatch
6     dispatch returns                  s1                      all of it was synchronous
```

Two things to see in that trace:

- **Everything is synchronous.** The subscriber printed *before* "dispatch returned". By the time `dispatch` returns, the new state exists and everyone has been told.
- **Structural sharing.** Only the path that changed gets new objects: the root and `cart` are new (`false`), while `user` is the *same* object (`true`). Copying only what changed keeps an update cheap, and it lets each watcher ask "did *my* part change?" with one `===`. The rule is: **a new reference means changed, the same reference means unchanged.** Everything in the next section depends on it.

> **Primer — the React render cycle (no notes yet; your Week 6 topic).** A component is a function that React calls to get its UI. Calling it again is a **re-render**. React re-renders a component when its own state is set to a *different* value (compared with `Object.is`, which is `===` for objects) or when its parent re-renders. Re-rendering is usually cheap but not free: many components re-rendering on every keystroke is how a page starts to lag. That is all this topic needs.

> **Primer — hooks (no notes yet; your Week 7 topic).** A hook is a function whose name starts with `use` that a component calls at the top of its body to plug into React: `useState` holds a value across renders, `useEffect` runs code after render. A *custom* hook is your own `use…` function built from other hooks. `useSelector` and `useDispatch` are custom hooks shipped by the `react-redux` package. Rule of hooks: call them at the top level of the component, never inside `if` or loops.

### How a component reads the store — `useSelector`

*(Idea 6)* A **selector** is a plain function `state → the piece you need`. In React you pass it to `useSelector`. The react-redux docs state the contract precisely: after **every** dispatched action, `useSelector` runs your selector again and compares the new result to the previous one with strict `===`; if they differ, the component re-renders. They do not do a deep or shallow compare by default.

That makes the selector's *return value* decide your re-renders. The script below dispatches an action unrelated to the cart (`user/renamed`) and runs the same `===` comparison `useSelector` would:

```js
import { createSlice, configureStore, createSelector } from "@reduxjs/toolkit";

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
  },
});
const userSlice = createSlice({
  name: "user",
  initialState: { name: "Asha" },
  reducers: {
    renamed: (state, action) => {
      state.name = action.payload;
    },
  },
});
const store = configureStore({
  reducer: { cart: cartSlice.reducer, user: userSlice.reducer },
});
store.dispatch(cartSlice.actions.itemAdded({ id: "shoe", price: 999 }));

const selectItems = (state) => state.cart.items;
const selectItemList = (state) => Object.values(state.cart.items);
const selectItemListMemo = createSelector([selectItems], (items) =>
  Object.values(items)
);
const selectTotal = createSelector([selectItemListMemo], (list) =>
  list.reduce((sum, item) => sum + item.price * item.qty, 0)
);

const check = (label, selector, action) => {
  const prev = selector(store.getState());
  store.dispatch(action);
  const next = selector(store.getState());
  console.log(label.padEnd(16), prev === next ? "same -> skip" : "new  -> re-render");
};

console.log("after user/renamed:");
check("items", selectItems, userSlice.actions.renamed("Ravi"));
check("itemList", selectItemList, userSlice.actions.renamed("Meera"));
check("itemListMemo", selectItemListMemo, userSlice.actions.renamed("Dev"));
console.log("after cart/itemAdded:");
check("itemListMemo", selectItemListMemo, cartSlice.actions.itemAdded({ id: "cap", price: 299 }));
console.log("total:", selectTotal(store.getState()));
```

```text
after user/renamed:
items            same -> skip
itemList         new  -> re-render
itemListMemo     same -> skip
after cart/itemAdded:
itemListMemo     new  -> re-render
total: 1298
```

- `selectItems` returns an object that lives in the store. The cart didn't change, so thanks to structural sharing it is the same reference, and the component would skip.
- `selectItemList` calls `Object.values(...)`, which builds a **new array every time**. Nothing in the cart changed, yet `===` says "different", so a component using it re-renders on *every* dispatch anywhere in the app. Counted: 20 such components and a search box that dispatches once per keystroke means typing 10 characters costs `20 × 10 = 200` re-renders that show nothing new.
- `selectItemListMemo` gives the same values but stays stable. Why that works is in Level 3 (Idea 7).

In a component it looks like this (`Not run — paste into a Vite React app with the store above wrapped in react-redux's Provider to see it`):

```jsx
import { useSelector, useDispatch } from "react-redux";

const CartBadge = () => {
  const items = useSelector(selectItemListMemo);
  const dispatch = useDispatch();
  const count = items.reduce((sum, item) => sum + item.qty, 0);
  return (
    <button onClick={() => dispatch(itemAdded({ id: "cap", price: 299 }))}>
      Cart ({count})
    </button>
  );
};
```

Expected: the badge reads `Cart (1)` after one click on an empty cart. It does not re-render when an unrelated slice changes.

**Recap:** a pure reducer builds a new state for every action, sharing every part that did not change. `useSelector` re-renders a component only when its selector's result fails `===`, so a selector that builds a new object or array each time re-renders on every dispatch.

**Check yourself (C2):** A product page dispatches `ui/drawerOpened`. Which of these components re-render: one using `(s) => s.cart.items`, one using `(s) => Object.keys(s.cart.items).length`, one using `(s) => Object.keys(s.cart.items)`?

<details>
<summary>Answer</summary>

Only the third. The first returns the same `items` reference (the cart was shared, not copied). The second returns a number, and `2 === 2`. The third builds a new array on every call, so `===` fails and it re-renders even though the cart did not change.

</details>

## The Analogy, Mapped

| In the story | In reality | Idea # |
| --- | --- | --- |
| The one list on the fridge | The store, one state object | 1 |
| A note: "add a shoe" | An action: `{ type: "cart/itemAdded", payload }` | 1 |
| Handing the note in | `dispatch(action)` | 1 |
| The list keeper, who only writes lists and runs no errands | The reducer, a pure function | 2 |
| A section of the list ("groceries", "chores") with its own keeper | A slice and its reducer | 3 |
| The keeper's shorthand ("just cross it out") that still yields a fresh sheet | Immer drafts in `createSlice` | 4 |
| Pinning up a fresh sheet, copying the unchanged sections across | Immutable update with structural sharing | 5 |
| Each person only checks their own line | A selector + `===` in `useSelector` | 6 |
| Someone who goes to the shop, then hands in "bought it" or "shop was shut" | A thunk dispatching fulfilled / rejected | 9 |

**Where the analogy breaks:**

- Real paper copies are expensive; structural sharing means the "fresh sheet" reuses every unchanged section by reference, so an update costs about the size of the changed path, not the whole list.
- In the story, people look at the list when they like. In reality the store **pushes** a notification to every subscriber after every dispatch, and each one decides whether to re-render.
- A note in the story is free text. An action type is an exact string (`"cart/itemAdded"`), and any slice that lists that string reacts to it, so one note can update several sections at once (Level 3, `extraReducers`).
- The story has one family. Zustand (Compared With What You Know) is the same fridge without the note-and-keeper ritual: you call the change function yourself.

## Level 3 — The Formal Picture

### Immer drafts: the exact rules

*(Idea 4)* Inside a `createSlice` (or `createReducer`) case, `state` is not your state. It is an Immer **draft**, a stand-in that records every edit you make. When your function finishes, Immer builds the next immutable state from those edits, copying only the changed path (the structural sharing seen in Level 2). The rules:

1. **Either mutate the draft, or return a new value — never both.**
2. **Assigning to `state` itself does nothing**, because `state = …` only rebinds a local variable; Immer never sees it. To replace the whole slice, `return` the new value.
3. Returning `undefined` (or nothing) means "use the draft".
4. The draft only exists inside the reducer. The state you get from `getState()` or `useSelector` is real and **frozen** (Immer auto-freezes it), so writing to it throws.

Rule 2, run:

```js
// WRONG — reassigns the local `state` variable instead of changing the draft
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: {} },
  reducers: {
    itemAdded: (state, action) => {
      const { id, price } = action.payload;
      state.items[id] = { id, price, qty: 1 };
    },
    cleared: (state) => {
      state = { items: {} };
    },
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
store.dispatch(cartSlice.actions.itemAdded({ id: "shoe", price: 999 }));
store.dispatch(cartSlice.actions.cleared());
console.log(store.getState().cart.items);
```

```text
{ shoe: { id: 'shoe', price: 999, qty: 1 } }
```

The cart was "cleared" but the shoe is still there, and nothing failed loudly. The fix is `cleared: () => ({ items: {} })`. Rules 1 and 4 are shown in Misconceptions & Traps.

Why Immer at all? Hand-written immutable updates for nested data are long and easy to get wrong: `{ ...state, items: { ...state.items, [id]: { ...state.items[id], qty: state.items[id].qty + 1 } } }`. Immer lets you write `state.items[id].qty += 1` and still get exactly that result.

### Derived data: memoized selectors

*(Idea 7)* **Store the minimum; compute everything else.** The cart total, the item count and "is the cart empty" can all be computed from `items`. If you store them as well, every reducer that touches `items` must also remember to update them, and the one that forgets leaves the UI wrong (Misconceptions & Traps shows that happening). Compute them with selectors instead.

Computing in a selector raises the problem from Idea 6: `Object.values`, `filter`, `map` and `reduce` into an object all build new references. `createSelector` (from Reselect, re-exported by RTK) fixes that. It takes **input selectors** and a **result function**. On each call it runs the input selectors and compares their results to last time's with `===`. If they are all the same, it returns the **cached** result without running the result function. That is why `selectItemListMemo` printed `same -> skip` after `user/renamed` (its input `state.cart.items` was the same reference) and `new -> re-render` after `cart/itemAdded` (the input changed). `selectTotal` is built on top of it: it only re-adds when the list changes.

Limits of that guarantee:

- The cache holds the **last** inputs only (by default). One selector shared by two components that pass different arguments (say, two different `productId`s) keeps missing its cache. In that case, create one selector per component instance (react-redux docs, "Using memoizing selectors").
- Input selectors must be cheap and must not build new objects themselves. `createSelector([(s) => Object.values(s.cart.items)], …)` never hits the cache.
- If a selector returns a primitive (a number, a string) it is already `===`-stable; memoization only saves the computing time.

### Normalized state

*(Idea 8)* The cart so far stores items in an object keyed by id. That choice is deliberate. Storing a list (`[{ id, … }, …]`) means every update by id is a search (`O(n)`), and the same product appearing in two places (cart and wishlist) means two copies that can disagree. **Normalized state** stores each record once, by id, plus an array of ids for order. That is a lookup table, the same reason a database has a primary key. `createEntityAdapter` generates that shape and the reducers for it:

```js
import { createSlice, createEntityAdapter, configureStore } from "@reduxjs/toolkit";

const itemsAdapter = createEntityAdapter();

const cartSlice = createSlice({
  name: "cart",
  initialState: itemsAdapter.getInitialState(),
  reducers: {
    itemAdded: (state, action) => {
      const { id, price } = action.payload;
      const item = state.entities[id];
      if (item) item.qty += 1;
      else itemsAdapter.addOne(state, { id, price, qty: 1 });
    },
    itemRemoved: itemsAdapter.removeOne,
    qtyChanged: (state, action) => {
      const { id, qty } = action.payload;
      itemsAdapter.updateOne(state, { id, changes: { qty } });
    },
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
const { itemAdded, itemRemoved, qtyChanged } = cartSlice.actions;

store.dispatch(itemAdded({ id: "shoe", price: 999 }));
store.dispatch(itemAdded({ id: "cap", price: 299 }));
store.dispatch(qtyChanged({ id: "shoe", qty: 3 }));
console.log(store.getState().cart);

const { selectAll, selectById } = itemsAdapter.getSelectors((state) => state.cart);
store.dispatch(itemRemoved("cap"));
console.log(selectAll(store.getState()));
console.log(selectById(store.getState(), "cap"));
```

```text
{
  ids: [ 'shoe', 'cap' ],
  entities: {
    shoe: { id: 'shoe', price: 999, qty: 3 },
    cap: { id: 'cap', price: 299, qty: 1 }
  }
}
[ { id: 'shoe', price: 999, qty: 3 } ]
undefined
```

`ids` keeps the order, `entities` gives `O(1)` lookup, and `selectAll` is a memoized selector that rebuilds the array only when `ids` or `entities` change. Adapter methods can be used directly as case reducers (`itemRemoved: itemsAdapter.removeOne`) or called inside one with the draft (`itemsAdapter.addOne(state, …)`).

### Async: thunks and the request lifecycle

*(Idea 9)* Reducers can't fetch data (Idea 2). So where does "load the cart from the server" go? Between `dispatch` and the reducers sits **middleware**: functions that see every action first and may do something else instead of, or as well as, passing it on. `configureStore` installs the **thunk** middleware by default. It lets you dispatch a *function*; the middleware calls it with `dispatch` and `getState`, so the function can do async work and dispatch real actions as results come in.

`createAsyncThunk` packages the usual pattern: dispatch a `pending` action, run your async function (the **payload creator**), then dispatch `fulfilled` with its return value or `rejected` with the error. Those three actions belong to the thunk, not to any slice's `reducers`. A slice handles them in **`extraReducers`**, which is how a slice responds to action types it did not define.

```js
import { createSlice, createAsyncThunk, configureStore } from "@reduxjs/toolkit";

const fakeApi = (fail) =>
  new Promise((resolve, reject) =>
    setTimeout(() => {
      if (fail) reject(new Error("503 from /cart"));
      else resolve([{ id: "shoe", price: 999, qty: 2 }]);
    }, 50)
  );

const fetchCart = createAsyncThunk("cart/fetch", async (fail) => {
  const items = await fakeApi(fail);
  return items;
});

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: [], status: "idle", error: null },
  reducers: {},
  extraReducers: (builder) => {
    builder
      .addCase(fetchCart.pending, (state) => {
        state.status = "loading";
        state.error = null;
      })
      .addCase(fetchCart.fulfilled, (state, action) => {
        state.status = "succeeded";
        state.items = action.payload;
      })
      .addCase(fetchCart.rejected, (state, action) => {
        state.status = "failed";
        state.error = action.error.message;
      });
  },
});

const logger = (api) => (next) => (action) => {
  const result = next(action);
  console.log(action.type.padEnd(20), "status:", api.getState().cart.status);
  return result;
};

const store = configureStore({
  reducer: { cart: cartSlice.reducer },
  middleware: (getDefault) => getDefault().concat(logger),
});

const promise = store.dispatch(fetchCart(false));
console.log("dispatch returned");
await promise;
console.log(store.getState().cart.items);

const failed = await store.dispatch(fetchCart(true));
console.log(failed.type, "|", store.getState().cart.error);
```

```text
cart/fetch/pending   status: loading
dispatch returned
cart/fetch/fulfilled status: succeeded
[ { id: 'shoe', price: 999, qty: 2 } ]
cart/fetch/pending   status: loading
cart/fetch/rejected  status: failed
cart/fetch/rejected | 503 from /cart
```

(Run three times; same order every time. The 50 ms timer is the only async step, and nothing races it.)

```mermaid
stateDiagram-v2
  [*] --> idle
  idle --> loading: pending
  loading --> succeeded: fulfilled
  loading --> failed: rejected
  succeeded --> loading: pending (refetch)
  failed --> loading: pending (retry)
```

What the output proves:

- `pending` is dispatched **before** `dispatch` returns, so the very next render can already show a spinner.
- `dispatch(thunk)` returns a **promise** that resolves to the final action (`failed.type` is `cart/fetch/rejected`). It does **not** reject when the request fails; you inspect the action, or call `.unwrap()` on it to get a throwing promise.
- The **status field** (`idle → loading → succeeded | failed`) is stored state, because it records *what happened*. It can't be derived from `items`: an empty array can mean "not loaded yet", "loaded, cart empty" or "load failed".

**Recap:** in a slice reducer, mutate the draft or return a new value, never both, and never assign to `state`. Store the minimum; derive the rest with `createSelector`, which re-computes only when its inputs change by `===`. Keep records by id. Async work lives in thunks, whose pending/fulfilled/rejected actions a slice handles in `extraReducers`.

**Check yourself (C3):** Your `cart/fetch` thunk rejects, but the `try/catch` around `await dispatch(fetchCart())` in your component never runs. Why, and what are the two fixes?

<details>
<summary>Answer</summary>

The promise returned by `dispatch(asyncThunk)` always resolves, to the `fulfilled` or the `rejected` action; it never rejects. Either check the result (`fetchCart.rejected.match(result)` or `result.type`), or call `.unwrap()` (`await dispatch(fetchCart()).unwrap()`), which returns the payload or throws the error, so the `catch` runs.

</details>

## Variants & Environment Differences

| Variant or environment | What changes | Since / where |
| --- | --- | --- |
| Development vs production build of RTK | The serializability and immutability *check* middleware run in development only. Auto-freezing of state by Immer happens in both. Run with `NODE_ENV=production`: assigning to `getState().cart.items.shoe.qty` still threw `TypeError: Cannot assign to read only property 'qty' …`, and the non-serializable warning disappeared | Observed on RTK 2.16.0 |
| Hand-written Redux (`redux` core) vs RTK | No Immer (reducers must copy by hand with spread), no generated action creators, store set up with `combineReducers` + `applyMiddleware`. RTK is the officially recommended way to write Redux (Redux docs, recalled — verify) | Hand-written style predates RTK |
| `connect()` vs hooks | `connect`'s `mapStateToProps` compares returned fields *shallowly*; `useSelector` compares the whole result with `===`. A selector that returns an object was fine under `connect` and re-renders under `useSelector` | Hooks since react-redux v7.1.0 (react-redux docs) |
| `extraReducers` object syntax (`{ [fetchCart.pending]: fn }`) | Removed; only the `builder` callback shown above works | RTK 2.0 (recalled — verify) |
| Zustand import paths | `zustand/vanilla` and `zustand/vanilla/shallow` run without React (used in this doc's runs); `zustand/shallow` imported `react` and failed in plain Node with `ERR_MODULE_NOT_FOUND` | Observed on zustand 5.1.0 |

## Compared With What You Know

The Learner Baseline shows no prior state library, so the first comparison starts from the tool you do know, `useState`.

**Local `useState`.**

| Aspect | `useState` in one component | Redux Toolkit store |
| --- | --- | --- |
| Who can read it | That component, plus children you pass it to | Any component, through a selector |
| How it changes | `setX(newValue)` | `dispatch(action)` → reducer |
| Change detection | `Object.is(old, new)` | `===` on each selector's result |
| Good for | A modal's open flag, an input's text | The cart, auth user, filters used across the page |

Tell them apart: if only one component (and its children) cares, keep it in `useState`; reach for the store when components far apart in the tree need the same data.

> **Prerequisite — Context:** see your own React Context topic docs (`topics/react-context/`). This comparison needs one idea from them: when a Provider's `value` changes, every component that reads that context re-renders, and a consumer cannot subscribe to just one field of it. Context *moves* a value; it holds no rules about how the value changes.

**Context + `useReducer`.**

| Aspect | Context + `useReducer` | Redux Toolkit store |
| --- | --- | --- |
| Update model | Same reducer/action idea, built into React | Same reducer/action idea, plus Immer |
| Who re-renders on a change | Every consumer of that context | Only components whose selector result changed |
| Async | Your own `useEffect` code | Thunks / `createAsyncThunk` |
| Tooling | React DevTools | Redux DevTools: action log, time travel |
| Install cost | None | Two packages |

Tell them apart: Context is a way to pass values that rarely change (theme, locale, logged-in user); when the shared value changes often and many components read different parts of it, choose a store with selectors.

*(Idea 10)* **Zustand.** Zustand keeps the "one store, new reference on change, subscribers compare with `===`" core and drops the ritual. The store is created with a function that receives `set` and `get` and returns the initial state **and the functions that change it**. There are no action objects, no reducers and no Provider: a component calls the hook returned by `create` (`useCartStore((s) => s.items)`). The vanilla core, runnable in Node:

```js
import { createStore } from "zustand/vanilla";

const cartStore = createStore((set, get) => ({
  items: {},
  user: { name: "Asha", city: "Pune" },
  itemAdded: (id, price) =>
    set((state) => {
      const item = state.items[id];
      const qty = item ? item.qty + 1 : 1;
      return { items: { ...state.items, [id]: { id, price, qty } } };
    }),
  total: () =>
    Object.values(get().items).reduce((sum, item) => sum + item.price * item.qty, 0),
}));

cartStore.subscribe((state, prev) =>
  console.log("subscriber: items changed?", state.items !== prev.items)
);

const before = cartStore.getState();
cartStore.getState().itemAdded("shoe", 999);
cartStore.getState().itemAdded("shoe", 999);
const after = cartStore.getState();

console.log(after.items.shoe, after.total());
console.log("user kept:", before.user === after.user);

cartStore.setState({ user: { name: "Ravi" } });
console.log(cartStore.getState().user);
```

```text
subscriber: items changed? true
subscriber: items changed? true
{ id: 'shoe', price: 999, qty: 2 } 1998
user kept: true
subscriber: items changed? false
{ name: 'Ravi' }
```

What it shows:

- `set` **merges one level deep**: `set({ items })` kept `user` untouched (`user kept: true`), but `setState({ user: { name: "Ravi" } })` **replaced** the whole `user` object, and `city` is gone. Nested updates are spread by hand (no Immer unless you add Zustand's `immer` middleware).
- Every `set` notifies every subscriber; the React hook then compares *your selector's* result with `===` (the same rule as Idea 6). A selector returning a new array or object needs `useShallow` from `zustand/react/shallow`, which compares one level deep:

```js
import { shallow } from "zustand/vanilla/shallow";

const a = ["shoe", "cap"];
const b = ["shoe", "cap"];
console.log(a === b, shallow(a, b));
console.log(shallow({ qty: 1 }, { qty: 2 }));
```

```text
false true
false
```

In a component (`Not run — paste into a Vite React app with zustand installed`):

```jsx
import { create } from "zustand";
import { useShallow } from "zustand/react/shallow";

const useCartStore = create((set) => ({
  items: {},
  itemAdded: (id, price) =>
    set((state) => ({
      items: { ...state.items, [id]: { id, price, qty: (state.items[id]?.qty ?? 0) + 1 } },
    })),
}));

const CartIds = () => {
  const ids = useCartStore(useShallow((s) => Object.keys(s.items)));
  return <p>{ids.join(", ")}</p>;
};
```

Expected: `CartIds` re-renders when an item is added or removed, not when a quantity changes (the key list stays shallow-equal).

| Aspect | Redux Toolkit | Zustand |
| --- | --- | --- |
| Where change logic lives | Reducers in slices, triggered by action objects | Functions inside the store that call `set` |
| Immutable updates | Immer built in, write "mutating" code | Spread by hand (or add the `immer` middleware) |
| Provider | Required (`<Provider store={store}>`) | None; the hook is the store |
| Selectors + re-render rule | `useSelector`, `===`, `createSelector` | `useStore(selector)`, `===`, `useShallow` |
| Async | Thunks, `createAsyncThunk`, status per request | Any `async` function in the store calling `set` |
| Many slices reacting to one event | Yes: one action type, any slice's `extraReducers` | You call each update yourself |
| Tooling and conventions | Redux DevTools, one prescribed structure, RTK Query | `devtools` middleware, structure is up to you |
| Size of a cart feature | More files and concepts | Smallest working code |

Tell them apart: Redux Toolkit is a prescribed structure (actions, slices, middleware) that pays off when a team and many features share one store; Zustand is the same subscribe-and-compare core with the structure left to you, which pays off when the shared state is small.

**Server-state caches** (RTK Query, TanStack Query) are the third confusable; the decision lives in Limits & Trade-offs (Idea 11).

## Where It's Used

1. **Selectors with `useSelector` and Reselect to avoid wasted re-renders.** The react-redux hooks documentation describes exactly the `===` rule from Idea 6 and recommends memoized selectors or `shallowEqual` for selectors that return objects. *Documented* (react-redux "Hooks" API page, opened while writing this).
2. **A shop's cart and filters shared across the page.** The header badge, the product page's "Add to bag" state and the cart drawer all read one cart slice; filters and sort live in another so the listing, the chips and the URL agree. *Illustrative.*
3. **Your Week 8 kanban board and Week 12 cart with optimistic UI.** Both are scheduled builds in your plan; `practice.md` → B1 and B5 build their state layers with exactly this slice pattern. *Illustrative.*
4. **A small app or a widget-sized piece of UI state** (a drawer, a multi-step form, the filters of one page) kept in Zustand because a Provider, actions and slices would be more structure than the data needs. *Illustrative.*
5. **From your own code:** the intake surfaced none. You have not used Redux or Zustand yet, so there is no example from your code here.

## Misconceptions & Traps

The intake reported no prior model and no code (you have not studied this topic yet), so there are no personal findings to list first. These are the traps people new to RTK and Zustand hit most often.

**"RTK lets me mutate state, so I can change it anywhere."**
*Why it seems right* — slice reducers clearly write `item.qty += 1`.
*Why it is wrong* — only the *draft* inside a slice reducer can be mutated. The state you read out is frozen:

```js
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: {} },
  reducers: {
    itemAdded: (state, action) => {
      const { id, price } = action.payload;
      state.items[id] = { id, price, qty: 1 };
    },
    cleared: () => ({ items: {} }),
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
store.dispatch(cartSlice.actions.itemAdded({ id: "shoe", price: 999 }));

try {
  store.getState().cart.items.shoe.qty = 5;
} catch (err) {
  console.log(err.constructor.name + ": " + err.message);
}
store.dispatch(cartSlice.actions.cleared());
console.log(store.getState().cart.items);
```

```text
TypeError: Cannot assign to read only property 'qty' of object '#<Object>'
{}
```

*The correct model* — "mutating" syntax is a feature of Immer drafts, which exist only inside a reducer while it runs. Everywhere else, state is read-only; change it by dispatching. (`cleared` also shows the right way to replace a whole slice: return the new value.)

**"`state = initialState` resets the slice."**
*Why it seems right* — it reads like an assignment to the state.
*Why it is wrong* — shown in Level 3: the "cleared" cart still printed `{ shoe: … }`. `state` is a local parameter; rebinding it changes nothing Immer can see.
*The correct model* — return the replacement: `cleared: () => initialState`.

**"To be safe, I'll mutate the draft and also return the new state."**
*Why it seems right* — returning the state is what reducers did before Immer.
*Why it is wrong* —

```js
// WRONG — mutates the draft AND returns a new value
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: {}, coupon: null },
  reducers: {
    couponApplied: (state, action) => {
      state.coupon = action.payload;
      return { ...state, items: {} };
    },
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
try {
  store.dispatch(cartSlice.actions.couponApplied("SAVE10"));
} catch (err) {
  console.log(err.message);
}
```

```text
[Immer] An immer producer returned a new value *and* modified its draft. Either return …
```

*The correct model* — pick one per case: mutate and return nothing, or leave the draft alone and return a whole new value.

**"I'll store the cart total so I don't have to recompute it."**
*Why it seems right* — computing on every render feels wasteful.
*Why it is wrong* — every reducer that touches `items` now has to keep `total` in step, and one will forget:

```js
// WRONG — stores a value that can be computed from other state
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: {}, total: 0 },
  reducers: {
    itemAdded: (state, action) => {
      const { id, price } = action.payload;
      state.items[id] = { id, price, qty: 1 };
      state.total += price;
    },
    itemRemoved: (state, action) => {
      delete state.items[action.payload];
    },
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
store.dispatch(cartSlice.actions.itemAdded({ id: "shoe", price: 999 }));
store.dispatch(cartSlice.actions.itemRemoved("shoe"));
console.log(store.getState().cart);
```

```text
{ items: {}, total: 999 }
```

*The correct model* — an empty cart charging ₹999. Derive `total` with a memoized selector (Idea 7); it is recomputed only when `items` changes, so the "waste" is one reduce per cart change.

**"A selector that filters or maps is fine; React will figure out nothing changed."**
*Why it seems right* — the values are identical.
*Why it is wrong* — `useSelector` compares references, not values; Level 2 showed `itemList  new -> re-render` after an unrelated action.
*The correct model* — return values that already live in the store, or primitives, or wrap the computation in `createSelector` (or pass `shallowEqual` / use `useShallow` in Zustand).

**"Zustand's `set` deep-merges like a config object."**
*Why it seems right* — `set({ items })` kept the other top-level keys.
*Why it is wrong* — the Zustand run above: `setState({ user: { name: "Ravi" } })` produced `{ name: 'Ravi' }`, and `city` was lost.
*The correct model* — `set` merges the top level only. For nested data, spread each level yourself: `set((s) => ({ user: { ...s.user, name: "Ravi" } }))`.

**"I can keep a `Date`, a `Map` or a class instance in the store."**
*Why it seems right* — JavaScript allows it, and it does get stored.
*Why it is wrong* — RTK's development check complains, because actions and state are meant to be plain data you can log, replay and persist. Dispatching `new Date(0)` into a slice and then checking `instanceof Date` printed (shortened):

```text
A non-serializable value was detected in an action, in the path: `payload`. Value: 1970-…
…
A non-serializable value was detected in the state, in the path: `cart.addedAt`. Value: …
…
still stored: true
```

*The correct model* — store the serializable form (`date.toISOString()` or a timestamp number) and convert it in a selector or in the component. The check is development-only (Variants & Environment Differences), so production stays silent while the bug stays.

**"Context is a lighter Redux."**
*Why it seems right* — Context + `useReducer` gives you a reducer and global access.
*Why it is wrong* — `Not run`: every consumer of a context re-renders whenever its `value` changes, with no per-field selection (see your React Context docs). Put a fast-changing cart in Context and every consumer re-renders on every quantity change.
*The correct model* — Context is a transport for a value; Redux and Zustand are stores with subscriptions and selective re-rendering. Use Context for slow-changing values; Idea 11 gives the full rule.

## Limits & Trade-offs

*(Idea 11)* **Which tool owns which state.** The choice is made per piece of state, not once per app:

| The state is… | Put it in | Why not the others |
| --- | --- | --- |
| Used by one component (modal open, input text) | `useState` / `useReducer` | A store adds indirection with no reader to share it with |
| Rarely changing, read widely (theme, locale, current user) | Context | Re-render-all is fine when the value almost never changes |
| Client-owned, changes often, read by far-apart components (cart, filters, kanban board) | A store: RTK or Zustand | Context would re-render every consumer on each change |
| A copy of server data (product list, order history) | A server-state cache: RTK Query or TanStack Query | A hand-written slice has to rebuild caching, refetching, deduping and staleness by hand |

**RTK vs Zustand for the store row:**

| Condition | Better choice |
| --- | --- |
| A large team, many features, one event must update several slices | RTK: one prescribed structure, `extraReducers`, DevTools action log |
| You also want server caching in the same tool | RTK, with RTK Query |
| Small shared state, a few stores, a small team or a prototype | Zustand: no Provider, least code |
| A codebase that already uses one | That one; mixing both doubles the patterns to learn |

**What RTK costs:** more concepts (actions, slices, thunks, middleware, Provider) and more indirection: a click becomes action → middleware → reducer → selector. **What Zustand costs:** fewer rules, so structure is whatever each developer chooses; no Immer by default, so nested updates are hand-spread; and no built-in "one event, many slices".

**Verdict:** both are the same idea: one external store, immutable updates, and subscribers that compare selector results by reference. RTK adds a fixed structure and tooling that scale with team size; Zustand removes ceremony for smaller shared state. For a 2-YOE interview, knowing one deeply and stating this trade-off clearly matters more than which one you picked.

## Interview Notes

**How it opens:** "Have you used Redux? How does data flow?" or "Context vs Redux, when would you use which?" or, in a machine-coding round, "manage the board state for this kanban".

**Follow-ups, with the key idea of the reply:**

- *Why must reducers be pure?* Same action + same state must give the same result for replay, DevTools time travel and tests; side effects go to thunks/middleware (Idea 2, Idea 9).
- *How does RTK let you "mutate"?* Immer drafts record edits and produce a new immutable object with structural sharing; mutate or return, never both (Idea 4).
- *Why is my component re-rendering on every action?* The selector returns a new reference each time; `===` fails. Fix with `createSelector`, primitive results or `shallowEqual` (Idea 6, Idea 7).
- *Where do you keep the cart total?* Nowhere: derive it with a memoized selector (Idea 7).
- *How do you shape a list of products in the store?* Normalized: `{ ids, entities }` via `createEntityAdapter`, for `O(1)` updates and one copy per record (Idea 8).
- *How do you handle loading and errors?* `createAsyncThunk` + a `status` field per request, handled in `extraReducers` (Idea 9).
- *Why not just Context? Why not Zustand?* The ownership table in Limits & Trade-offs (Idea 10, Idea 11).
- *Where does server data go?* Into a query cache (RTK Query / TanStack Query), not a hand-written slice (Idea 11).

**Depth for 2 YOE product roles:** build a correct slice with selectors and an async thunk, explain re-renders through `===`, and defend a choice between Context, RTK and Zustand. Redux internals beyond a hand-written `createStore` (`practice.md` → B3) are rarely asked at this level.

**The two-minute version:** start with the fridge list (one store; notes, not pens; a fresh sheet each time). Then: actions describe what happened, pure reducers produce the next state, and in RTK `createSlice` + Immer let you write that as "mutations". Components subscribe through selectors and re-render only when the selected value changes by `===`, so derived data goes through `createSelector`, and records are stored by id. Async lives in thunks with pending/fulfilled/rejected. Zustand is the same subscribe-and-compare core without actions or a Provider. Choose per piece of state: local in `useState`, slow-changing in Context, shared client state in a store, server data in a query cache.
