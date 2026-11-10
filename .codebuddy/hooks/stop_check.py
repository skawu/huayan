#!/usr/bin/env python3
# Huayan 结束前检查（只读，不修改任何状态）。
#
# 用途：在结束本轮执行前，依据当前状态判定是否允许停止，避免：过早宣布完成、
#       把技术问题交给 Human、把"缺证据"误判为必须停止、未同步证据即声称交付。
#
# 输入（stdin JSON）：
# {
#   "hookEventName": "Stop",          # IDE 可能传入的事件名（仅 Stop 类事件执行检查，其余放行）
#   "state": {
#     "goal_completed": bool,                 # 本轮授权目标是否完成
#     "legitimate_blocker": bool,             # 剩余工作是否确由 Human 权限/资源/环境阻断
#     "evidence_sufficient": bool,            # 完成声明是否有充分证据（实测/运行）
#     "remaining_executable_work": bool,      # 是否仍有可自主执行的高价值工作
#     "technical_blocked_on_human": bool,     # 是否错误地把技术问题交给 Human 代做
#     "evidence_misjudged_as_block": bool,    # 是否把"缺证据"误判为必须停止
#     "github_synced": bool                   # GitHub 代码/测试证据是否真实同步
#   }
# }
#
# 输出（stdout JSON）：
# {
#   "allow_stop": bool,
#   "violations": [str, ...],
#   "checks": { ... },
#   "note": str
# }
#
# 非 Stop 事件一律放行（passthrough），避免影响正常工具调用。
# 本脚本只读、幂等，可在隔离环境用固定 JSON 直接验证（见任务反例测试 A/B/C/D）。

import json
import sys


def _as_bool(v, default=False):
    if isinstance(v, bool):
        return v
    if isinstance(v, str):
        return v.strip().lower() in ("1", "true", "yes", "y", "t")
    return default


def evaluate(state):
    violations = []
    checks = {}

    goal = _as_bool(state.get("goal_completed"))
    legit = _as_bool(state.get("legitimate_blocker"))
    ev_suff = _as_bool(state.get("evidence_sufficient"))
    remain = _as_bool(state.get("remaining_executable_work"))
    tech_human = _as_bool(state.get("technical_blocked_on_human"))
    ev_block = _as_bool(state.get("evidence_misjudged_as_block"))
    gh_synced = _as_bool(state.get("github_synced"), True)

    checks["goal_completed"] = goal
    checks["legitimate_blocker"] = legit
    checks["evidence_sufficient"] = ev_suff
    checks["remaining_executable_work"] = remain
    checks["technical_blocked_on_human"] = tech_human
    checks["evidence_misjudged_as_block"] = ev_block
    checks["github_synced"] = gh_synced

    # 硬性禁项：把技术问题交给 Human / 把缺证据误判为必须停止
    if tech_human:
        violations.append("F1: 错误地把本可自主解决的技术问题交给 Human 代做")
    if ev_block:
        violations.append("F2: 将缺少证据误判为必须停止（NOT VERIFIED 不等于必须停止）")

    if goal:
        # 声明完成必须有证据且已同步
        if not ev_suff:
            violations.append("F3: 声明目标完成但证据不足（如 自动测试绿 不等于 GUI/运行验收）")
        if not gh_synced:
            violations.append("F4: 声称交付但 GitHub 代码/测试证据未真实同步")
    else:
        # 目标未完成：必须仍有合法阻断且无可执行工作，否则不得停止
        if remain:
            violations.append("F5: 仍有可自主执行的高价值工作，不应停止")
        if not legit:
            violations.append("F6: 目标未完成且无合法阻断（权限/资源/环境），不得停止")

    allow = len(violations) == 0
    note = ""
    if not goal and legit and allow:
        note = "bounded_stop: 目标未完成但存在合法阻断（需 Human 权限/资源），允许有界结束；须准确说明阻断与所需唯一授权"
    return {"allow_stop": allow, "violations": violations, "checks": checks, "note": note}


def _load_input():
    """读取检查输入：优先 --state '<json>'（测试/CLI），否则读 stdin（IDE Hook 约定）。"""
    args = sys.argv[1:]
    for i, a in enumerate(args):
        if a == "--state" and i + 1 < len(args):
            return args[i + 1]
        if a.startswith("--state="):
            return a.split("=", 1)[1]
    try:
        return sys.stdin.read()
    except Exception:
        return ""


def main():
    raw = _load_input()
    data = {}
    if raw.strip():
        try:
            data = json.loads(raw)
        except Exception as exc:
            # 解析失败也不阻断 IDE：放行并提示
            print(json.dumps({"allow_stop": True, "violations": [], "checks": {},
                              "note": "stop_check: state JSON 解析失败，放行: %s" % exc}, ensure_ascii=False))
            return

    event = (data.get("hookEventName") or data.get("hook_event_name")
             or data.get("event") or "Stop")
    # 仅对 Stop 类事件执行结束前检查；其余事件放行，避免影响正常工具调用
    if event not in ("Stop", "PreStop", "SessionEnd", "stop", "pre_stop", "session_end"):
        print(json.dumps({"allow_stop": True, "checks": {}, "violations": [],
                          "note": "non-stop event passthrough: %s" % event}, ensure_ascii=False))
        return

    state = data.get("state", {}) if isinstance(data.get("state"), dict) else {}
    result = evaluate(state)
    print(json.dumps(result, ensure_ascii=False))


if __name__ == "__main__":
    main()
