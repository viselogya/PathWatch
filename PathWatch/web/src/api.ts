import type { AgentPolicyStatus, CopyRuleDraft, EventsPageResponse, MonitoringPolicy } from "./types";
import { PAGE_SIZE } from "./types";

const BASE = import.meta.env.VITE_API_URL ?? "";

function normalizeEventsPayload(raw: unknown): EventsPageResponse {
  if (Array.isArray(raw)) {
    return {
      items: raw,
      total: raw.length,
      page: 1,
      pageSize: raw.length || PAGE_SIZE,
    };
  }
  if (raw && typeof raw === "object") {
    const o = raw as Record<string, unknown>;
    return {
      items: Array.isArray(o.items) ? o.items : [],
      total: typeof o.total === "number" ? o.total : 0,
      page: typeof o.page === "number" ? o.page : 1,
      pageSize: typeof o.pageSize === "number" ? o.pageSize : PAGE_SIZE,
    };
  }
  return { items: [], total: 0, page: 1, pageSize: PAGE_SIZE };
}

export async function fetchEventsPage(
  page: number,
  source?: string,
  operation?: string,
  pageSize: number = PAGE_SIZE,
  processQuery?: string
): Promise<EventsPageResponse> {
  const params = new URLSearchParams();
  params.set("page", String(page));
  params.set("pageSize", String(pageSize));
  if (source && source !== "all") params.set("source", source);
  if (operation && operation !== "all") params.set("operation", operation);
  const proc = processQuery?.trim() ?? "";
  if (proc) params.set("process", proc);

  const url = `${BASE}/api/events?${params.toString()}`;
  const res = await fetch(url);
  if (!res.ok) throw new Error(`GET /api/events → ${res.status}`);
  return normalizeEventsPayload(await res.json());
}

export async function fetchSources(): Promise<string[]> {
  const res = await fetch(`${BASE}/api/sources`);
  if (!res.ok) throw new Error(`GET /api/sources → ${res.status}`);
  const raw = await res.json();
  return Array.isArray(raw) ? raw : [];
}

function normalizePolicy(raw: unknown): MonitoringPolicy {
  if (!raw || typeof raw !== "object") {
    return { revision: 0, target_processes: [], copy_rules: [] };
  }
  const o = raw as Record<string, unknown>;
  const rev = typeof o.revision === "number" ? o.revision : 0;
  const tp = o.target_processes;
  const target_processes = Array.isArray(tp)
    ? tp.filter((x): x is string => typeof x === "string")
    : [];
  const copy_rules = Array.isArray(o.copy_rules) ? o.copy_rules : [];
  return { revision: rev, target_processes, copy_rules };
}

export async function fetchPolicy(): Promise<MonitoringPolicy> {
  const res = await fetch(`${BASE}/api/v1/policy`);
  if (!res.ok) throw new Error(`GET /api/v1/policy → ${res.status}`);
  return normalizePolicy(await res.json());
}

export async function savePolicy(
  target_processes: string[]
): Promise<MonitoringPolicy> {
  const res = await fetch(`${BASE}/api/v1/policy`, {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ target_processes }),
  });
  if (!res.ok) throw await policyError(res);
  return normalizePolicy(await res.json());
}

async function policyError(response: Response): Promise<Error> {
  const data = await response.json().catch(() => undefined);
  return new Error(data?.error ?? 'Ошибка сохранения (' + response.status + ')');
}

export async function saveCopyRules(rules: CopyRuleDraft[], expectedRevision: number): Promise<MonitoringPolicy> {
  const res = await fetch(BASE + "/api/v1/copy-rules", {
    method: "PUT",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ copy_rules: rules, expected_revision: expectedRevision }),
  });
  if (!res.ok) throw await policyError(res);
  return normalizePolicy(await res.json());
}

export async function fetchPolicyStatus(): Promise<AgentPolicyStatus[]> {
  const res = await fetch(BASE + "/api/v1/policy-status", { cache: "no-store" });
  if (!res.ok) throw new Error("Не удалось загрузить статус политики");
  return res.json();
}
