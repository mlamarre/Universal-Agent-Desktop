# Changelog

## 0.2.14

- Context meter for Claude Code / Antigravity now reports the last request size instead of the turn-summed cache reads (fixes readings like 1.8M / 200k).
- Adaptive reasoning router: high effort for planning, failures, loops and model `diagnose` hints; one level below baseline for execution; low after a green check, read-only steps and edits in economy mode.
- Right panel: Overview (context, live plan from checklists, activity or last run), Artifacts with image previews and Show in folder, per-file Changes with +/- counts.
- Built-in browser full-screen toggle (Esc exits).
- Removed the speed-tier pill beside the model picker; `/fast`, `/balanced`, `/deep` remain.
- `test/live-adaptive.mjs`: opt-in A/B of fixed vs Auto vs Auto+economy on a real bug-fix task.

## 0.2.12 · Reliable multi-message queue, Force Send interrupt & parallel local GPU teams

- **Reliable FIFO queuing & Force Send (`Ctrl+Enter` / `⚡ Now`)**: queue up to 8 follow-up messages (preserving original draft text and attached files cleanly across turns, model switches, and approval toggles); click **⚡ Force send** (or `Ctrl+Enter`, or **⚡ Now** on any queued item) to immediately interrupt the active turn and send in the same session; stopping or errors restore undrained queued drafts & files automatically instead of losing them.
- **Local models as first-class parallel subagents & teams**: enable **Local parallel team** in the Agents panel so local models can orchestrate up to 4 simultaneous local workers in isolated Git worktrees (`implement_parallel`) or multi-perspective parallel reviews (`consult`), mix freely with Claude Code / Antigravity, or be called directly by external CLI agents via `desktop/local-worker.mjs` (`lab_inventory(topic="local_team")`).

## 0.2.11 · Clipboard paste, smart file links, Antigravity vision, image gallery, Computer Use & external-tool recipes

- **Frictionless chat composer**: `Ctrl+V` pastes screenshots directly from the Windows clipboard (`clipboardImage` IPC + global paste listener); attaching, dropping, pasting, and queuing files now works while the assistant is still streaming.
- **Smart file link resolution**: clicking relative or bare filenames in chat (such as `` `review.mjs` ``) resolves cleanly inside the workspace (`findRelativeFile` bounded BFS) instead of showing raw Electron IPC errors.
- **Antigravity native vision**: Antigravity models (`agy`) accept attached images directly without switching models by saving attachments locally (`0o600`) and passing them to `read_file`.
- **Chat-wide Image Lightbox Gallery**: clicking any image in a chat opens a full lightbox with `←`/`→` switching across all chat images, thumbnail filmstrip, zoom (`+`/`-`), and Open / Show-in-folder actions.
- **Built-in Computer Use (`web_browse`) & verified simulation recipes (`lab_inventory(topic)`)**: headless Playwright browser with numbered `[#ref]` interactive clicking, typing, scrolling, native vision screenshots, and HTML→A4 PDF export; runtime-verified simulation recipes (XFoil `PLOP G F` + WSL `xfoil.exe` detection, Gmsh, CalculiX, OpenFOAM, code_aster, FEniCSx, PyMuPDF) + WSL Windows tool discovery (`23 → 65` tools) and fixed `youtube_read` `--no-simulate` subtitle extraction.

## 0.2.10 · Hard-task Arena fixes (subagents, small-model output guard & lean supervisor)

- **Headless CLI subagents unblocked**: `agy` worktree workers now pass `--dangerously-skip-permissions` and `--print-timeout` (fixing headless command stalls), `claude` worktree workers gain `Bash` for in-worktree verification, and partial worker edits on timeout are preserved with inline diffs instead of discarded.
- **Small-`maxTokens` local model guard**: models with `≤ 8192` output tokens (such as local Gufo 4096) receive a chunked-write guardrail and automatically step reasoning down (`output budget`) after a failed `write`/`edit` instead of escalating into an infinite `<think>` truncation loop.
- **Readable lean code & lighter supervisor**: `Token economy` preserves normal code indentation/newlines while keeping prose terse; `ask_supervisor` summarizes large `write`/`edit` payloads and passes `lean` flags (`32 KB` budget vs `96 KB`).

## 0.2.9 · Persistent Explorer goals, code shortcuts, rich media/YouTube & tiered long-context

- **Normal Goal & Persistent Explorer (`/goal`, `/explore`)**: choose between goal-directed rounds that finish cleanly on `DONE` or **Persistent Explorer ∞** which never stops on `DONE`, invents new plans, uses image vision/benchmarks/new mediums, and runs until paused, stopped, or stop time.
- **AI code shortcuts (`locate_symbol`, `project_map`)**: fast mtime-cached symbol definition, body extraction and caller lookup in 1 tool call instead of multi-step `find`/`grep`/`read`.
- **Rich mediums & YouTube (`youtube_read`)**: extracts **XLSX, PPTX, ODS, ODP, EPUB, RTF** alongside PDF/DOCX/ODT (CLI attachment budget raised to 220 KB via stdin streaming); `youtube_read` searches YouTube and reads video metadata, chapters and timestamped transcripts.
- **Upgraded auto-reasoning & 3-tier long-context decay**: multi-signal complexity scoring, loop-breaking escalation on repeated tool calls, green-test step-down, and 3-tier cold archiving (tool outputs, resolved errors, large `write`/`edit` payloads, old attachments & cold replies) with pinned fact anchors and 100% branch-reload `recall_output` recovery.

## 0.2.8 · One-click tier cycling, batch worktrees & universal CLI `/compact`

- **Universal `/compact`**: works across Pi models, Claude Code, and Antigravity — summarizes active CLI threads in-context into a Pi compaction checkpoint, resets the CLI conversation, and shows a 1-click `compact` chip in the readout once context reaches 72%.
- **Fluid controls**: 1-click `fast / balanced / deep` tier cycle pill next to the model selector, live `warm N` badge in the readout when persistent CLI processes are ready, and batch **Apply all** / **Release all** buttons in the Agents panel for parallel worker branches.

## 0.2.7 · Persistent warm CLI sessions, long-context archiving & tier presets

- **Persistent warm CLI pool** (`claude` & `agy` `--input-format stream-json`): keeps up to 3 active CLI processes warm across follow-up turns (3.2x faster Antigravity T2 at 1.4s, 1.6x faster Claude Haiku T2 at 1.3s), auto-evicts on config change or 5-min idle timeout, and tears down cleanly on `/hibernate` or exit.
- **Long-context write & attachment archiving**: folds large older `write` toolCall payloads and older attached PDF/DOCX/text blocks under context pressure while keeping user questions verbatim and every byte recoverable from the session branch via `recall_output`.
- **Fluidity shortcuts**: `/fast`, `/balanced`, `/deep` slash commands switch model + effort cleanly per provider; `/compact` now supports active Antigravity sessions via `agy conversations compact`.

## 0.2.6 · Fast tiered subagents, 1-click worktrees & CLI streaming

- **Fast tiered subagents (`consult`, `implement_parallel`)**: defaults to fast/low-cost workers in economy mode (`claude` Haiku + low effort, `agy` Hydrogen Low), supports up to 4 parallel workers, returns inline diffs immediately, and auto-prunes empty worktrees.
- **1-click / 1-tool worktree management**: inspect diffs inline, safely apply patches (`git apply --check` + untracked files), or release worker branches from the Agents panel or via `manage_worktree`.
- **CLI fluidity & token savings**: streams Antigravity prompts over stdin (`--input-format stream-json`, lifting the 26 KB Windows argument limit to 260 KB), enables `--disable-slash-commands` / `--exclude-dynamic-system-prompt-sections` in lean mode, fixes Antigravity `cacheRead` double-counting, and tightens auto-memory capture/recall to prevent cross-project boilerplate bleed.

## 0.2.5 · Hibernation & cache stability

- **Auto-hibernate** (**Connections → Auto-hibernate**, on by default, or `/hibernate` / `sleep` in the bottom readout): pauses decorative WebGL/canvas loops, clock re-renders, browser bounds polling and background quota checks while inactive or hidden; unloads idle local Swift/Gufo models after 8 minutes of inactivity; replaces continuous 1.5s Supergoal polling with exact-wake timers.
- **Prompt-cache preservation**: keeps system prompts byte-identical across turns by injecting newly-recalled memories at turn boundaries (deduplicated per session), preserves cache-hit ratios across Pi turns, omits repeated `<workspace-context>` on resumed Antigravity turns, and compacts Supergoal follow-up round prompts.

## 0.2.4 · Token economy

**Connections → Token economy** defaults on. It requests brief answers unless detail is needed, compact worker reports and scoped checks. With Compact tool history enabled on Pi models, long successful command and search outputs can be excerpted immediately. This may omit relevant lines. Original text as received from the tool stays in the session; `recall_output` supports exact `find`, offset and limit. Errors flagged by tools, images and user messages are not shortened by this layer. Use `implement_parallel.shared` for common constraints; repeated identical assignments to the same worker and folder are removed within a batch. External CLI providers still control their own internal context. Reproduce the synthetic character comparison with `node test/economy-bench.mjs`; real costs depend on provider caching, retrieval and task quality.

## 0.2.2 development build · adaptive context

- Choose **Auto** on a reasoning-capable Pi model. The first request uses the task heuristic. On later requests within the same run, successful inspection steps can lower effort; repeated tool errors raise it. The model can also mark a built-in tool call `next_phase: routine` or `diagnose` without making a separate routing request. Manual effort disables automatic phase changes. Vendor-managed CLI loops do not expose this control.
- **Connections → Compact tool history** controls a separate optimization for Pi Plan and Code. It abbreviates repeated or superseded large text results and trims older successful observations under pressure. Expensive rewrites are delayed when recent cache reuse exceeds 70%. The latest matching file read is the basis for reverse deltas. This changes only the model view, not the stored session, and never skips tool execution.
- `recall_output` pages original tool text from the current branch using a content ID. The archive is the existing Pi session, not a second database. It cannot recover output already truncated by a tool. Normal SDK context limits and compaction still apply. Avoid assuming an old read represents the current disk state.
- Live activity shows the request number and effort. The Agents usage panel reports tracked Pi requests and cumulative characters omitted; these are not billable-token or monetary savings. `node --test test/adaptive.test.mjs` runs offline checks and a synthetic comparison.

## What's new in 0.2.1

- **Auto effort:** use the reasoning menu to enable a local heuristic based on the request, attachments, recent failures and the model's supported levels. It does not change provider, and manual settings override it. No additional classification request is made.
- **Recovery:** when a local provider stops with no visible output, UAD can continue once in the same session with reduced thinking. A successful subscription CLI turn that only reports completed tools may use one additional summary request against your plan. Interrupted streams are reported rather than blindly replayed.
- **Preview:** Linux/WSL Code mode detects supported Playwright Chromium headless-shell installations and supplies a sandboxed screenshot command. No package installation is attempted by the probe.
