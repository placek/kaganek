const test = require("node:test");
const assert = require("node:assert");
const path = require("node:path");

test("add.wasm adds two numbers", async () => {
  const createModule = require(path.join(__dirname, "..", "build", "wasm", "add.js"));
  const mod = await createModule({});
  assert.equal(mod.ccall("add", "number", ["number", "number"], [2, 3]), 5);
  assert.equal(mod.ccall("add", "number", ["number", "number"], [-1, 1]), 0);
});
