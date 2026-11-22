export interface FileEvent {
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

export const PAGE_SIZE = 50;

export interface EventsPageResponse {
  items: FileEvent[];
  total: number;
  page: number;
  pageSize: number;
}

/** Matches agent RemotePolicyClient JSON (snake_case). */
export interface MonitoringPolicy {
  revision: number;
  target_processes: string[];
  copy_rules: CopyRule[];
}

export interface CopyRuleDraft {
  id?: string;
  name: string;
  process: string;
  source_folder: string;
  destination: "removable";
  enabled: boolean;
}

export interface CopyRule extends CopyRuleDraft {
  id: string;
}

export interface AgentPolicyStatus {
  agent_id: string;
  seen_at: number;
  processes: { pid: number; process: string; revision: number | null }[];
}
