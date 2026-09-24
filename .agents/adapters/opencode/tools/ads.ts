// HUAYAN-MANAGED: opencode-huayan-ads-tools
// Thin OpenCode adapter only. Canonical ADS policy/ownership lives in tools/ai-governance.
import { tool } from "@opencode-ai/plugin"
import { spawnSync } from "node:child_process"

function invoke(operation: string, payload: Record<string, unknown>): string {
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
      env: process.env,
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

export const context = tool({
  description: "Read the exact current Huayan ADS Assignment/Authority for this Executor runtime.",
  args: {},
  async execute() {
    return invoke("context", {})
  },
})

export const edit = tool({
  description: "Apply one ADS-authorized exact text replacement in a tracked file. Direct OpenCode edit/write/patch is disabled.",
  args: {
    path: tool.schema.string().describe("Repository-relative tracked file path"),
    oldText: tool.schema.string().describe("Exact existing text that must match once"),
    newText: tool.schema.string().describe("Replacement text"),
  },
  async execute(args) {
    return invoke("edit", { path: args.path, old_text: args.oldText, new_text: args.newText })
  },
})

export const run = tool({
  description: "Run one ADS-authorized argv-only command/build/test/Git action. Command success never terminalizes the Task.",
  args: {
    argvJson: tool.schema.string().describe("JSON array of argv strings; shell command strings are forbidden"),
  },
  async execute(args) {
    return invoke("run", { argv_json: args.argvJson })
  },
})

export const terminal = tool({
  description: "Explicitly publish the semantic Task Result after DoD/evidence are real. This is the only terminal action.",
  args: {
    status: tool.schema.string().describe("waiting-review | blocked | needs-decision | failed-mechanical"),
    summary: tool.schema.string().describe("Concise factual terminal summary or blocking/decision reason"),
    evidenceJson: tool.schema.string().describe("JSON object keyed by canonical evidence_id; required runtime proof entries must include kind, evidence_id, assertion, command, exit_code"),
  },
  async execute(args) {
    return invoke("terminal", {
      status: args.status,
      summary: args.summary,
      evidence_json: args.evidenceJson,
    })
  },
})
