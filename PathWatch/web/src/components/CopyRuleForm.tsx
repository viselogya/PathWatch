import type { CopyRuleDraft } from "../types";

interface CopyRuleFormProps {
  draft: CopyRuleDraft;
  targets: string[];
  busy: boolean;
  onChange: (draft: CopyRuleDraft) => void;
  onSave: () => void;
  onCancel: () => void;
}

export function CopyRuleForm({ draft, targets, busy, onChange, onSave, onCancel }: CopyRuleFormProps) {
  return (
    <form
      className="copy-rule-form"
      onSubmit={(event) => {
        event.preventDefault();
        onSave();
      }}
    >
      <label>
        Название
        <input
          required
          maxLength={120}
          value={draft.name}
          onChange={(event) => onChange({ ...draft, name: event.target.value })}
        />
      </label>
      <label>
        Приложение
        <select
          required
          value={draft.process}
          onChange={(event) => onChange({ ...draft, process: event.target.value })}
        >
          {targets.map((name) => <option key={name}>{name}</option>)}
        </select>
      </label>
      <label>
        Папка-источник
        <input
          required
          placeholder="D:\Конфиденциально"
          value={draft.source_folder}
          onChange={(event) => onChange({ ...draft, source_folder: event.target.value })}
        />
      </label>
      <label>
        Назначение
        <select value={draft.destination} disabled>
          <option value="removable">Съёмный накопитель</option>
        </select>
      </label>
      <div className="copy-rule-actions">
        <button className="policy-btn policy-btn-primary" disabled={busy}>Сохранить</button>
        <button className="policy-btn policy-btn-secondary" type="button" disabled={busy} onClick={onCancel}>
          Отмена
        </button>
      </div>
    </form>
  );
}
