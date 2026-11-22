export interface StoredEvent {
  id: number;
  receivedAt: string;
  agentInstanceId: string;
  operationType: number;
  operationName: string;
  filePath: string;
  pid: number;
  processName: string;
  processPath: string;
  architecture: number;
  architectureName: string;
  desiredAccess: number;
  shareMode: number;
  creationDisposition: number;
  flagsAndAttributes: number;
  bytesToWrite: number;
  fileOffset: string;
  copyBlock?: {
    destinationPath: string;
    ruleId: string;
    ruleName: string;
    policyRevision: string;
    attemptedAt: string;
  };
}

const MAX_EVENTS = 10_000;
let nextId = 1;
const events: StoredEvent[] = [];

export function pushEvent(ev: Omit<StoredEvent, "id">): StoredEvent {
  const stored: StoredEvent = { id: nextId++, ...ev };
  events.unshift(stored);
  if (events.length > MAX_EVENTS) {
    events.length = MAX_EVENTS;
  }
  return stored;
}

const DEFAULT_PAGE_SIZE = 50;
const MAX_PAGE_SIZE = 200;

function filterEvents(
  source?: string,
  operation?: string,
  processQuery?: string
): StoredEvent[] {
  let result = events;

  if (source && source !== "all") {
    result = result.filter((e) => e.agentInstanceId === source);
  }

  if (operation && operation !== "all") {
    const opLower = operation.toLowerCase();
    result = result.filter((e) => e.operationName.toLowerCase() === opLower);
  }

  const procTrim = processQuery?.trim() ?? "";
  if (procTrim) {
    const needle = procTrim.toLowerCase();
    result = result.filter((e) => {
      const name = e.processName.toLowerCase();
      if (name.includes(needle)) return true;
      const path = e.processPath;
      if (!path) return false;
      const slash = Math.max(path.lastIndexOf("\\"), path.lastIndexOf("/"));
      const base = (slash >= 0 ? path.slice(slash + 1) : path).toLowerCase();
      return base.includes(needle);
    });
  }

  return result;
}

export interface EventsPage {
  items: StoredEvent[];
  total: number;
  page: number;
  pageSize: number;
}

export function getEventsPage(
  source?: string,
  operation?: string,
  page: number = 1,
  pageSize: number = DEFAULT_PAGE_SIZE,
  processQuery?: string
): EventsPage {
  const filtered = filterEvents(source, operation, processQuery);
  const total = filtered.length;
  const size = Math.min(
    Math.max(pageSize, 1),
    MAX_PAGE_SIZE
  );
  const totalPages = total === 0 ? 1 : Math.ceil(total / size);
  const safePage = Math.min(Math.max(page, 1), totalPages);
  const start = (safePage - 1) * size;
  const items = filtered.slice(start, start + size);
  return { items, total, page: safePage, pageSize: size };
}

export function getSources(): string[] {
  const set = new Set<string>();
  for (const ev of events) {
    set.add(ev.agentInstanceId);
  }
  return [...set].sort();
}
