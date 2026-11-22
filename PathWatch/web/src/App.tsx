import { useCallback, useEffect, useRef, useState } from "react";
import { fetchEventsPage, fetchSources } from "./api";
import { Toolbar } from "./components/Toolbar";
import { EventTable } from "./components/EventTable";
import { EventDetailModal } from "./components/EventDetailModal";
import { EmptyState } from "./components/EmptyState";
import { Pagination } from "./components/Pagination";
import { PolicyModal } from "./components/PolicyModal";
import { CopyRulesModal } from "./components/CopyRulesModal";
import type { FileEvent } from "./types";
import { PAGE_SIZE } from "./types";
import "./App.css";

export default function App() {
  const [events, setEvents] = useState<FileEvent[]>([]);
  const [total, setTotal] = useState(0);
  const [page, setPage] = useState(1);
  const [sources, setSources] = useState<string[]>([]);
  const [source, setSource] = useState("all");
  const [operation, setOperation] = useState("all");
  const [processFilter, setProcessFilter] = useState("");
  const [loading, setLoading] = useState(true);
  const [detailEvent, setDetailEvent] = useState<FileEvent | null>(null);
  const [policyOpen, setPolicyOpen] = useState(false);
  const [copyRulesOpen, setCopyRulesOpen] = useState(false);
  const timer = useRef<ReturnType<typeof setInterval> | undefined>(undefined);

  const refresh = useCallback(async () => {
    try {
      const [data, src] = await Promise.all([
        fetchEventsPage(page, source, operation, PAGE_SIZE, processFilter),
        fetchSources(),
      ]);
      setEvents(data.items ?? []);
      setTotal(data.total ?? 0);
      if (typeof data.page === "number" && data.page !== page) {
        setPage(data.page);
      }
      setSources(src);
    } catch {
      /* silently retry on next tick */
    } finally {
      setLoading(false);
    }
  }, [source, operation, processFilter, page]);

  useEffect(() => {
    refresh();
    timer.current = setInterval(refresh, 2000);
    return () => clearInterval(timer.current);
  }, [refresh]);

  const totalPages = Math.max(1, Math.ceil(total / PAGE_SIZE));
  const from = total === 0 ? 0 : (page - 1) * PAGE_SIZE + 1;
  const to = Math.min(page * PAGE_SIZE, total);

  return (
    <div className="app">
      <header className="app-header">
        <div className="app-logo">
          <svg width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
            <path d="M2 12s3-7 10-7 10 7 10 7-3 7-10 7S2 12 2 12z" />
            <circle cx="12" cy="12" r="3" />
          </svg>
          <h1>PathWatch</h1>
        </div>
        <div className="app-header-actions">
          <button
            type="button"
            className="header-link-btn"
            onClick={() => setPolicyOpen(true)}
          >
            Monitoring targets
          </button>
          <button type="button" className="header-link-btn" onClick={() => setCopyRulesOpen(true)}>
            Правила копирования
          </button>
          <span className="event-count">
            {total === 0
              ? "0 events"
              : `${from}–${to} of ${total} event${total !== 1 ? "s" : ""}`}
          </span>
        </div>
      </header>

      <Toolbar
        sources={sources}
        source={source}
        onSourceChange={(v) => {
          setPage(1);
          setSource(v);
        }}
        operation={operation}
        onOperationChange={(v) => {
          setPage(1);
          setOperation(v);
        }}
        processFilter={processFilter}
        onProcessFilterChange={(v) => {
          setPage(1);
          setProcessFilter(v);
        }}
      />

      <main className="app-main">
        {loading ? (
          <EmptyState message="Loading events..." />
        ) : total === 0 ? (
          <EmptyState message="No events match current filters" />
        ) : (
          <>
            <EventTable events={events} onShowDetail={setDetailEvent} />
            <Pagination
              page={page}
              totalPages={totalPages}
              onPageChange={setPage}
            />
          </>
        )}
      </main>

      {detailEvent && (
        <EventDetailModal
          event={detailEvent}
          onClose={() => setDetailEvent(null)}
        />
      )}

      {policyOpen && <PolicyModal onClose={() => setPolicyOpen(false)} />}
      {copyRulesOpen && <CopyRulesModal onClose={() => setCopyRulesOpen(false)} />}
    </div>
  );
}
