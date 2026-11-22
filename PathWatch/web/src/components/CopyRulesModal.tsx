import { useCallback, useEffect, useState } from "react";
import { fetchPolicy, fetchPolicyStatus, saveCopyRules } from "../api";
import type { AgentPolicyStatus, CopyRuleDraft, MonitoringPolicy } from "../types";
import "./PolicyModal.css";
import "./CopyRulesModal.css";

export function CopyRulesModal({ onClose }: { onClose: () => void }) {
  const [policy, setPolicy] = useState<MonitoringPolicy | null>(null);
  const [agents, setAgents] = useState<AgentPolicyStatus[]>([]);
  const [draft, setDraft] = useState<CopyRuleDraft | null>(null);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState("");

  const load = useCallback(async () => {
    setBusy(true);
    setError("");
    try {
      setPolicy(await fetchPolicy());
    } catch (failure) {
      setError(String(failure));
    } finally {
      setBusy(false);
    }
  }, []);

  useEffect(() => { void load(); }, [load]);

  useEffect(() => {
    let active = true;
    let timer: ReturnType<typeof setTimeout>;
    const refresh = async () => {
      try {
        const status = await fetchPolicyStatus();
        if (active) setAgents(status);
      } catch {
        if (active) setAgents([]);
      }
      if (active) timer = setTimeout(refresh, 2000);
    };
    void refresh();
    return () => { active = false; clearTimeout(timer); };
  }, []);

  async function save(rules: CopyRuleDraft[]) {
    if (!policy || busy) return;
    setBusy(true);
    setError("");
    try {
      setPolicy(await saveCopyRules(rules, policy.revision));
      setDraft(null);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      setBusy(false);
    }
  }

  const rules = policy?.copy_rules ?? [];
  return (
    <div className="policy-modal-backdrop">
      <div className="policy-modal-card copy-rules-card" role="dialog" aria-modal="true"
        aria-labelledby="copy-rules-title" onKeyDown={(e) => { if (e.key === "Escape" && !busy) onClose(); }}>
        <header className="policy-modal-header">
          <h2 id="copy-rules-title">Правила копирования</h2>
          <button type="button" className="policy-modal-close" aria-label="Закрыть"
            disabled={busy} onClick={onClose}>×</button>
        </header>
        <div className="policy-modal-body">
          {policy && <>
            <p className="policy-modal-revision">Ревизия {policy.revision}</p>
            {policy.target_processes.length === 0 &&
              <p className="policy-modal-help">Сначала добавьте приложение в список контролируемых процессов.</p>}
            {rules.length === 0 && <p className="policy-modal-status">Правил пока нет.</p>}
            <ul className="copy-rule-list">
              {rules.map((rule) => (
                <li key={rule.id} className="copy-rule">
                  <div>
                    <strong>{rule.name}</strong>
                    <div className="copy-rule-path">{rule.process} · {rule.source_folder}</div>
                    <div className="policy-modal-help">Съёмный накопитель · {rule.enabled ? "Включено" : "Отключено"}</div>
                  </div>
                  <div className="copy-rule-actions">
                    <button className="policy-btn policy-btn-secondary" type="button"
                      disabled={busy || !!draft} onClick={() => setDraft(rule)}>Изменить</button>
                    <button className="policy-btn policy-btn-secondary" type="button" disabled={busy || !!draft}
                      onClick={() => void save(rules.map((current) =>
                        current.id === rule.id ? { ...current, enabled: !current.enabled } : current))}>
                      {rule.enabled ? "Отключить" : "Включить"}
                    </button>
                    <button className="policy-btn policy-btn-secondary" type="button" disabled={busy || !!draft}
                      onClick={() => void save(rules.filter((current) => current.id !== rule.id))}>Удалить</button>
                  </div>
                </li>
              ))}
            </ul>
            {draft ? (
              <form className="copy-rule-form" onSubmit={(e) => {
                e.preventDefault();
                void save(draft.id
                  ? rules.map((rule) => rule.id === draft.id ? draft : rule)
                  : [...rules, draft]);
              }}>
                <label>Название<input required maxLength={120} value={draft.name}
                  onChange={(e) => setDraft({ ...draft, name: e.target.value })} /></label>
                <label>Приложение<select required value={draft.process}
                  onChange={(e) => setDraft({ ...draft, process: e.target.value })}>
                  {policy.target_processes.map((name) => <option key={name}>{name}</option>)}
                </select></label>
                <label>Папка-источник<input required placeholder="D:\Конфиденциально" value={draft.source_folder}
                  onChange={(e) => setDraft({ ...draft, source_folder: e.target.value })} /></label>
                <label>Назначение<select value={draft.destination} disabled>
                  <option value="removable">Съёмный накопитель</option>
                </select></label>
                <div className="copy-rule-actions">
                  <button className="policy-btn policy-btn-primary" disabled={busy}>Сохранить</button>
                  <button className="policy-btn policy-btn-secondary" type="button" disabled={busy}
                    onClick={() => { setError(""); setDraft(null); }}>Отмена</button>
                </div>
              </form>
            ) : (
              <button className="policy-btn policy-btn-primary" type="button"
                disabled={busy || !policy.target_processes.length}
                onClick={() => setDraft({ name: "", process: policy.target_processes[0],
                  source_folder: "", destination: "removable", enabled: true })}>Создать правило</button>
            )}
            <section className="copy-policy-status" aria-label="Применение политики">
              <h3>Применение политики</h3>
              {agents.length === 0 ? <p className="policy-modal-status">Нет свежего подтверждения</p> :
                agents.map((agent) => (
                  <div key={agent.agent_id} className="copy-policy-agent">
                    <strong>{agent.agent_id}</strong>
                    {agent.processes.length === 0 && <span>Нет свежего подтверждения</span>}
                    {agent.processes.map((entry) => (
                      <span key={entry.pid}>
                        {entry.process} (PID {entry.pid}) — {entry.revision === policy.revision
                          ? "Применено" : entry.revision !== null && entry.revision > policy.revision
                            ? "Доступна более новая ревизия" : "Ожидает применения"}
                      </span>
                    ))}
                  </div>
                ))}
            </section>
          </>}
          {busy && !policy && <p className="policy-modal-status">Загрузка…</p>}
          {error && <p className="policy-modal-error" role="alert">{error}</p>}
        </div>
        <footer className="policy-modal-footer">
          <button className="policy-btn policy-btn-secondary" type="button" disabled={busy}
            onClick={() => void load()}>Обновить</button>
          <button className="policy-btn policy-btn-secondary" type="button" disabled={busy}
            onClick={onClose}>Закрыть</button>
        </footer>
      </div>
    </div>
  );
}
