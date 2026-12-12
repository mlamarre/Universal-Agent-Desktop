# UAD · preview to production

**North star:** verified tasks completed per dollar, with latency and user interventions alongside. A cheap wrong answer is a failure. Report subscription usage separately from metered spend; unknown cost is not zero.

1. **Ship a trustworthy preview.** Portable Windows build, checksums, clean-profile tests, CLI login diagnostics and public GitHub imports. Before stable: signed packages, upgrade/rollback tests, first-run permission choice, per-project trust and redacted support bundles.
2. **Measure first.** Replay a fixed mix of bugs, refactors, research and long sessions on disposable repos. Record test outcomes, elapsed time, tool calls, tokens, cache hits, retries and estimated spend. Compare against the same model with fixed reasoning. Keep traces local by default.
3. **Adaptive execution.** Define acceptance checks before editing. Skip plans for trivial requests; use short plans for multi-file changes. Escalate reasoning on failed checks or genuine uncertainty, not every turn. Reuse unchanged file reads, trim tool output, invalidate cached results on edits. Stop once checks pass and the diff matches scope. Pause on repeated failures, missing evidence or budget exhaustion. Never silently switch from local to cloud.
4. **Provider adapters.** One capability contract for auth, streaming, tools, cancellation, usage and resume. Test official Codex and GitHub Copilot CLIs next, then Cursor CLI and other documented headless integrations where permitted. Distinguish installed, signed in and tested. No cookie extraction or borrowed IDE tokens.
5. **Daily workflow.** GitHub issue → isolated worktree → reviewable diff → tests → user-approved draft PR. Add crash recovery, checkpoints, keyboard navigation, session queue, per-run budgets and a compact live cost display. Keep credential scopes narrow; publishing always requires an explicit action.

Release gate: no regression in verified completion or permission handling; show time and cost distributions rather than a single best run. No claim of superior efficiency before comparative trials.
