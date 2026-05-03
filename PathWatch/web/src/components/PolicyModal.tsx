import { useCallback, useEffect, useState } from "react";
import { fetchPolicy, savePolicy } from "../api";
import "./PolicyModal.css";

interface Props {
  onClose: () => void;
}

export function PolicyModal({ onClose }: Props) {
  const [text, setText] = useState("");
  const [revision, setRevision] = useState<number | null>(null);
  const [loading, setLoading] = useState(true);
  const [saving, setSaving] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const load = useCallback(async () => {
    setLoading(true);
    setError(null);
    try {
      const p = await fetchPolicy();
      setRevision(p.revision);
      setText(p.target_processes.join("\n"));
    } catch (e) {
      setError(e instanceof Error ? e.message : "Failed to load policy");
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    load();
  }, [load]);

  const handleSave = async () => {
    const lines = text
      .split(/\r?\n/)
      .map((s) => s.trim())
      .filter((s) => s.length > 0);
    setSaving(true);
    setError(null);
    try {
      const p = await savePolicy(lines);
      setRevision(p.revision);
      setText(p.target_processes.join("\n"));
    } catch (e) {
      setError(e instanceof Error ? e.message : "Save failed");
    } finally {
      setSaving(false);
    }
  };

  return (
    <div className="policy-modal-backdrop" onClick={onClose}>
      <div
        className="policy-modal-card"
        onClick={(e) => e.stopPropagation()}
        role="dialog"
        aria-labelledby="policy-modal-title"
      >
        <header className="policy-modal-header">
          <h2 id="policy-modal-title">Monitoring targets</h2>
          <button
            type="button"
            className="policy-modal-close"
            onClick={onClose}
            aria-label="Close"
          >
            <svg
              width="18"
              height="18"
              viewBox="0 0 24 24"
              fill="none"
              stroke="currentColor"
              strokeWidth="2"
              strokeLinecap="round"
              strokeLinejoin="round"
            >
              <line x1="18" y1="6" x2="6" y2="18" />
              <line x1="6" y1="6" x2="18" y2="18" />
            </svg>
          </button>
        </header>

        <div className="policy-modal-body">
          <p className="policy-modal-help">
            One executable name per line (e.g. <code>notepad.exe</code>). Agents
            that poll this server will inject only into matching processes. Names
            are matched against the process image file name (case-insensitive).
          </p>
          {revision !== null && (
            <p className="policy-modal-revision">
              Current policy revision: <strong>{revision}</strong>
            </p>
          )}
          {loading ? (
            <p className="policy-modal-status">Loading…</p>
          ) : (
            <textarea
              className="policy-modal-textarea"
              value={text}
              onChange={(e) => setText(e.target.value)}
              placeholder={"notepad.exe\ncode.exe"}
              spellCheck={false}
              rows={12}
            />
          )}
          {error && <p className="policy-modal-error">{error}</p>}
        </div>

        <footer className="policy-modal-footer">
          <button
            type="button"
            className="policy-btn policy-btn-secondary"
            onClick={onClose}
          >
            Close
          </button>
          <button
            type="button"
            className="policy-btn policy-btn-primary"
            onClick={handleSave}
            disabled={loading || saving}
          >
            {saving ? "Saving…" : "Save"}
          </button>
        </footer>
      </div>
    </div>
  );
}
