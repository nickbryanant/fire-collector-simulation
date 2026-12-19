// Loads the path-finding algorithm (C compiled to WebAssembly, see wasm/).
declare const Module: any;

// Both arguments are pointers into WASM memory: (moves out, flattened map in).
export let pathFind: (moves: number, map: number) => void = () => {
  throw new Error("WASM not initialized");
};

// Resolves once the WASM runtime is ready. Calling _malloc or pathFind before
// that aborts, so the sketch only starts after this promise resolves.
export const initWasm = (): Promise<void> => {
  return new Promise((resolve, reject) => {
    if (typeof Module === "undefined") {
      reject("Module is undefined — make sure algo.js loaded first");
      return;
    }
    const ready = () => {
      pathFind = Module.cwrap("pathFind", null, ["number", "number"]);
      resolve();
    };
    if (Module.calledRun) {
      ready(); // Runtime already initialised
    } else {
      const previous = Module.onRuntimeInitialized;
      Module.onRuntimeInitialized = () => {
        previous?.();
        ready();
      };
    }
  });
};
