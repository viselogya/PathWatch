import "./Toolbar.css";

interface Props {
  sources: string[];
  source: string;
  onSourceChange: (v: string) => void;
  operation: string;
  onOperationChange: (v: string) => void;
  processFilter: string;
  onProcessFilterChange: (v: string) => void;
}

export function Toolbar({
  sources,
  source,
  onSourceChange,
  operation,
  onOperationChange,
  processFilter,
  onProcessFilterChange,
}: Props) {
  return (
    <div className="toolbar">
      <label className="toolbar-filter">
        <span className="toolbar-label">Source</span>
        <select
          value={source}
          onChange={(e) => onSourceChange(e.target.value)}
        >
          <option value="all">All sources</option>
          {sources.map((s) => (
            <option key={s} value={s}>
              {s}
            </option>
          ))}
        </select>
      </label>

      <label className="toolbar-filter">
        <span className="toolbar-label">Operation</span>
        <select
          value={operation}
          onChange={(e) => onOperationChange(e.target.value)}
        >
          <option value="all">All</option>
          <option value="create">Create</option>
          <option value="write">Write</option>
          <option value="copyblocked">Заблокировано</option>
        </select>
      </label>

      <label className="toolbar-filter toolbar-process">
        <span className="toolbar-label">Process</span>
        <input
          type="search"
          className="toolbar-input"
          placeholder="e.g. notepad.exe"
          value={processFilter}
          onChange={(e) => onProcessFilterChange(e.target.value)}
          autoComplete="off"
          spellCheck={false}
        />
      </label>
    </div>
  );
}
