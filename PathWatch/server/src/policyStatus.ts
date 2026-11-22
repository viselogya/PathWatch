interface ProcessStatus {
  pid: number;
  process: string;
  revision: number | null;
}

const expiryMs = 15_000;
const agents = new Map<string, { seen_at: number; processes: ProcessStatus[] }>();

function expire(now: number) {
  for (const [id, status] of agents) {
    if (now - status.seen_at >= expiryMs) agents.delete(id);
  }
}

export function reportPolicyStatus(input: unknown): boolean {
  const data = input as { agent_id?: unknown; processes?: unknown } | null;
  if (!data || typeof data.agent_id !== "string" || !data.agent_id.trim() ||
      data.agent_id.length > 256 || !Array.isArray(data.processes) || data.processes.length > 512) {
    return false;
  }
  const processes: ProcessStatus[] = [];
  const ids = new Set<number>();
  for (const entry of data.processes) {
    if (!entry || !Number.isInteger(entry.pid) || entry.pid < 1 || entry.pid > 0xffffffff ||
        ids.has(entry.pid) || typeof entry.process !== "string" || !entry.process ||
        (entry.revision !== null && (!Number.isSafeInteger(entry.revision) || entry.revision < 1))) {
      return false;
    }
    ids.add(entry.pid);
    processes.push({ pid: entry.pid, process: entry.process, revision: entry.revision });
  }
  const now = Date.now();
  expire(now);
  agents.set(data.agent_id, { seen_at: now, processes });
  return true;
}

export function getPolicyStatus() {
  expire(Date.now());
  return [...agents].map(([agent_id, status]) => ({ agent_id, ...status }));
}
