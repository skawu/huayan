#!/usr/bin/env python3
# Huayan 结束前检查 Stop Hook（只读，真实证据驱动）。
#
# 官方协议（CodeBuddy IDE Hook User Guide / hook-development SKILL.md）：
#   - stdin JSON: {session_id, transcript_path, cwd, hook_event_name, stop_hook_active}
#   - 阻止停止: 输出 {"continue": false, "systemMessage": "..."} 且退出码 2
#   - 允许停止: 输出 {"continue": true} 且退出码 0
#   - 循环保护: stop_hook_active=true 表示本 Hook 已导致过一次继续，必须放行（避免无限续轮）
#
# 设计原则（回应 #3078 审查 6756169264）：
#   - 不依赖 Agent 自填的完成布尔值；所有判断来自真实证据：transcript、git 状态、构建/测试日志。
#   - 真实状态无法核验时，不虚报通过：以“无未完成信号则放行”（放行≠宣称已验证）。
#   - 仅对 Stop 事件生效；其余事件放行；异常 fail-open（退出码 0）以免破坏 IDE。
#
# 退出码约定（与 security-scan 等官方 Stop Hook 一致）：0=允许停止；2=阻止停止。

import json
import os
import re
import subprocess
import sys

TRANSCRIPT_MAX_TAIL = 2 * 1024 * 1024
TRANSCRIPT_MAX_SIZE = 200 * 1024 * 1024

COMPLETION_RE = re.compile(
    r"(本轮.*完成|任务完成|目标完成|全部完成|已交付|已验证通过|\bdone\b|all pass|全部通过|验收通过)", re.IGNORECASE)
PENDING_RE = re.compile(
    r"(仍需要|还需要|未完成|待完成|待办|todo|仍有.*工作|尚未.*完成|not done|remaining|还需)", re.IGNORECASE)
PERMISSION_REQ_RE = re.compile(
    r"(需要.*权限|请授权|申请.*权限|需要.*桌面|需要.*访问|需要.*批准|permission.*required)", re.IGNORECASE)
PERMISSION_GRANT_RE = re.compile(
    r"(已授权|已批准|已同意|可以.*执行|允许.*执行|granted|approved|已获得.*授权)", re.IGNORECASE)
HUMAN_STOP_RE = re.compile(
    r"(停止任务|请停止|结束任务|停止吧|end the task|stop now|please stop|够了|收工)", re.IGNORECASE)
TIMING_RE = re.compile(r"(耗时分析|耗时复盘|时间统计)", re.IGNORECASE)
# 只检查格式标识：总耗时来源、未测标识或 UNKNOWN；不验证时间真实性。
TIMING_SOURCE_RE = re.compile(r"(总耗时|实测|UNKNOWN|未显示总耗时)", re.IGNORECASE)
WRAPUP_RE = re.compile(
    r"(实际成果|验证结果|验收结果|阻塞|回执|PR链接|PR 链接|交付|已完成|提交|推送|本轮|结果|结论|摘要)",
    re.IGNORECASE)


def _log(msg):
    print("[stop-check] " + msg, file=sys.stderr)


def read_transcript_messages(path):
    try:
        size = os.path.getsize(path)
    except OSError:
        return []
    if size > TRANSCRIPT_MAX_SIZE:
        _log("transcript 过大，拒绝: %s" % path)
        return []
    try:
        with open(path, "rb") as f:
            if size > TRANSCRIPT_MAX_TAIL:
                f.seek(size - TRANSCRIPT_MAX_TAIL)
                f.readline()
            data = f.read()
    except OSError as e:
        _log("transcript 读取失败: %s" % e)
        return []
    messages = []
    for line in data.splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            obj = json.loads(line)
        except Exception:
            continue
        role = obj.get("role") or obj.get("type") or ""
        messages.append({"role": role, "text": _extract_text(obj)})
    return messages


def _extract_text(obj):
    parts = []
    msg = obj.get("message") if isinstance(obj.get("message"), dict) else obj
    content = msg.get("content")
    if isinstance(content, str):
        parts.append(content)
    elif isinstance(content, list):
        for part in content:
            if not isinstance(part, dict):
                continue
            t = part.get("type")
            if t == "text":
                parts.append(part.get("text", ""))
            elif t == "tool_use":
                parts.append(json.dumps(part.get("input", {}), ensure_ascii=False))
            elif t == "tool_result":
                rc = part.get("content")
                if isinstance(rc, str):
                    parts.append(rc)
                elif isinstance(rc, list):
                    for sp in rc:
                        if isinstance(sp, dict) and sp.get("type") == "text":
                            parts.append(sp.get("text", ""))
    if obj.get("tool"):
        parts.append(json.dumps(obj.get("tool_input", {}), ensure_ascii=False))
    return "\n".join(p for p in parts if p)


def analyze_transcript(messages):
    completion_claim = False
    pending_marker = False
    permission_req = False
    permission_grant = False
    human_stop = False
    latest_assistant_text = ""
    for m in messages:
        text = m.get("text", "")
        if not text:
            continue
        role = str(m.get("role") or "").lower()
        if role in ("assistant", "model", "ai"):
            latest_assistant_text = text
        if COMPLETION_RE.search(text):
            completion_claim = True
        if PENDING_RE.search(text):
            pending_marker = True
        if PERMISSION_REQ_RE.search(text):
            permission_req = True
        if PERMISSION_GRANT_RE.search(text):
            permission_grant = True
        if m.get("role") == "user" and HUMAN_STOP_RE.search(text):
            human_stop = True
    wrapup = bool(latest_assistant_text) and bool(WRAPUP_RE.search(latest_assistant_text))
    has_timing = bool(TIMING_RE.search(latest_assistant_text))
    timing_missing = wrapup and not has_timing
    timing_source_missing = wrapup and has_timing \
        and not bool(TIMING_SOURCE_RE.search(latest_assistant_text))
    return {
        "completion_claim": completion_claim,
        "pending_marker": pending_marker,
        "permission_unanswered": permission_req and not permission_grant,
        "human_stop": human_stop,
        "timing_missing": timing_missing,
        "timing_source_missing": timing_source_missing,
    }


def git_dirty(cwd):
    try:
        r = subprocess.run(["git", "status", "--porcelain"], cwd=cwd,
                           capture_output=True, text=True, timeout=8)
        return r.returncode == 0 and bool(r.stdout.strip())
    except Exception:
        return False


def git_unpushed(cwd):
    try:
        r = subprocess.run(["git", "rev-list", "--count", "@{upstream}..HEAD"],
                           cwd=cwd, capture_output=True, text=True, timeout=8)
        if r.returncode != 0:
            return False
        try:
            return int(r.stdout.strip()) > 0
        except ValueError:
            return False
    except Exception:
        return False


def build_log_pass(cwd):
    try:
        files = [f for f in os.listdir(cwd)
                 if f.startswith("build") and f.endswith(".log")]
    except OSError:
        return False
    if not files:
        return False
    files.sort(key=lambda f: os.path.getmtime(os.path.join(cwd, f)), reverse=True)
    latest = os.path.join(cwd, files[0])
    try:
        with open(latest, "r", encoding="utf-8", errors="replace") as fh:
            content = fh.read()
    except OSError:
        return False
    low = content.lower()
    if "tests passed" in low or "全部通过" in content or "all pass" in low:
        if "failed" in low or "error c" in low:
            return False
        return True
    return False


def collect_facts(input_json, cwd):
    transcript_path = input_json.get("transcript_path") or ""
    messages = read_transcript_messages(transcript_path) if transcript_path else []
    tx = analyze_transcript(messages)
    return {
        "transcript_present": bool(messages),
        "build_log_pass": build_log_pass(cwd),
        "git_dirty": git_dirty(cwd),
        "git_unpushed": git_unpushed(cwd),
        "completion_claim": tx["completion_claim"],
        "pending_marker": tx["pending_marker"],
        "permission_unanswered": tx["permission_unanswered"],
        "human_stop": tx["human_stop"],
        "timing_missing": tx["timing_missing"],
        "timing_source_missing": tx["timing_source_missing"],
    }


def decide(facts, stop_hook_active):
    # 1) 已在续轮循环：放行（循环保护，绝不无限续轮）
    if stop_hook_active:
        return True, "stop_hook_active=true，放行以避免无限续轮（循环保护）"
    # 2) 人工主动停止：尊重，但有界结束（不反复催促）
    if facts["human_stop"]:
        return True, "检测到人工停止指令，有界结束（尊重 Human 决策）"

    # 3) 仍有可自主执行工作（git 未提交/未推送、未完成标记、或声明完成但证据不足）
    #    即便 transcript 提及“请授权/需要权限”等字样，也不因此放行；必须先收敛本地工作。
    signals = []
    if facts["git_dirty"]:
        signals.append("未提交改动")
    if facts["git_unpushed"]:
        signals.append("未推送提交")
    if facts["pending_marker"]:
        signals.append("未完成标记")
    if facts["timing_missing"]:
        signals.append("最终回复含收口/交付语义但缺少强制「耗时分析」段（见 .codebuddy/rules/response-timing-checklist.md）")
    if facts["timing_source_missing"]:
        signals.append("耗时分析未声明总耗时来源/UNKNOWN格式标识；Hook 仅检查格式，不验证时间真实性")

    gaps = []
    if facts["completion_claim"]:
        # 构建/测试实证只认“真实构建日志”，不应由 transcript 提及 build.cmd/ctest 等字样替代。
        if not facts["build_log_pass"]:
            gaps.append("缺少构建/测试实证（需真实构建日志，仅提及 build.cmd/ctest 不算）")
        if facts["git_dirty"]:
            gaps.append("存在未提交改动")
        if facts["git_unpushed"]:
            gaps.append("存在未推送提交")
        if facts["pending_marker"]:
            gaps.append("transcript 仍有未完成标记")

    if signals or gaps:
        reasons = list(signals) + list(gaps)
        return False, "仍有可自主执行工作未收敛：" + "；".join(reasons)

    # 4) 无本地未收敛工作，但存在未获授权的真实权限/资源阻断 -> 有界结束（不再催促）
    if facts["permission_unanswered"]:
        return True, ("真实权限/资源阻断（transcript 中存在未获授权的权限请求）且本地已无其余可自主执行工作；"
                     "有界结束，已说明所需唯一授权，不再催促")

    # 5) 正常完成或无未完成信号 -> 放行（放行≠宣称已验证）
    if facts["completion_claim"]:
        return True, "真实完成证据齐全（构建/测试通过、已提交、已同步、无未完成标记）"
    return True, ""


def main():
    raw = ""
    try:
        raw = sys.stdin.read()
    except Exception:
        raw = ""
    input_json = {}
    if raw.strip():
        try:
            input_json = json.loads(raw)
        except Exception as e:
            _log("stdin JSON 解析失败: %s" % e)
    event = input_json.get("hook_event_name") or "Stop"
    if event not in ("Stop", "stop", "PreStop", "pre_stop"):
        print(json.dumps({"continue": True, "systemMessage": ""}, ensure_ascii=False))
        sys.exit(0)
    cwd = input_json.get("cwd") or os.getcwd()
    stop_hook_active = bool(input_json.get("stop_hook_active", False))
    try:
        facts = collect_facts(input_json, cwd)
        allow, reason = decide(facts, stop_hook_active)
    except Exception as e:
        _log("决策异常，fail-open: %s" % e)
        print(json.dumps({"continue": True,
                          "systemMessage": "结束前检查异常，无法核验真实状态，请人工确认"}, ensure_ascii=False))
        sys.exit(0)
    if allow:
        msg = reason if reason else "结束前检查通过"
        print(json.dumps({"continue": True, "systemMessage": msg}, ensure_ascii=False))
        sys.exit(0)
    print(json.dumps({"continue": False, "systemMessage": reason, "reason": reason}, ensure_ascii=False))
    print(reason, file=sys.stderr)
    sys.exit(2)


if __name__ == "__main__":
    main()
