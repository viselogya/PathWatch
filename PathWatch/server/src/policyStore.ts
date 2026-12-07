import { randomUUID } from "node:crypto";
import { mkdirSync, readFileSync, renameSync, rmSync, writeFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";

export interface CopyRule {
  id: string;
  name: string;
  process: string;
  source_folder: string;
  destination: "removable";
  enabled: boolean;
}

interface Policy {
  revision: number;
  target_processes: string[];
  copy_rules: CopyRule[];
}

export class PolicyError extends Error {
  constructor(message: string, readonly status = 400) {
    super(message);
  }
}

const policyPath = process.env.PATHWATCH_POLICY_FILE
  ? resolve(process.env.PATHWATCH_POLICY_FILE)
  : fileURLToPath(new URL("../data/policy.json", import.meta.url));

function validateTargets(input: unknown): string[] {
  if (!Array.isArray(input) || input.some((name) => typeof name !== "string")) {
    throw new PolicyError("Укажите список имён приложений");
  }
  return [...new Set(input.map((name: string) => name.trim().toLowerCase()).filter(Boolean))];
}

function validateRules(input: unknown, targets: string[], previous: CopyRule[] | null): CopyRule[] {
  if (!Array.isArray(input)) {
    throw new PolicyError("Ожидается список правил");
  }

  const ids = new Set<string>();
  return input.map((rule: Partial<CopyRule> | null) => {
    if (
      !rule ||
      typeof rule.name !== "string" ||
      !rule.name.trim() ||
      rule.name.length > 120 ||
      typeof rule.process !== "string" ||
      typeof rule.source_folder !== "string" ||
      !/^[a-z]:[\\/][^:*?"<>|\x00-\x1f]*$/i.test(rule.source_folder.trim()) ||
      rule.destination !== "removable" ||
      typeof rule.enabled !== "boolean"
    ) {
      throw new PolicyError("Проверьте название, приложение и абсолютный путь к локальной папке");
    }

    const processName = rule.process.trim().toLowerCase();
    if (!targets.includes(processName)) {
      throw new PolicyError("Приложение должно быть в списке целей");
    }

    const id = previous && rule.id === undefined ? randomUUID() : rule.id;
    if (
      typeof id !== "string" ||
      !id ||
      ids.has(id) ||
      (previous && rule.id !== undefined && !previous.some((existing) => existing.id === id))
    ) {
      throw new PolicyError("Некорректный идентификатор правила");
    }

    ids.add(id);
    return {
      id,
      name: rule.name.trim(),
      process: processName,
      source_folder: rule.source_folder.trim().replaceAll("/", "\\"),
      destination: "removable",
      enabled: rule.enabled,
    };
  });
}

function loadPolicy(): Policy {
  try {
    const data = JSON.parse(readFileSync(policyPath, "utf8")) as Partial<Policy>;
    if (typeof data.revision !== "number" || !Number.isSafeInteger(data.revision) || data.revision < 1) {
      throw new Error("Invalid stored policy revision");
    }
    const targets = validateTargets(data.target_processes);
    return {
      revision: data.revision,
      target_processes: targets,
      copy_rules: validateRules(data.copy_rules, targets, null),
    };
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code === "ENOENT") {
      return { revision: 1, target_processes: [], copy_rules: [] };
    }
    throw error;
  }
}

let policy = loadPolicy();

export function getPolicy(): Policy {
  return {
    revision: policy.revision,
    target_processes: [...policy.target_processes],
    copy_rules: policy.copy_rules.map((rule) => ({ ...rule })),
  };
}

function savePolicy(targets: string[], rules: CopyRule[]): Policy {
  const next = { revision: policy.revision + 1, target_processes: targets, copy_rules: rules };
  const json = JSON.stringify(next);
  if (Buffer.byteLength(json) > 240 * 1024) throw new PolicyError("Политика слишком большая");
  mkdirSync(dirname(policyPath), { recursive: true });
  const temporaryPath = policyPath + ".tmp-" + randomUUID();
  try {
    writeFileSync(temporaryPath, json, { encoding: "utf8", flag: "wx", flush: true });
    renameSync(temporaryPath, policyPath);
  } finally {
    rmSync(temporaryPath, { force: true });
  }
  policy = next;
  return getPolicy();
}

export function setTargetProcesses(input: unknown): Policy {
  const targets = validateTargets(input);
  if (policy.copy_rules.some((rule) => !targets.includes(rule.process))) {
    throw new PolicyError("Сначала удалите правила, связанные с удаляемыми приложениями", 409);
  }
  return savePolicy(targets, policy.copy_rules);
}

export function setCopyRules(input: unknown, expectedRevision: unknown): Policy {
  if (typeof expectedRevision !== "number" || !Number.isSafeInteger(expectedRevision)) {
    throw new PolicyError("Укажите ожидаемую ревизию политики");
  }
  if (expectedRevision !== policy.revision) {
    throw new PolicyError("Политика изменилась. Загрузите актуальный список правил", 409);
  }
  const rules = validateRules(input, policy.target_processes, policy.copy_rules);
  return savePolicy(policy.target_processes, rules);
}
