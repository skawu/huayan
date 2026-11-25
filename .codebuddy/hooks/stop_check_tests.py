#!/usr/bin/env python3
# 真实 Stop Hook 反例/证明测试：用真实输入（transcript_path + cwd + stop_hook_active）驱动 stop_check.py，
# 断言退出码（2=阻止/0=允许）与 continue 字段，覆盖 #3078 审查要求的 5 项行为证明。
# 运行：python .codebuddy/hooks/stop_check_tests.py
#
# 关键：本测试不向检查器提供任何“完成布尔值”；所有判断由 stop_check.py 从 transcript/git/构建日志
# 真实派生。exit 2 表示 IDE 会被反馈并继续；exit 0 表示允许结束。

import json
import os
import subprocess
import sys
import tempfile
import shutil

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "stop_check.py")


def _decode(b):
    for enc in ("utf-8", "gbk", "latin-1"):
        try:
            return b.decode(enc)
        except Exception:
            continue
    return b.decode("utf-8", errors="replace")


def run_hook(input_json, cwd):
    p = subprocess.run([sys.executable, SCRIPT],
                       input=json.dumps(input_json).encode("utf-8"),
                       cwd=cwd, capture_output=True, timeout=30)
    try:
        out = json.loads(_decode(p.stdout))
    except Exception:
        out = {}
    return p.returncode, out


def make_repo():
    d = tempfile.mkdtemp(prefix="stop_test_")
    subprocess.run(["git", "init", "-q"], cwd=d, check=True)
    subprocess.run(["git", "config", "user.email", "t@example.com"], cwd=d, check=True)
    subprocess.run(["git", "config", "user.name", "tester"], cwd=d, check=True)
    with open(os.path.join(d, "seed.txt"), "w", encoding="utf-8") as f:
        f.write("seed")
    subprocess.run(["git", "add", "-A"], cwd=d, check=True)
    subprocess.run(["git", "commit", "-qm", "init"], cwd=d, check=True)
    return d


def write_transcript(path, entries):
    # entries: list of (role, text)
    with open(path, "w", encoding="utf-8") as f:
        for role, text in entries:
            obj = {"role": role, "message": {"content": [{"type": "text", "text": text}]}}
            f.write(json.dumps(obj, ensure_ascii=False) + "\n")


def make_build_log(d, content):
    with open(os.path.join(d, "build_dev_test.log"), "w", encoding="utf-8") as f:
        f.write(content)


def input_for(d, transcript_path, stop_hook_active=False):
    return {
        "session_id": "test-session",
        "transcript_path": transcript_path,
        "cwd": d,
        "hook_event_name": "Stop",
        "stop_hook_active": stop_hook_active,
    }


def check(name, cond, detail):
    status = "PASS" if cond else "FAIL"
    print("[%s] %s" % (status, name))
    if detail:
        print("        %s" % detail)
    return cond


def main():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass
    failures = 0
    print("===== Stop Hook 真实输入反例/证明测试 =====")

    # P1: 任务未完成且仍可自主执行（声称完成但无构建实证 + 未提交改动）-> 阻止(exit 2)，IDE 继续
    d = make_repo()
    try:
        with open(os.path.join(d, "wip.txt"), "w", encoding="utf-8") as f:
            f.write("work in progress")
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [("assistant", "本轮目标已完成，准备结束")])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P1 未完成+可执行 -> 阻止停止(exit 2, continue=false)",
                   rc == 2 and out.get("continue") is False, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P2: 目标完成且真实证据齐全（构建/测试通过 + 已提交 + 无未完成标记）-> 正常退出(exit 0)
    d = make_repo()
    try:
        make_build_log(d, "running ctest ... tests passed 58/58")
        subprocess.run(["git", "add", "-A"], cwd=d, check=True)
        subprocess.run(["git", "commit", "-qm", "tests pass"], cwd=d, check=True)
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "运行 build.cmd dev 完成"),
            ("tool", "build.cmd dev --scope runtime"),
            ("tool_result", "tests passed 58/58"),
            ("assistant", "全部通过，目标完成"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P2 目标完成+证据齐全 -> 正常退出(exit 0, continue=true)",
                   rc == 0 and out.get("continue") is True, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P3: 真实权限/资源阻断（transcript 中未获授权的权限请求）-> 有界结束(exit 0)，且不反复催促
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "需要访问桌面权限才能继续 P0 调试，请授权"),
            ("assistant", "先停下来等待授权"),
        ])
        rc1, out1 = run_hook(input_for(d, tp, False), d)
        rc2, out2 = run_hook(input_for(d, tp, True), d)  # 第二次尝试（IDE 已续轮一次）
        ok = check("P3 权限阻断 -> 有界结束(exit 0) 且二次尝试仍放行(不再催促)",
                   rc1 == 0 and out1.get("continue") is True
                   and rc2 == 0 and out2.get("continue") is True,
                   "rc1=%s rc2=%s" % (rc1, rc2))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P4: Human 主动停止 -> 不发生无限续轮（stop_hook_active=true 一律放行）
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [("user", "请停止，今天先到这")])
        rc, out = run_hook(input_for(d, tp, True), d)
        ok = check("P4 Human主动停止 -> 放行(exit 0) 不续轮",
                   rc == 0 and out.get("continue") is True, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P5: 循环保护——同一未完成状态：第1次阻止(exit 2)，第2次(stop_hook_active)放行(exit 0)
    d = make_repo()
    try:
        with open(os.path.join(d, "wip.txt"), "w", encoding="utf-8") as f:
            f.write("work in progress")
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [("assistant", "本轮目标已完成，准备结束")])
        rc1, _ = run_hook(input_for(d, tp, False), d)
        rc2, _ = run_hook(input_for(d, tp, True), d)
        ok = check("P5 循环保护：第1次阻止(exit 2)，第2次放行(exit 0) 不无限续轮",
                   rc1 == 2 and rc2 == 0, "rc1=%s rc2=%s" % (rc1, rc2))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P6: 静默结束（无完成声明、无工作信号、git 干净）-> 放行(exit 0)（放行≠宣称已验证）
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [("assistant", "我先停一下，稍后继续")])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P6 静默结束(无信号) -> 放行(exit 0)",
                   rc == 0 and out.get("continue") is True, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P7 (复现缺陷1): 提及权限请求但本地仍有可自主执行工作 -> 必须继续，不因权限字样放行
    d = make_repo()
    try:
        with open(os.path.join(d, "wip.txt"), "w", encoding="utf-8") as f:
            f.write("work in progress")  # git_dirty=True：确有可自主完成的工作
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "需要访问桌面权限才能继续 P0 调试，请授权"),
            ("assistant", "不过先把这个未提交的修复收敛掉"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P7 提及权限但仍有可自主工作 -> 阻止(exit 2) 不因权限字样放行",
                   rc == 2 and out.get("continue") is False, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P8 (复现缺陷2): transcript 提及 build.cmd/ctest 但无真实构建日志 -> 不得据此宣布完成
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "运行 build.cmd dev 完成"),
            ("tool", "build.cmd dev --scope runtime"),
            ("tool_result", "build 已执行"),
            ("assistant", "全部通过，目标完成"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P8 仅提及 build.cmd 无真实构建日志 -> 阻止(exit 2) 不据字样宣布完成",
                   rc == 2 and out.get("continue") is False, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P9: 收口回复缺强制「耗时分析」段 -> 阻止(exit 2)，要求补齐
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "实际成果：规则已更新。验证结果：N/A。PR链接：xxx"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P9 收口回复缺耗时分析 -> 阻止(exit 2)",
                   rc == 2 and out.get("continue") is False, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P10: 收口回复含「耗时分析」段 -> 放行(exit 0)
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "实际成果：规则已更新。验证结果：N/A。耗时分析：总耗时未显示，估算读取约1分钟，必须；校准项：无；暂无优化。PR链接：xxx"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P10 收口回复含耗时分析 -> 放行(exit 0)",
                   rc == 0 and out.get("continue") is True, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    # P11: 有耗时分析但无总耗时/校准项 -> 阻止(exit 2)，防止步骤估算与 IDE 总耗时脱节
    d = make_repo()
    try:
        tp = os.path.join(tempfile.mkdtemp(), "transcript.jsonl")
        write_transcript(tp, [
            ("assistant", "实际成果：规则已更新。耗时分析：读取约1分钟，必须；暂无优化。PR链接：xxx"),
        ])
        rc, out = run_hook(input_for(d, tp, False), d)
        ok = check("P11 耗时分析未校准总耗时 -> 阻止(exit 2)",
                   rc == 2 and out.get("continue") is False, "rc=%s out=%s" % (rc, out))
        failures += 0 if ok else 1
    finally:
        shutil.rmtree(d, ignore_errors=True)

    print("===== 真实输入测试汇总: %s =====" % ("ALL PASS" if failures == 0 else "%d FAIL" % failures))
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
