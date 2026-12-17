import { useState, useEffect } from "react";
import {
  keyFor,
  readBoard,
  change,
  add,
  edit,
  merge,
  wakeConfig,
} from "./tasks.mjs";
import { verdict } from "./supergoal.mjs";
import "./tasks.css";

export default function Tasks({
  backend,
  cwd,
  id,
  model,
  level,
  mode,
  supergoals,
  rows,
  busy,
  steps,
}) {
  const key = keyFor(backend, cwd);
  const [board, set] = useState(() => readBoard(key)),
    [parent, parentTo] = useState(null),
    [title, type] = useState(""),
    [error, warn] = useState(""),
    [closed, fold] = useState({}),
    [hide, filter] = useState(false);
  useEffect(() => {
    const refresh = () => set(readBoard(key));
    window.addEventListener("uad-board", refresh);
    window.addEventListener("storage", refresh);
    refresh();
    return () => {
      window.removeEventListener("uad-board", refresh);
      window.removeEventListener("storage", refresh);
    };
  }, [key]);
  const { items, enabled } = board;
  function save(fn) {
    try {
      change(key, fn);
      warn("");
    } catch {
      warn("Could not save board");
    }
  }
  const update = (fn) => save((b) => ({ ...b, items: fn(b.items) }));
  const latest = rows.findLast(
    (r) => r.role === "assistant" && !r.live && !r.error,
  );
  const wait = latest && verdict(latest);
  const [marker, mark] = useState(wait?.marker || ""),
    [delay, time] = useState(wait?.minutes || 30),
    [goal, describe] = useState(
      "Verify the background job in this conversation, summarize results and report any failures.",
    );
  const existing =
    id && supergoals.goals.find((g) => g.id === id && g.state !== "done");
  const done = items.filter((t) => t.state === "done").length;
  const sub = items.find((t) => t.id === parent);
  function tree(p) {
    return items
      .filter((t) => t.parent === p && (!hide || t.state !== "done"))
      .map((t) => {
        const kids = items.filter((c) => c.parent === t.id),
          locked = kids.some((c) => c.state !== "done");
        return (
          <li key={t.id}>
            <div className="taskLine">
              {kids.length > 0 && (
                <button
                  aria-label={"Toggle " + t.title}
                  onClick={() => fold({ ...closed, [t.id]: !closed[t.id] })}
                >
                  {closed[t.id] ? "▸" : "▾"}
                </button>
              )}
              <span className={t.state}>
                {t.title}
                {kids.length > 0 && (
                  <small>
                    {" "}
                    {kids.filter((c) => c.state === "done").length}/
                    {kids.length}
                  </small>
                )}
              </span>
              <select
                aria-label={"Status: " + t.title}
                value={t.state}
                onChange={(e) => update((a) => edit(a, t.id, e.target.value))}
              >
                <option value="open">To do</option>
                <option value="active">Doing</option>
                <option value="blocked">Blocked</option>
                <option disabled={locked} value="done">
                  Done
                </option>
              </select>
              <button
                title="Add subtask"
                onClick={() => {
                  parentTo(t.id);
                  fold({ ...closed, [t.id]: false });
                }}
              >
                +
              </button>
              <button
                title="Remove task"
                onClick={() => {
                  if (
                    !kids.length ||
                    window.confirm("Remove task and its subtasks?")
                  )
                    update((a) => edit(a, t.id, "remove"));
                }}
              >
                ×
              </button>
            </div>
            {!closed[t.id] && kids.length > 0 && <ul>{tree(t.id)}</ul>}
          </li>
        );
      });
  }
  return (
    <section className="taskBoard">
      <div className="sectionLabel">
        Project tasks · {done}/{items.length}
      </div>
      <small>{cwd}</small>
      {busy && <p role="status">Now · {steps?.at(-1)?.name || "Thinking…"}</p>}
      <label>
        <input
          type="checkbox"
          checked={enabled}
          onChange={() => save((b) => ({ ...b, enabled: !b.enabled }))}
        />{" "}
        Share checklist with agent & sync replies
      </label>
      <small>
        Shared across chats in this folder. Completed work stays until removed.
        Tasks don’t launch runs.
      </small>
      <form
        onSubmit={(e) => {
          e.preventDefault();
          if (title.trim()) {
            update((a) => add(a, sub?.id || null, title));
            type("");
            parentTo(null);
          }
        }}
      >
        {sub && (
          <button type="button" onClick={() => parentTo(null)}>
            Under {sub.title} ×
          </button>
        )}
        <div className="taskLine">
          <input
            placeholder={sub ? "New subtask" : "New task"}
            maxLength={180}
            value={title}
            onChange={(e) => type(e.target.value)}
          />
          <button disabled={!title.trim() || items.length >= 1000}>Add</button>
        </div>
      </form>
      {latest?.body && /^\s*[-*] \[[ xX>!]\] /m.test(latest.body) && (
        <button onClick={() => update((a) => merge(a, latest.body))}>
          Import latest checklist
        </button>
      )}
      {done > 0 && (
        <button onClick={() => filter(!hide)}>
          {hide ? "Show completed" : "Hide completed"}
        </button>
      )}
      <ul>{tree(null)}</ul>
      <div className="sectionLabel">Wake once · this chat</div>
      {!id ? (
        <small>Send a message first.</small>
      ) : existing ? (
        <>
          <p>
            {existing.state} · {existing.goal}
          </p>
          {existing.wakeAt && (
            <small>{new Date(existing.wakeAt).toLocaleString()}</small>
          )}
          {existing.oneShot && existing.state !== "running" && (
            <button onClick={() => supergoals.remove(existing.key)}>
              Cancel wake
            </button>
          )}
        </>
      ) : (
        <form
          onSubmit={(e) => {
            e.preventDefault();
            try {
              supergoals.start(
                wakeConfig({
                  id,
                  cwd,
                  model,
                  level,
                  mode,
                  minutes: Number(delay),
                  marker: marker.trim(),
                  goal,
                }),
              );
              warn("");
            } catch (err) {
              warn(err.message);
            }
          }}
        >
          <textarea
            aria-label="Follow-up"
            value={goal}
            onChange={(e) => describe(e.target.value)}
          />
          <label>
            In minutes (or earlier on marker)
            <input
              type="number"
              min="1"
              max="720"
              required
              value={delay}
              onChange={(e) => time(e.target.value)}
            />
          </label>
          <input
            placeholder="Optional .uad-ready-abcdef"
            aria-label="Completion marker"
            value={marker}
            onChange={(e) => mark(e.target.value)}
          />
          {wait?.marker && (
            <button
              type="button"
              onClick={() => {
                mark(wait.marker);
                time(wait.minutes);
              }}
            >
              Use latest completion signal
            </button>
          )}
          <small>
            One {mode} turn with {model}. Uses quota. Keep UAD running. Job must
            create the marker in this folder on exit; otherwise the timer
            applies.
          </small>
          <button disabled={busy || !model || !["code", "plan"].includes(mode)}>
            Schedule wake
          </button>
        </form>
      )}
      {error && <p role="alert">{error}</p>}
    </section>
  );
}
