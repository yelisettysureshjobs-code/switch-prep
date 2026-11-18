function deepClone(params, seen = new WeakMap()) {
  // 1. Handle primitives and null (base case)
  if (params === null || typeof params !== "object") {
    return params;
  }

  // 2. Cyclic reference check & registration
  if (seen.has(params)) {
    throw new Error("cyclic reference detected");
  }
  seen.set(params, true); // Must be set BEFORE recursing

  // 3. Handle Special Built-in Types
  if (params instanceof Date) {
    return new Date(params.getTime());
  }

  if (params instanceof Map) {
    let result = new Map();
    params.forEach((value, key) => {
      // Deep clone the values (and optionally keys if they can be objects)
      result.set(key, deepClone(value, seen));
    });
    return result;
  }

  if (params instanceof Set) {
    let result = new Set();
    params.forEach((value) => {
      result.add(deepClone(value, seen));
    });
    return result;
  }

  // 4. Handle Arrays and Plain Objects
  let result = Array.isArray(params) ? [] : {};

  Object.keys(params).forEach((key) => {
    result[key] = deepClone(params[key], seen);
  });

  return result;
}
