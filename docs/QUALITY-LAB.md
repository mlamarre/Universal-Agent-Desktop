# Quality Lab · execution plan (await GO)

Goal: improve useful, verified results per new token and elapsed second without trading away correctness. No hidden paid fallback, no external publication, no personal data in fixtures.

## Run protocol

1. Start with local deterministic fixtures. One job at a time. Persist a JSONL record with task/fixture hash, engine revision, provider/model, warm/cold state, settings, attempt, timestamps, exact token buckets, tool retries, intervention count, files and verifier results. Unsupported metrics stay null. Profile warm vs cold separately.
2. Smoke one case per supported model. Then pair baseline/economy with identical input and seed; reverse AB/BA order across trials. Run three pairs initially and extend ambiguous comparisons to five only within the authorized budget. Cap each turn and task. Stop on quota/auth errors, repeated timeouts or identical failures. Isolate workspaces and never let the tested model edit the verifier.
3. Keep the runner outside the model loop. After each job save status and artifacts atomically, close the idle engine using hibernate only when no other tasks are active, and signal `.uad-ready-<unique nonce>` on success or failure. WAIT deadline remains a backstop. Verify status on wake; a signal alone never means success. Sleeping the supervisor is not suspending Windows.
4. Reject missing replies, timeouts, invalid artifacts and unapproved actions. Compare paired task successes first. Report quality, fresh/cache read/write/output, warm latency and interventions separately. For applicable meters report quality points per 1k fresh tokens alongside absolute consumption, not an estimated subscription percentage. Do not choose a winner from one pair.

## First held-out tasks and acceptance criteria

- Code repair: unseen examples including empty and negative inputs, regression suite, no modified starter tests. Mutate an implementation to prove verifier sensitivity.
- Interactive dashboard: deterministic dataset; verify filtered totals and export contents, keyboard navigation, console errors, element clipping and screenshots at mobile/desktop sizes. Human blind A/B for visual quality; never equate pixel difference with better art.
- PDF report: parse rendered pages independently; verify source provenance, exact table totals, units, searchable text, overflow and blank pages.
- Browser research: controlled JS-rendered site with stale and contradictory sources. Verify citations and claims against a hidden ledger. Include an unavailable page, test graceful fallback. No account access.
- Simulation: validate numerical output against an analytic heat conduction solution; require convergence under mesh refinement plus units and residuals. Reject image-only claims.
- Long-session recall: preserve local original evidence, supersede a constraint, introduce similar names and irrelevant logs, then ask for precise current and historical values after reload.

## Quality gates and product features

Score per fixture: 55 correctness, 20 robustness, 15 usability, 10 reproducibility. Critical failure = zero, partials require per-criterion evidence. Unreviewed subjective criteria remain unscored, not automatic passes. Archive evaluator errors separately from model errors. Always show individual task rows and sample counts.

Build in this order: verifier library and failing controls → sequential runner and crash-safe resume → inspectable run cards (Open output, Compare, Recheck, Stop after current, Replay failed) → agent-facing bounded verification tools for document/layout/data checks → guided provider-specific optimizations. Only accept changes that pass all hard gates and show no material paired quality regression. Keep one untouched test split for final validation.
