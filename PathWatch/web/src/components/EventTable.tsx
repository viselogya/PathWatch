import { useCallback, useEffect, useRef, useState } from "react";
import type { FileEvent } from "../types";
import "./EventTable.css";

interface Props {
  events: FileEvent[];
  onShowDetail: (ev: FileEvent) => void;
}

const STORAGE_KEY = "pathwatch-column-widths-v1";

interface ColumnDef {
  key: string;
  label: string;
  defaultWidth: number;
  minWidth: number;
}

const COLUMNS: ColumnDef[] = [
  { key: "time", label: "Time", defaultWidth: 105, minWidth: 80 },
  { key: "source", label: "Source", defaultWidth: 220, minWidth: 100 },
  { key: "operation", label: "Operation", defaultWidth: 105, minWidth: 80 },
  { key: "processName", label: "Process", defaultWidth: 170, minWidth: 90 },
  { key: "pid", label: "PID", defaultWidth: 75, minWidth: 55 },
  { key: "filePath", label: "File Path", defaultWidth: 0, minWidth: 150 },
];

const DETAIL_COL_WIDTH = 40;

function loadWidths(): number[] {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (raw) {
      const arr = JSON.parse(raw) as number[];
      if (Array.isArray(arr) && arr.length === COLUMNS.length) return arr;
    }
  } catch { /* ignore */ }
  return COLUMNS.map((c) => c.defaultWidth);
}

function saveWidths(w: number[]) {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(w));
}

function formatTime(iso: string): string {
  const d = new Date(iso);
  return d.toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
  });
}

export function EventTable({ events, onShowDetail }: Props) {
  const [widths, setWidths] = useState(loadWidths);
  const dragRef = useRef<{
    colIdx: number;
    startX: number;
    startW: number;
  } | null>(null);

  useEffect(() => {
    saveWidths(widths);
  }, [widths]);

  const onPointerDown = useCallback(
    (colIdx: number, e: React.PointerEvent) => {
      e.preventDefault();
      const startW = widths[colIdx] || COLUMNS[colIdx].defaultWidth;
      dragRef.current = { colIdx, startX: e.clientX, startW };
      (e.target as HTMLElement).setPointerCapture(e.pointerId);
    },
    [widths]
  );

  const onPointerMove = useCallback(
    (e: React.PointerEvent) => {
      const d = dragRef.current;
      if (!d) return;
      const delta = e.clientX - d.startX;
      const min = COLUMNS[d.colIdx].minWidth;
      const newW = Math.max(min, d.startW + delta);
      setWidths((prev) => {
        const next = [...prev];
        next[d.colIdx] = newW;
        return next;
      });
    },
    []
  );

  const onPointerUp = useCallback(() => {
    dragRef.current = null;
  }, []);

  const colStyles = COLUMNS.map((col, i) => {
    if (col.defaultWidth === 0) return undefined;
    return { width: `${widths[i] || col.defaultWidth}px` } as React.CSSProperties;
  });

  return (
    <div className="event-table-wrap">
      <table className="event-table">
        <colgroup>
          {COLUMNS.map((col, i) =>
            col.defaultWidth === 0 ? (
              <col key={col.key} style={{ minWidth: col.minWidth }} />
            ) : (
              <col
                key={col.key}
                style={{ width: `${widths[i] || col.defaultWidth}px`, minWidth: col.minWidth }}
              />
            )
          )}
          <col style={{ width: DETAIL_COL_WIDTH }} />
        </colgroup>
        <thead>
          <tr>
            {COLUMNS.map((col, i) => (
              <th key={col.key} style={colStyles[i]}>
                <span className="th-label">{col.label}</span>
                {col.defaultWidth !== 0 && (
                  <span
                    className="resize-handle"
                    onPointerDown={(e) => onPointerDown(i, e)}
                    onPointerMove={onPointerMove}
                    onPointerUp={onPointerUp}
                  />
                )}
              </th>
            ))}
            <th className="th-detail" />
          </tr>
        </thead>
        <tbody>
          {events.map((ev) => (
            <tr key={ev.id} onDoubleClick={() => onShowDetail(ev)}>
              <td className="cell-time">{formatTime(ev.copyBlock?.attemptedAt ?? ev.receivedAt)}</td>
              <td className="cell-mono cell-ellipsis">{ev.agentInstanceId}</td>
              <td>
                <span className={`badge badge-${ev.operationName.toLowerCase()}`}>
                  {ev.copyBlock ? "Заблокировано" : ev.operationName}
                </span>
              </td>
              <td className="cell-mono cell-ellipsis">{ev.processName}</td>
              <td className="cell-pid">{ev.pid}</td>
              <td className="cell-mono cell-ellipsis">{ev.filePath}</td>
              <td className="cell-detail-btn">
                <button
                  className="detail-btn"
                  title="Show details"
                  onClick={() => onShowDetail(ev)}
                >
                  <svg width="16" height="16" viewBox="0 0 24 24" fill="none"
                    stroke="currentColor" strokeWidth="2" strokeLinecap="round"
                    strokeLinejoin="round">
                    <circle cx="12" cy="12" r="10" />
                    <line x1="12" y1="16" x2="12" y2="12" />
                    <line x1="12" y1="8" x2="12.01" y2="8" />
                  </svg>
                </button>
              </td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}
