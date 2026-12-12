// Resolve per request, without asking a second model or reading attached file contents.
export function effortFor(model, choice, task = '', rows = [], attachments = 0) {
  const levels = model?.levels || [];
  if (!model?.reasoning || !levels.length) return 'off';
  const pick = (...options) => options.find(v => levels.includes(v)) || levels[0];
  if (choice !== 'auto') return pick(choice, 'medium', 'low');
  const recent = rows.slice(rows.findLastIndex(r => r.role === 'user'));
  const failures = recent.filter(r => r.error || r.failed).length;
  const hard = /\b(architect\w*|concurrency|deadlock|race condition|migration|security audit|root cause|intermittent|régression|architecture|preuve)\b/i;
  if (failures >= 2 || hard.test(task)) return pick('high','medium','low');
  if (failures || attachments || task.length > 320 || /\b(debug|implement|refactor|design|build|develop|analyse|conçois|implémente|développe)\b/i.test(task)) return pick('medium','low','high');
  if (/^(hi|hello|bonjour|salut|thanks|merci|test)[.!?\s]*$/i.test(task.trim())) return pick('off','minimal','low');
  return pick('low','minimal','medium');
}
