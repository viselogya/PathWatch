import type { FileEvent } from "../types";
import "./EventDetailModal.css";

interface Props {
  event: FileEvent;
  onClose: () => void;
}

function hex(n: number): string {
  return "0x" + n.toString(16).toUpperCase().padStart(8, "0");
}

export function EventDetailModal({ event: ev, onClose }: Props) {
  return (
    <div className="modal-backdrop" onClick={onClose}>
      <div className="modal-card" onClick={(e) => e.stopPropagation()}>
        <header className="modal-header">
          <h2>Event Details</h2>
          <button className="modal-close" onClick={onClose} aria-label="Close">
            <svg width="18" height="18" viewBox="0 0 24 24" fill="none"
              stroke="currentColor" strokeWidth="2" strokeLinecap="round"
              strokeLinejoin="round">
              <line x1="18" y1="6" x2="6" y2="18" />
              <line x1="6" y1="6" x2="18" y2="18" />
            </svg>
          </button>
        </header>

        <div className="modal-body">
          <Row label="Received at" value={ev.receivedAt} />
          <Row label="Source" value={ev.agentInstanceId} mono />
          <Row label="Operation" value={ev.copyBlock ? "Копирование заблокировано" : ev.operationName} />
          <Row label={ev.copyBlock ? "Исходный файл" : "File path"} value={ev.filePath} mono />
          {ev.copyBlock && <>
            <Row label="Путь назначения" value={ev.copyBlock.destinationPath} mono />
            <Row label="Время попытки" value={new Date(ev.copyBlock.attemptedAt).toLocaleString()} />
            <Row label="Правило" value={ev.copyBlock.ruleName} />
            <Row label="ID правила" value={ev.copyBlock.ruleId} mono />
            <Row label="Ревизия политики" value={ev.copyBlock.policyRevision} />
          </>}
          <Row label="Process name" value={ev.processName} mono />
          <Row label="Process path" value={ev.processPath} mono />
          <Row label="PID" value={String(ev.pid)} />
          <Row label="Architecture" value={ev.architectureName} />

          {!ev.copyBlock && <>
          <div className="modal-divider" />

          <Row label="Desired access" value={hex(ev.desiredAccess)} mono />
          <Row label="Share mode" value={hex(ev.shareMode)} mono />
          <Row label="Creation disposition" value={String(ev.creationDisposition)} />
          <Row label="Flags & attributes" value={hex(ev.flagsAndAttributes)} mono />
          <Row label="Bytes to write" value={String(ev.bytesToWrite)} />
          <Row label="File offset" value={ev.fileOffset} />
          </>}
        </div>
      </div>
    </div>
  );
}

function Row({ label, value, mono }: { label: string; value: string; mono?: boolean }) {
  return (
    <div className="detail-row">
      <span className="detail-label">{label}</span>
      <span className={`detail-value${mono ? " mono" : ""}`}>{value || "\u2014"}</span>
    </div>
  );
}
