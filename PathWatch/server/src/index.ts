import express from "express";
import cors from "cors";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import protobuf from "protobufjs";
import { pushEvent, getEventsPage, getSources, type StoredEvent } from "./eventStore.js";
import { getPolicy, PolicyError, setCopyRules, setTargetProcesses } from "./policyStore.js";
import { getPolicyStatus, reportPolicyStatus } from "./policyStatus.js";

const webDist = fileURLToPath(new URL("../../web/dist", import.meta.url));

const OPERATION_NAMES: Record<number, string> = { 0: "Create", 1: "Write", 2: "CopyBlocked" };
const ARCH_NAMES: Record<number, string> = { 0: "Unknown", 1: "x86", 2: "x64" };

async function loadProto() {
  const root = await protobuf.load([
    fileURLToPath(new URL("../proto/RemoteIngestEnvelope.proto", import.meta.url)),
    fileURLToPath(new URL("../proto/FileSystemHookProtocol.proto", import.meta.url)),
  ]);
  return root.lookupType("agent.transport.RemoteIngestEnvelope");
}

async function main() {
  const EnvelopeType = await loadProto();

  const app = express();
  app.use(cors());
  app.use(express.json({ limit: "256kb" }));

  app.post(
    "/api/v1/fs-events",
    express.raw({ type: "application/x-protobuf", limit: "1mb" }),
    (req, res) => {
      try {
        const msg = EnvelopeType.decode(req.body as Buffer);
        const obj = EnvelopeType.toObject(msg, {
          longs: String,
          defaults: true,
        }) as any;

        const ev = obj.fileSystemEvent ?? {};
        const proc = ev.processInfo ?? {};
        const opType: number = ev.operationType ?? 0;
        const arch: number = proc.architecture ?? 0;

        const processPath: string = proc.path ?? "";
        let processName: string = obj.processExecutableName ?? "";
        if (!processName && processPath) {
          const sep = processPath.lastIndexOf("\\");
          const sep2 = processPath.lastIndexOf("/");
          const idx = Math.max(sep, sep2);
          processName = idx >= 0 ? processPath.slice(idx + 1) : processPath;
        }

        const stored: Omit<StoredEvent, "id"> = {
          receivedAt: new Date().toISOString(),
          agentInstanceId: obj.agentInstanceId ?? "",
          operationType: opType,
          operationName: OPERATION_NAMES[opType] ?? `Unknown(${opType})`,
          filePath: ev.filePath ?? "",
          pid: proc.pid ?? 0,
          processName,
          processPath,
          architecture: arch,
          architectureName: ARCH_NAMES[arch] ?? `Unknown(${arch})`,
          desiredAccess: ev.desiredAccess ?? 0,
          shareMode: ev.shareMode ?? 0,
          creationDisposition: ev.creationDisposition ?? 0,
          flagsAndAttributes: ev.flagsAndAttributes ?? 0,
          bytesToWrite: ev.bytesToWrite ?? 0,
          fileOffset: String(ev.fileOffset ?? "0"),
          copyBlock: opType === 2 && ev.copyBlock ? {
            destinationPath: String(ev.copyBlock.destinationPath),
            ruleId: String(ev.copyBlock.ruleId),
            ruleName: String(ev.copyBlock.ruleName),
            policyRevision: String(ev.copyBlock.policyRevision),
            attemptedAt: new Date(Number(ev.copyBlock.attemptedAtUnixMs)).toISOString(),
          } : undefined,
        };

        pushEvent(stored);
        res.sendStatus(200);
      } catch (err) {
        console.error("Failed to decode protobuf:", err);
        res.status(400).json({ error: "Invalid protobuf payload" });
      }
    }
  );

  app.get("/api/events", (_req, res) => {
    const source = _req.query.source as string | undefined;
    const operation = _req.query.operation as string | undefined;
    const rawProcess = _req.query.process;
    const processQuery =
      typeof rawProcess === "string"
        ? rawProcess
        : Array.isArray(rawProcess) && typeof rawProcess[0] === "string"
          ? rawProcess[0]
          : undefined;
    const page = parseInt(String(_req.query.page ?? "1"), 10) || 1;
    const pageSize = parseInt(String(_req.query.pageSize ?? "50"), 10) || 50;
    const body = getEventsPage(
      source,
      operation,
      page,
      pageSize,
      processQuery
    );
    res.json(body);
  });

  app.get("/api/sources", (_req, res) => {
    res.json(getSources());
  });

  /** Agent polls this (see agent_config.json policy.path, default /api/v1/policy). */
  app.get("/api/v1/policy", (_req, res) => {
    res.json(getPolicy());
  });

  app.put("/api/v1/policy", (req, res, next) => {
    try {
      res.json(setTargetProcesses(req.body?.target_processes));
    } catch (error) {
      if (error instanceof PolicyError) res.status(error.status).json({ error: error.message });
      else next(error);
    }
  });

  app.put("/api/v1/copy-rules", (req, res, next) => {
    try {
      res.json(setCopyRules(req.body?.copy_rules, req.body?.expected_revision));
    } catch (error) {
      if (error instanceof PolicyError) res.status(error.status).json({ error: error.message });
      else next(error);
    }
  });

  app.get("/api/v1/policy-status", (_req, res) => {
    res.set("Cache-Control", "no-store").json(getPolicyStatus());
  });

  app.post("/api/v1/policy-status", (req, res) => {
    if (!reportPolicyStatus(req.body)) {
      res.status(400).json({ error: "Invalid policy status" });
      return;
    }
    res.sendStatus(204);
  });

  if (!fs.existsSync(path.join(webDist, "index.html"))) {
    console.error(
      "PathWatch: web UI not built — run `npm run build` in PathWatch/web. Expected:",
      webDist
    );
  } else {
    console.log("PathWatch: serving UI from", webDist);
  }

  app.use(
    express.static(webDist, {
      setHeaders(res, filePath) {
        if (filePath.endsWith("index.html")) {
          res.setHeader("Cache-Control", "no-store");
        }
      },
    })
  );

  app.use((req, res, next) => {
    if (req.method !== "GET" && req.method !== "HEAD") return next();
    if (req.path.startsWith("/api")) return next();
    if (path.extname(req.path)) return next();
    res.sendFile(path.join(webDist, "index.html"), (err) => {
      if (err) next(err);
    });
  });

  const PORT = parseInt(process.env.PORT ?? "8080", 10);
  app.listen(PORT, () => {
    console.log(`PathWatch server listening on http://localhost:${PORT}`);
  });
}

main().catch((err) => {
  console.error("Fatal:", err);
  process.exit(1);
});
