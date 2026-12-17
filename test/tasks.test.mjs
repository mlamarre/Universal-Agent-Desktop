import test from "node:test";
import assert from "node:assert/strict";
import { keyFor, edit, merge, wakeConfig, withBoard } from "../ui/tasks.mjs";
import { plan, stopReason } from "../ui/supergoal.mjs";

test("nested updates preserve unrelated tasks and prevent false completion", () => {
  const text = "- [>] Build\n  - [ ] Check\n    - [!] Logs\n- [ ] Publish";
  const a = merge([], text);
  assert.equal(a.length, 4);
  assert.equal(a[2].parent, a[1].id);
  assert.deepEqual(merge(a, text), a);
  assert.equal(edit(a, a[0].id, "done"), a);
  const b = merge(a, "- [x] Build\n  - [x] Check\n    - [x] Logs");
  assert.deepEqual(
    b.map((t) => t.state),
    ["done", "done", "done", "open"],
  );
  assert.deepEqual(
    edit(b, b[2].id, "active").map((t) => t.state),
    ["open", "open", "active", "open"],
  );
  assert.deepEqual(edit(b, b[0].id, "remove"), [a[3]]);
  assert.deepEqual(merge([], "```\n- [x] Not a task\n```"), []);
});
test("board context opt-in, scoped by engine and folder", () => {
  const key = keyFor("a", "/b");
  globalThis.localStorage = {
    getItem: (k) =>
      k === key
        ? JSON.stringify({ enabled: true, items: merge([], "- [>] Probe") })
        : null,
  };
  try {
    const opts = { instructions: "original" };
    assert.match(withBoard(opts, key).instructions, /Probe/);
    assert.equal(withBoard(opts, keyFor("b", "/b")), opts);
    assert.equal(withBoard(opts, keyFor("a", "/c")), opts);
  } finally {
    delete globalThis.localStorage;
  }
});
test("wake requires a valid marker or timer; one turn even for WAIT", () => {
  const input = {
    id: "s",
    cwd: "/b",
    model: "m",
    level: "auto",
    mode: "plan",
    minutes: 10,
    goal: "check",
  };
  assert.throws(() => wakeConfig({ ...input, marker: "../outside" }));
  assert.throws(() => wakeConfig({ ...input, minutes: 0 }));
  const g = wakeConfig({ ...input, marker: ".uad-ready-abcd01" }, 10);
  assert.equal(g.resumeAt, 600010);
  assert.equal(g.last.marker, ".uad-ready-abcd01");
  assert.equal(stopReason(g), "");
  for (const kind of ["wait", "error", "continue", "limit"])
    assert.equal(plan({ ...g, round: 1 }, { kind, minutes: 3 }).state, "done");
});
