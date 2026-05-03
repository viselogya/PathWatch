/** In-memory monitoring policy for agents (GET /api/v1/policy). */

let revision = 1;
let targetProcesses: string[] = [];

function normalizeName(s: string): string {
  return s.trim();
}

export function getPolicy(): { revision: number; target_processes: string[] } {
  return { revision, target_processes: [...targetProcesses] };
}

/**
 * Replaces the target list and bumps revision so agents pick up the change.
 */
export function setTargetProcesses(names: string[]): { revision: number; target_processes: string[] } {
  const cleaned = names.map(normalizeName).filter((x) => x.length > 0);
  targetProcesses = cleaned;
  revision += 1;
  return getPolicy();
}
