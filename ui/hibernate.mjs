// Pure, lightweight hibernation & exact-wake scheduling logic. Zero DOM dependencies.

export const DEFAULT_IDLE_MS = 120000;
export const DEFAULT_HIDDEN_MS = 5000;
const WAITING_STATES = new Set(["ready", "sleeping", "limited"]);

export function hibernationState({
  enabled = true,
  activeJobs = 0,
  hidden = false,
  focused = true,
  sinceActivity = 0,
  idleMs = DEFAULT_IDLE_MS,
  hiddenMs = DEFAULT_HIDDEN_MS,
  manual = false,
} = {}) {
  if (activeJobs > 0) return { sleeping: false, reason: "busy", nextCheckMs: null };
  if (manual) return { sleeping: true, reason: "manual", nextCheckMs: null };
  if (!enabled) return { sleeping: false, reason: "disabled", nextCheckMs: null };
  if (hidden) {
    if (sinceActivity >= hiddenMs) return { sleeping: true, reason: "hidden", nextCheckMs: null };
    return { sleeping: false, reason: "hiding", nextCheckMs: Math.max(250, hiddenMs - sinceActivity) };
  }
  const threshold = focused ? idleMs * 2 : idleMs;
  if (sinceActivity >= threshold) return { sleeping: true, reason: focused ? "idle" : "unfocused", nextCheckMs: null };
  return { sleeping: false, reason: "active", nextCheckMs: Math.max(1000, threshold - sinceActivity) };
}

// Compute the exact delay until the next Supergoal needs attention (or null if none are waiting).
// Caps sleep chunks at maxChunkMs so wall-clock jumps after OS sleep still wake promptly.
export function nextWakeDelay(goals, now = Date.now(), maxChunkMs = 60000) {
  let earliest = Infinity;
  for (const g of goals || []) {
    if (!WAITING_STATES.has(g.state)) continue;
    const at = g.wakeAt || 0;
    if (at <= now) return 0;
    if (at < earliest) earliest = at;
  }
  if (!Number.isFinite(earliest)) return null;
  return Math.max(250, Math.min(maxChunkMs, earliest - now));
}

export function shouldPollQuota({ sleeping = false, hidden = false, lastAt = 0, now = Date.now(), minIntervalMs = 180000 } = {}) {
  if (sleeping || hidden) return false;
  return !lastAt || now - lastAt >= minIntervalMs;
}
