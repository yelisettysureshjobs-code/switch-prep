# React: Redux Toolkit vs Zustand — Practice

> **Track:** React · **Type:** concept · **Scheduled:** Week 8 · **Runtime:** Node v22.14.0, @reduxjs/toolkit 2.16.0, zustand 5.1.0 · **Generated:** 2026-12-07

## How to Use This File

Every answer, hint and solution is collapsed; open the smallest one you need. Warm-Up and Spot It are done from memory, with no editor. Build It is done in a blank file (`npm i @reduxjs/toolkit zustand`, then run with `node file.mjs`), timed where marked. Explain It Back is done out loud, following the "answer out loud, then compare" step of your study method. Log each attempt in your own notes file, in your own words. The lessons are in `deep-dive.md`; the summary is in `brief.md`.

## Warm-Up

### W1 — What the slice generated

```js
import { createSlice } from "@reduxjs/toolkit";

const wishlistSlice = createSlice({
  name: "wishlist",
  initialState: { ids: [] },
  reducers: {
    liked: (state, action) => {
      state.ids.push(action.payload);
    },
  },
});

const { liked } = wishlistSlice.actions;
console.log(liked.type);
console.log(liked("kurta"));
console.log(wishlistSlice.reducer(undefined, liked("kurta")));
```

<details>
<summary>Output and why</summary>

```text
wishlist/liked
{ type: 'wishlist/liked', payload: 'kurta' }
{ ids: [ 'kurta' ] }
```

`createSlice` builds the action type from `name + "/" + case name`, and an action creator that puts its argument in `payload` (#3). The reducer is an ordinary function: given `undefined` it starts from `initialState`, and the "push" runs on an Immer draft, so a new state object comes back (#4).

</details>

### W2 — Two ways to empty a cart

```js
import { createSlice } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: { shoe: { qty: 2 } }, coupon: null },
  reducers: {
    reset: (state) => {
      state = { items: {}, coupon: null };
    },
    emptied: () => ({ items: {}, coupon: null }),
  },
});

const { reset, emptied } = cartSlice.actions;
const s0 = cartSlice.reducer(undefined, { type: "@@init" });
const s1 = cartSlice.reducer(s0, reset());
const s2 = cartSlice.reducer(s1, emptied());
console.log(s1.items, s0 === s1);
console.log(s2.items, s1 === s2);
```

<details>
<summary>Output and why</summary>

```text
{ shoe: { qty: 2 } } true
{} false
```

`reset` only rebinds its local parameter; the draft was never touched, so Immer returns the *same* state (`s0 === s1` is `true`) and the shoe is still there. `emptied` returns a new value, which Immer uses as the next state (#4). Same reference means "nothing changed", and a different one means "changed" (#5).

</details>

### W3 — Which references survive

```js
import { createSlice, configureStore } from "@reduxjs/toolkit";

const cartSlice = createSlice({
  name: "cart",
  initialState: { items: { shoe: { qty: 1 }, cap: { qty: 1 } } },
  reducers: {
    qtyBumped: (state, action) => {
      state.items[action.payload].qty += 1;
    },
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
const a = store.getState().cart;
store.dispatch(cartSlice.actions.qtyBumped("shoe"));
const b = store.getState().cart;

console.log(a.items === b.items);
console.log(a.items.shoe === b.items.shoe);
console.log(a.items.cap === b.items.cap);
```

<details>
<summary>Output and why</summary>

```text
false
false
true
```

Structural sharing: every object on the path from the root to the change (`items`, `items.shoe`) is new; everything off that path (`items.cap`) is reused (#5). A component selecting `state.cart.items.cap` would not re-render (#6).

</details>

### W4 — Equal, or the same?

```js
import { createSelector } from "@reduxjs/toolkit";

const state1 = { cart: { items: [{ id: "shoe", qty: 2 }, { id: "cap", qty: 0 }] }, ui: { open: false } };
const state2 = { ...state1, ui: { open: true } };

const selectInStock = (state) => state.cart.items.filter((item) => item.qty > 0);
const selectInStockMemo = createSelector(
  [(state) => state.cart.items],
  (items) => items.filter((item) => item.qty > 0)
);
const selectCount = (state) => state.cart.items.length;

console.log(selectInStock(state1) === selectInStock(state2));
console.log(selectInStockMemo(state1) === selectInStockMemo(state2));
console.log(selectCount(state1) === selectCount(state2));
```

<details>
<summary>Output and why</summary>

```text
false
true
true
```

`state2` reuses `state1.cart`, as a reducer would. `filter` builds a new array on every call, so the plain selector fails `===` and a component using it would re-render (#6). The memoized one sees the same input (`state.cart.items`) and returns its cached array (#7). A number is compared by value, so `selectCount` is stable without memoization.

</details>

### W5 — Number the lines

Predict the order *and* the status values.

```js
import { createAsyncThunk, configureStore, createSlice } from "@reduxjs/toolkit";

const loadCart = createAsyncThunk("cart/load", async () => {
  console.log("2. payload creator starts");
  await null;
  console.log("4. payload creator resumes");
  return ["shoe"];
});

const cartSlice = createSlice({
  name: "cart",
  initialState: { status: "idle" },
  reducers: {},
  extraReducers: (builder) => {
    builder
      .addCase(loadCart.pending, (state) => {
        state.status = "loading";
      })
      .addCase(loadCart.fulfilled, (state) => {
        state.status = "done";
      });
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
console.log("1. before dispatch:", store.getState().cart.status);
const promise = store.dispatch(loadCart());
console.log("3. after dispatch:", store.getState().cart.status);
await promise;
console.log("5. after await:", store.getState().cart.status);
```

<details>
<summary>Output and why</summary>

```text
1. before dispatch: idle
2. payload creator starts
3. after dispatch: loading
4. payload creator resumes
5. after await: done
```

The numbers in the strings are the real order (run three times, identical). `dispatch(thunk)` synchronously dispatches `pending` and starts the payload creator, which runs up to its first `await`; only then does `dispatch` return, with the status already `loading`. The rest of the payload creator runs as a microtask (see your promises notes), then `fulfilled` is dispatched and the returned promise resolves (#9).

</details>

### W6 — Two `setState` calls

```js
import { createStore } from "zustand/vanilla";

const store = createStore(() => ({
  filters: { size: "M", color: "red" },
  sort: "price",
}));

store.setState({ sort: "rating" });
console.log(store.getState());

store.setState({ filters: { size: "L" } });
console.log(store.getState());
```

<details>
<summary>Output and why</summary>

```text
{ filters: { size: 'M', color: 'red' }, sort: 'rating' }
{ filters: { size: 'L' }, sort: 'rating' }
```

Zustand's `set`/`setState` merges only the top level: `sort` changed and `filters` survived. In the second call the value for `filters` *replaces* the old object, so `color` is lost. To keep it, write `setState((s) => ({ filters: { ...s.filters, size: "L" } }))` (#10).

</details>

## Spot It

### S1 — The laggy search box

A product listing page has a search box that dispatches `search/queryChanged` on every keystroke. Profiling shows `ProductGrid`, `FilterChips` and `CartDrawer` all re-rendering on every key, although none of them use the query. `CartDrawer` does `useSelector((s) => s.cart.ids.map((id) => s.cart.entities[id]))`. What is going on?

<details>
<summary>Answer</summary>

The selectors return a newly built array on every dispatch, so `useSelector`'s `===` check always fails and the component re-renders on every action in the app, including keystrokes (#6). Fix: a memoized selector (`createSelector`, or the entity adapter's `selectAll`) that only rebuilds when `ids`/`entities` change (#7).

</details>

### S2 — The ghost ₹999

QA reports: "Removed the only item from the bag; the drawer says empty but Checkout shows ₹999." The cart slice has fields `items` and `total`, and `itemAdded` does `state.total += price`.

<details>
<summary>Answer</summary>

Derived state was stored, and `itemRemoved` never updated it, so the two copies disagree (#7). Remove `total` from the state and compute it with a memoized selector over `items`; then no reducer can forget it.

</details>

### S3 — A crash outside the reducer

A developer writes this in a component's click handler: `const cart = store.getState().cart; cart.items[id].qty += 1;`. It throws `TypeError: Cannot assign to read only property 'qty'`. They say "but in the slice I do exactly this and it works".

<details>
<summary>Answer</summary>

In the slice, `state` is an Immer draft, which exists only inside a reducer while it runs. Outside, the state is the real, frozen object (#4). Dispatch an action (`qtyChanged`) instead of editing the store's state.

</details>

### S4 — "Should we add Redux for this?"

A team stores the current theme (`light`/`dark`) and the UI language in React Context. Both change maybe once per session; a dozen components read them. A new joiner proposes moving them to Redux Toolkit "because Context re-renders everything".

<details>
<summary>Answer</summary>

Not a store problem. Context re-rendering every consumer is fine when the value almost never changes, and a theme switch *should* re-render most of the UI anyway. Keep Context here; a store earns its cost when the shared state changes often and readers need different parts of it (#11).

</details>

### S5 — The hand-written product cache

A `productsSlice` stores `/products` responses, plus `status`, `lastFetchedAt`, a manual "refetch if older than 60 s" check, and code to avoid two identical requests in flight. Bugs keep appearing in the staleness logic.

<details>
<summary>Answer</summary>

This is server state: a copy of data the server owns. Caching, deduping, staleness and refetching are exactly what a server-state cache (RTK Query, TanStack Query) provides, so a hand-written slice keeps re-creating them badly (#11). Client-owned state (the cart before checkout, filters, UI) stays in slices.

</details>

### S6 — One dropdown, one global slice

A `uiSlice` holds `isSortMenuOpen`, read and written only by the `SortMenu` component. Every toggle dispatches an action, and the DevTools log is full of them.

<details>
<summary>Answer</summary>

State that only one component uses belongs in that component's `useState`. Putting it in the store adds an action, a reducer and a selector, and gains nothing, because no other component reads it (#1, #11).

</details>

## Build It

### B1 — Kanban board: the board slice

*Scheduled: Week 8 — "MC: kanban board with drag-drop" (this is its state layer) · Mode: from memory, blank file*

**Task.** Build a `board` slice for a two-column board (`todo`, `doing`) with three cards. Each card's data is stored once; each column keeps the order of its own cards. Reducers: `cardMoved({ cardId, toColumnId, toIndex })` (works within a column and across columns; an index past the end means "append") and `cardAdded({ id, title, columnId })`. Starting from `todo: c1,c2 | doing: c3`:

- move `c1` to `doing` at 0 → `todo: c2 | doing: c1,c3`
- move `c3` to `todo` at 99 → `todo: c2,c3 | doing: c1`
- moving a card must not create a new object for any card's data.

<details>
<summary>Hint 1 — where to look</summary>

Which piece of state does a drag actually change: the card, or something that refers to the card?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Normalize: `cards` by id, plus `columns[id].cardIds` arrays; a move is a remove-then-insert of an id between two arrays.

</details>

<details>
<summary>Solution</summary>

**Approach.** Cards live once in `cards`; columns hold only id arrays, so a move edits two arrays and never touches card data (#8). With an Immer draft, `splice` on the arrays is safe (#4), and the clamp handles out-of-range indexes.

```js
import { createSlice, configureStore } from "@reduxjs/toolkit";

const boardSlice = createSlice({
  name: "board",
  initialState: {
    cards: {
      c1: { id: "c1", title: "Write spec" },
      c2: { id: "c2", title: "Build slice" },
      c3: { id: "c3", title: "Ship" },
    },
    columns: {
      todo: { id: "todo", cardIds: ["c1", "c2"] },
      doing: { id: "doing", cardIds: ["c3"] },
    },
    columnOrder: ["todo", "doing"],
  },
  reducers: {
    cardMoved: (state, action) => {
      const { cardId, toColumnId, toIndex } = action.payload;
      const from = Object.values(state.columns).find((col) =>
        col.cardIds.includes(cardId)
      );
      if (!from) return;
      from.cardIds.splice(from.cardIds.indexOf(cardId), 1);
      const to = state.columns[toColumnId];
      const index = Math.max(0, Math.min(toIndex, to.cardIds.length));
      to.cardIds.splice(index, 0, cardId);
    },
    cardAdded: (state, action) => {
      const { id, title, columnId } = action.payload;
      state.cards[id] = { id, title };
      state.columns[columnId].cardIds.push(id);
    },
  },
});

const store = configureStore({ reducer: { board: boardSlice.reducer } });
const { cardMoved, cardAdded } = boardSlice.actions;
const show = () => {
  const { columns, columnOrder } = store.getState().board;
  console.log(columnOrder.map((id) => `${id}: ${columns[id].cardIds.join(",")}`).join(" | "));
};

const before = store.getState().board;
store.dispatch(cardMoved({ cardId: "c1", toColumnId: "doing", toIndex: 0 }));
show();
store.dispatch(cardMoved({ cardId: "c3", toColumnId: "todo", toIndex: 99 }));
show();
store.dispatch(cardMoved({ cardId: "c3", toColumnId: "todo", toIndex: 0 }));
show();
store.dispatch(cardAdded({ id: "c4", title: "Test", columnId: "todo" }));
show();
const after = store.getState().board;
console.log("cards object replaced:", before.cards !== after.cards);
console.log("c1 card kept:", before.cards.c1 === after.cards.c1);
```

```text
todo: c2 | doing: c1,c3
todo: c2,c3 | doing: c1
todo: c3,c2 | doing: c1
todo: c3,c2,c4 | doing: c1
cards object replaced: true
c1 card kept: true
```

**Edge cases handled.** Move across columns; index past the end (99 → append); reorder within one column (`c3` to index 0); unknown `cardId` (`return` with no change). `cards` is only replaced by `cardAdded`, and existing card objects are kept (`c1 card kept: true`).

**Uses ideas:** #3, #4, #8

</details>

### B2 — The cart slice, done properly

*Not on the plan as its own item — this is the "build a slice properly" of the topic title · Mode: from memory, blank file*

**Task.** Build a cart store with: items stored by id with an entity adapter; `itemAdded({ id, price })` (adding the same id again increases `qty`), `itemRemoved(id)`, `qtyChanged({ id, qty })` (a `qty` of 0 or less removes the item); a `fetchCart` async thunk with `status` and `error`; and selectors for items, status, total and count, where total and count are memoized. After fetching `[{ id: "shoe", price: 999, qty: 1 }]`, adding a shoe, adding a cap and setting the cap's qty to 0, you should see status `succeeded`, count `2`, total `1998`, and `selectCartTotal(state) === selectCartTotal(store.getState())` printing `true` when nothing has changed.

<details>
<summary>Hint 1 — where to look</summary>

Which of the values the UI shows are *facts*, and which can be computed from the facts?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Store items (normalized) and request status only; everything else is a `createSelector` over the adapter's `selectAll`.

</details>

<details>
<summary>Solution</summary>

**Approach.** `createEntityAdapter` provides the normalized shape and its reducers (#8); a `status`/`error` pair handled in `extraReducers` tracks the request (#9); total and count are derived with memoized selectors, never stored (#7).

```js
import {
  createSlice,
  createAsyncThunk,
  createEntityAdapter,
  createSelector,
  configureStore,
} from "@reduxjs/toolkit";

const fakeApi = {
  getCart: () =>
    new Promise((resolve) =>
      setTimeout(() => resolve([{ id: "shoe", price: 999, qty: 1 }]), 20)
    ),
};

export const fetchCart = createAsyncThunk("cart/fetch", () => fakeApi.getCart());

const itemsAdapter = createEntityAdapter();

const cartSlice = createSlice({
  name: "cart",
  initialState: itemsAdapter.getInitialState({ status: "idle", error: null }),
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
      if (qty <= 0) itemsAdapter.removeOne(state, id);
      else itemsAdapter.updateOne(state, { id, changes: { qty } });
    },
  },
  extraReducers: (builder) => {
    builder
      .addCase(fetchCart.pending, (state) => {
        state.status = "loading";
        state.error = null;
      })
      .addCase(fetchCart.fulfilled, (state, action) => {
        state.status = "succeeded";
        itemsAdapter.setAll(state, action.payload);
      })
      .addCase(fetchCart.rejected, (state, action) => {
        state.status = "failed";
        state.error = action.error.message;
      });
  },
});

export const { itemAdded, itemRemoved, qtyChanged } = cartSlice.actions;

const selectCart = (state) => state.cart;
export const { selectAll: selectCartItems, selectById: selectCartItem } =
  itemsAdapter.getSelectors(selectCart);
export const selectCartStatus = (state) => state.cart.status;
export const selectCartTotal = createSelector([selectCartItems], (items) =>
  items.reduce((sum, item) => sum + item.price * item.qty, 0)
);
export const selectCartCount = createSelector([selectCartItems], (items) =>
  items.reduce((sum, item) => sum + item.qty, 0)
);

const store = configureStore({ reducer: { cart: cartSlice.reducer } });

await store.dispatch(fetchCart());
store.dispatch(itemAdded({ id: "shoe", price: 999 }));
store.dispatch(itemAdded({ id: "cap", price: 299 }));
store.dispatch(qtyChanged({ id: "cap", qty: 0 }));
const state = store.getState();
console.log(selectCartStatus(state), selectCartCount(state), selectCartTotal(state));
console.log(selectCartItems(state));
console.log(selectCartTotal(state) === selectCartTotal(store.getState()));
```

```text
succeeded 2 1998
[ { id: 'shoe', price: 999, qty: 2 } ]
true
```

**Edge cases handled.** Adding an id twice increases `qty`; `qty` of 0 removes the line; the fetch replaces the items (`setAll`) instead of appending duplicates; the status is set on `pending`, `fulfilled` and `rejected`, and `error` is cleared on retry.

**Uses ideas:** #2, #3, #7, #8, #9

</details>

### B3 — Redux's `createStore`, from scratch

*Not on the plan; a common "implement it" ask alongside your Week 4–5 polyfills · Mode: from memory, timed — 20 minutes*

**Task.** Write `createStore(reducer, initialState)` returning `{ getState, dispatch, subscribe }`. `subscribe(listener)` returns an `unsubscribe` function. Listeners run after every dispatch. A reducer may not dispatch while it runs. The store initializes itself by dispatching an internal action. With a counter reducer: two increments print `count: 1`, `count: 2`; after unsubscribing, a third increment prints nothing, and `getState().count` is `3`.

<details>
<summary>Hint 1 — where to look</summary>

What does the store need to remember between calls, and which of those things does `subscribe` give back control over?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

A closure holds `state` and a listener list; `dispatch` replaces `state` with `reducer(state, action)` and then calls a *copy* of the list.

</details>

<details>
<summary>Solution</summary>

**Approach.** A closure (see your closures notes) keeps `state` and `listeners` private. `dispatch` is the only way `state` changes (#1). The reducer is trusted to be pure and to return the same reference for actions it ignores (#2). Iterating a copy of the listener array means a listener that unsubscribes during the loop does not skip its neighbour.

```js
const createStore = (reducer, initialState) => {
  let state = initialState;
  let listeners = [];
  let dispatching = false;

  const getState = () => state;

  const subscribe = (listener) => {
    listeners.push(listener);
    return () => {
      listeners = listeners.filter((l) => l !== listener);
    };
  };

  const dispatch = (action) => {
    if (dispatching) throw new Error("Reducers may not dispatch actions.");
    dispatching = true;
    try {
      state = reducer(state, action);
    } finally {
      dispatching = false;
    }
    listeners.slice().forEach((listener) => listener());
    return action;
  };

  dispatch({ type: "@@init" });
  return { getState, dispatch, subscribe };
};

const counter = (state = { count: 0 }, action) => {
  switch (action.type) {
    case "counter/incremented":
      return { ...state, count: state.count + 1 };
    default:
      return state;
  }
};

const store = createStore(counter);
const unsubscribe = store.subscribe(() => console.log("count:", store.getState().count));
store.dispatch({ type: "counter/incremented" });
store.dispatch({ type: "counter/incremented" });
unsubscribe();
store.dispatch({ type: "counter/incremented" });
console.log("final:", store.getState().count);
const s = store.getState();
store.dispatch({ type: "unknown" });
console.log("unknown action keeps reference:", s === store.getState());
```

```text
count: 1
count: 2
final: 3
unknown action keeps reference: true
```

**Edge cases handled.** Initial state comes from the reducer's default when none is passed (`@@init`); unsubscribe; an action no reducer handles keeps the same reference; dispatching from inside a reducer throws; the `finally` resets the flag even if the reducer throws.

**Uses ideas:** #1, #2, #5

</details>

### B4 — The same cart in Zustand

*Not on the plan; the "pick one" comparison · Mode: from memory, blank file*

**Task.** Rebuild B2's behaviour with `zustand/vanilla`: `items` keyed by id, `status`, and the functions `itemAdded(id, price)`, `itemRemoved(id)` and `fetchCart()` living in the store; the total is a selector *outside* the store. After `fetchCart()`, adding a shoe, adding a cap and removing the cap, print the status, the item ids and the total: `succeeded [ 'shoe' ] 1998`.

<details>
<summary>Hint 1 — where to look</summary>

With no reducers and no Immer, what does each function have to hand to `set`?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

`set((state) => ({ items: { ...state.items, … } }))`: return only the changed top-level key, built immutably by hand.

</details>

<details>
<summary>Solution</summary>

**Approach.** The functions live in the store and call `set` with a new `items` object; `set` merges that top-level key (#10). Async is just an `async` function that calls `set` before and after the await. The total stays derived (#7).

```js
import { createStore } from "zustand/vanilla";

const fakeApi = {
  getCart: () =>
    new Promise((resolve) =>
      setTimeout(() => resolve([{ id: "shoe", price: 999, qty: 1 }]), 20)
    ),
};

const cartStore = createStore((set, get) => ({
  items: {},
  status: "idle",
  itemAdded: (id, price) =>
    set((state) => {
      const item = state.items[id];
      const qty = item ? item.qty + 1 : 1;
      return { items: { ...state.items, [id]: { id, price, qty } } };
    }),
  itemRemoved: (id) =>
    set((state) => {
      const { [id]: _removed, ...rest } = state.items;
      return { items: rest };
    }),
  fetchCart: async () => {
    set({ status: "loading" });
    try {
      const list = await fakeApi.getCart();
      set({ status: "succeeded", items: Object.fromEntries(list.map((i) => [i.id, i])) });
    } catch (err) {
      set({ status: "failed" });
    }
  },
}));

const selectTotal = (state) =>
  Object.values(state.items).reduce((sum, item) => sum + item.price * item.qty, 0);

await cartStore.getState().fetchCart();
cartStore.getState().itemAdded("shoe", 999);
cartStore.getState().itemAdded("cap", 299);
cartStore.getState().itemRemoved("cap");
const state = cartStore.getState();
console.log(state.status, Object.keys(state.items), selectTotal(state));
```

```text
succeeded [ 'shoe' ] 1998
```

**Edge cases handled.** Repeat adds increase `qty`; removal uses rest-destructuring, so the old `items` object is never mutated; a failed fetch sets `failed`. Compare the line count with B2: there is less code, and also no `extraReducers`, no DevTools log by default and no Immer.

**Uses ideas:** #7, #10

</details>

### B5 — Optimistic remove with rollback

*Scheduled: Week 12 — "Project: cart + optimistic UI with rollback" · Mode: from memory, blank file*

**Task.** A thunk `removeOnServer(item)` that removes the line from the cart **immediately**, before the server answers. If the server rejects, put the line back exactly as it was and set `error`. Use a fake server that rejects for `"cap"` and accepts everything else. Starting with a shoe and a cap, and removing each in turn, print the ids right after `dispatch` and after the server answers:

```text
shoe: right after dispatch -> cap
shoe: after server     -> cap | null
cap: right after dispatch -> (none)
cap: after server     -> cap | could not remove cap
```

<details>
<summary>Hint 1 — where to look</summary>

Which of the thunk's three actions is dispatched before the server answers, and what does every one of them carry about the call that started it?

</details>

<details>
<summary>Hint 2 — the key idea</summary>

Remove in `pending`, restore in `rejected`, both reading the item from `action.meta.arg` (the argument the thunk was called with).

</details>

<details>
<summary>Solution</summary>

**Approach.** `pending` is dispatched synchronously inside `dispatch`, so removing there makes the UI update before any network wait (#9). Every lifecycle action carries the original argument in `meta.arg`; passing the whole item means `rejected` can restore it without a second copy in state.

```js
import { createSlice, createAsyncThunk, configureStore } from "@reduxjs/toolkit";

const removeOnServer = createAsyncThunk("cart/removeOnServer", (item) =>
  new Promise((resolve, reject) =>
    setTimeout(() => (item.id === "cap" ? reject(new Error("409")) : resolve(item.id)), 20)
  )
);

const cartSlice = createSlice({
  name: "cart",
  initialState: {
    items: {
      shoe: { id: "shoe", price: 999, qty: 1 },
      cap: { id: "cap", price: 299, qty: 1 },
    },
    error: null,
  },
  reducers: {},
  extraReducers: (builder) => {
    builder
      .addCase(removeOnServer.pending, (state, action) => {
        delete state.items[action.meta.arg.id];
      })
      .addCase(removeOnServer.rejected, (state, action) => {
        const item = action.meta.arg;
        state.items[item.id] = item;
        state.error = `could not remove ${item.id}`;
      });
  },
});

const store = configureStore({ reducer: { cart: cartSlice.reducer } });
const ids = () => Object.keys(store.getState().cart.items).join(",") || "(none)";

for (const id of ["shoe", "cap"]) {
  const item = store.getState().cart.items[id];
  const pending = store.dispatch(removeOnServer(item));
  console.log(`${id}: right after dispatch ->`, ids());
  await pending;
  console.log(`${id}: after server     ->`, ids(), "|", store.getState().cart.error);
}
```

```text
shoe: right after dispatch -> cap
shoe: after server     -> cap | null
cap: right after dispatch -> (none)
cap: after server     -> cap | could not remove cap
```

(Run three times; identical.)

**Edge cases handled.** A successful remove needs no `fulfilled` case, because the state is already right; rollback restores the exact object (same price and qty); the error is shown in state for the UI. *Not handled, worth naming in an interview:* the restored line goes back at the end of the key order, not its old position (an `{ ids, entities }` shape would need the old index stored too); retry and a toast are UI decisions beyond this slice.

**Uses ideas:** #4, #9

</details>

## Self-Check Questions

### Q1 — Why actions?

Why does Redux make you dispatch an object describing what happened, instead of calling `setCart(newCart)`?

<details>
<summary>Answer</summary>

Every change then goes through one doorway, as data. That makes each change loggable and replayable (DevTools time travel), lets middleware see and react to it, and lets several slices respond to the same event (`extraReducers`). A setter call says *what to write*, while an action says *what happened*, and each part of the state decides what that means for it (#1).

</details>

### Q2 — Pure, or not?

Which of these makes a reducer impure, and what breaks: (a) `state.items[id] = …` on an Immer draft, (b) `state.addedAt = Date.now()`, (c) `localStorage.setItem("cart", …)`?

<details>
<summary>Answer</summary>

(a) is fine: it is a recorded draft edit, and Immer produces a new object. (b) is impure: the same action gives a different state on replay; put the timestamp in the action's payload instead (a `prepare` callback or the caller). (c) is a side effect: it belongs in middleware or a store subscriber. Purity is what makes replays and tests give the same answer (#2).

</details>

### Q3 — Why copy only the path?

Why doesn't RTK deep-clone the whole state on each update, and what would break for `useSelector` if it did?

<details>
<summary>Answer</summary>

Cloning everything costs time proportional to the whole state, and worse, it would give *every* object a new reference. Then every selector returning a store object would fail `===`, and every connected component would re-render on every action. Structural sharing keeps unchanged parts identical so "same reference = unchanged" stays true (#5, #6).

</details>

### Q4 — Return or mutate?

When should a case reducer *return* a value instead of editing the draft?

<details>
<summary>Answer</summary>

When replacing the whole slice state (reset, set to a server response) or when the slice state is a primitive (a number, a string), which can't be edited in place. Otherwise editing the draft is shorter. Never both in one case: Immer throws (#4).

</details>

### Q5 — The memo that never hits

`createSelector([(s) => s.cart.ids.map((id) => s.cart.entities[id])], (items) => items.filter(inStock))`. Does it memoize? Why?

<details>
<summary>Answer</summary>

No. The input selector itself builds a new array on every call, so the cache's `===` input check always fails and the result function always re-runs, returning a new array. Input selectors must return references that already live in state (here `s.cart.ids` and `s.cart.entities`), and the mapping belongs in the result function (#7).

</details>

### Q6 — Why by id?

Give two concrete costs of storing cart lines as an array instead of `{ ids, entities }`.

<details>
<summary>Answer</summary>

Every update by id is a linear search (`O(n)`) instead of a direct lookup. And if the same product also appears elsewhere (wishlist, recently viewed), the copies can disagree after one is updated. Normalizing stores each record once, and `ids` keeps the order (#8).

</details>

### Q7 — Why a status field?

Why keep `status: "idle" | "loading" | "succeeded" | "failed"` when you could check `items.length`?

<details>
<summary>Answer</summary>

`items.length === 0` is true for "never loaded", "loading", "loaded but empty" and "failed", which are four different screens (nothing, spinner, empty state, error with retry). The status records what *happened*, which cannot be derived from the data. It is updated by the thunk's lifecycle actions (#9).

</details>

### Q8 — What if Zustand deep-merged?

Zustand's `set` merges only the top level. What would go wrong if it deep-merged instead?

<details>
<summary>Answer</summary>

You could no longer *remove* a nested key or replace a nested object (a deep merge keeps old keys), and every `set` would have to walk and copy the whole tree. A one-level merge keeps `set` cheap and predictable: spread nested levels yourself when you mean to keep them (#10).

</details>

### Q9 — Four kinds of state

Place each in `useState`, Context, a store or a server cache, with one reason: the cart; the size-chart modal's open flag; the logged-in user's name; the product search results.

<details>
<summary>Answer</summary>

Cart: a store, because it is client-owned, changes often and is read far apart. Modal flag: `useState`, because one component uses it. User name: Context (or the store if it already exists), because it rarely changes and is read widely. Search results: a server cache, because the server owns that data and caching or staleness is the hard part (#11).

</details>

### Q10 — What if dispatch were async?

Suppose `dispatch` queued the reducer to run later. Name one thing in this topic that would break.

<details>
<summary>Answer</summary>

Code that reads `getState()` right after `dispatch` (W5's "3. after dispatch: loading") would see stale state. And optimistic UI (B5) would no longer update before the network wait. Synchronous dispatch is why `pending` can show a spinner on the very next render (#5, #9).

</details>

## Explain It Back

### E1 — Two minutes, from the analogy

Explain Redux Toolkit to a teammate who has only used `useState`, starting from the fridge list.

<details>
<summary>Rubric — a complete answer makes these points</summary>

- One store holds shared state; nobody edits it, changes go in as actions (notes) (#1).
- A pure reducer (list keeper) makes the next state; `createSlice` generates the actions and reducer, and Immer lets you write it as edits (#2, #3, #4).
- Every change makes a new object along the changed path and reuses the rest (#5).
- Components read through selectors and re-render only when the result changes by `===` (#6).
- Derived values come from memoized selectors; async goes in thunks with a status (#7, #9).
- Where the analogy breaks: copies are cheap because of sharing; the store pushes notifications.

</details>

### E2 — Design before code

Before writing the kanban board (B1), walk the interviewer through your state design: what is stored, where, and what is derived.

<details>
<summary>Rubric — a complete answer makes these points</summary>

- Cards stored once by id; columns hold ordered id arrays (normalized) (#8).
- A drag is one action (`cardMoved`) that changes two arrays and no card data (#3).
- Derived values (card count per column, "is empty") are selectors, not stored fields (#7).
- Drag-in-progress state (what is being hovered) stays in component state, not the store (#11).
- Components select one column's ids or one card by id, so a move re-renders only the two affected columns (#6).
- Persistence and server sync would come later, as a thunk (#9).

</details>

### E3 — "Why not Zustand? Why not just Context?"

Your interviewer asks why you chose Redux Toolkit for the cart. Answer, and say when you would have chosen each alternative.

<details>
<summary>Rubric — a complete answer makes these points</summary>

- Context passes a value; every consumer re-renders on change, which is fine for theme or locale and wrong for a fast-changing cart (#11).
- Zustand is the same model (one store, `===` selectors) with no actions, reducers or Provider; it is the better pick for small shared state or a small team (#10).
- RTK pays off with many features and people: a fixed structure, one event updating several slices, DevTools, and RTK Query for server data (#11).
- Server data goes in a query cache either way (#11).
- A neutral close: either store is defensible; what matters is the reasoning, applied per piece of state.

</details>
