import init from "./wasm/add.js";

const add = (await init({})).cwrap("add", "number", ["number", "number"]);

const inputA = document.querySelector("#input-a");
const inputB = document.querySelector("#input-b");
const result = document.querySelector("#result");

function refresh() {
  const a = Number(inputA.value) || 0;
  const b = Number(inputB.value) || 0;
  result.textContent = String(add(a, b));
}

document.querySelector("#add").addEventListener("click", refresh);
inputA.addEventListener("input", refresh);
inputB.addEventListener("input", refresh);
refresh();
