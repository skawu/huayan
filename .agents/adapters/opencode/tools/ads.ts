// HUAYAN-MANAGED: opencode-huayan-ads-tools
// Thin OpenCode adapter only. Canonical ADS policy/ownership lives in tools/ai-governance.
// Intentionally no @opencode-ai/plugin import: OpenCode's registry accepts plain
// {description,args,execute} definitions, so the governed Host does not depend
// on npm/network availability just to load the ADS action seam.
import { spawnSync } from "node:child_process"

const stringArg = (description) => ({ type: "string", description })

function brokerEnvironment() {
  const env = { ...process.env }
  // The Host forces npm offline only for OpenCode's own config dependency probe.
  // Do not leak that transport-hardening detail into ADS-authorized task commands.
  delete env.npm_config_offline
  delete env.NPM_CONFIG_OFFLINE
  return env
}

function invoke(operation, payload) {
  const python = process.env.HUAYAN_ADS_PYTHON
  const broker = process.env.HUAYAN_ADS_BROKER
  const root = process.env.HUAYAN_ADS_REPO_ROOT
  if (!python || !broker || !root) {
    throw new Error("ADS_HOST_CONTEXT_MISSING: maintained Host launcher did not bind broker/python/repo root")
  }
  const child = spawnSync(
    python,
    ["-B", broker, operation, "--json-stdin"],
    {
      cwd: root,
      env: brokerEnvironment(),
      encoding: "utf-8",
      input: JSON.stringify(payload),
      windowsHide: true,
    },
  )
  const stdout = (child.stdout || "").trim()
  const stderr = (child.stderr || "").trim()
  if (child.error) {
    throw new Error(`ADS_BROKER_SPAWN_FAILED: ${child.error.message}`)
  }
  if (child.status !== 0) {
    throw new Error(`ADS_BROKER_REFUSED(rc=${child.status}): ${stderr || stdout || "no evidence"}`)
  }
  if (!stdout) {
    throw new Error("ADS_BROKER_EMPTY_RESULT: broker returned no machine evidence")
  }
  return stdout
}

export const context = {
  description: "Read the exact current Huayan ADS Assignment/Authority for this Executor runtime.",
  args: {},
  async execute() {
    return invoke("context", {})
  },
}

export const edit = {
  description: "Apply one ADS-authorized exact text replacement in a tracked file. Direct OpenCode edit/write/patch is disabled.",
  args: {
    path: stringArg("Repository-relative tracked file path"),
    oldText: stringArg("Exact existing text that must match once"),
    newText: stringArg("Replacement text"),
  },
  async execute(args) {
    return invoke("edit", { path: args.path, old_text: args.oldText, new_text: args.newText })
  },
}

export const run = {
  description: "Run one ADS-authorized argv-only command/build/test/Git action. Command success never terminalizes the Task.",
  args: {
    argvJson: stringArg("JSON array of argv strings; shell command strings are forbidden"),
  },
  async execute(args) {
    return invoke("run", { argv_json: args.argvJson })
  },
}

export const terminal = {
  description: "Explicitly publish the semantic Task Result after DoD/evidence are real. This is the only terminal action.",
  args: {
    status: stringArg("waiting-review | blocked | needs-decision | failed-mechanical"),
    summary: stringArg("Concise factual terminal summary or blocking/decision reason"),
    evidenceJson: stringArg("JSON object keyed by canonical evidence_id; required runtime proof entries must include kind, evidence_id, assertion, command, exit_code"),
  },
  async execute(args) {
    return invoke("terminal", {
      status: args.status,
      summary: args.summary,
      evidence_json: args.evidenceJson,
    })
  },
}
