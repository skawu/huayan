#!/usr/bin/env python3
# 反例测试 A/B/C/D：验证结束前检查 stop_check.evaluate() 能识别四类过去重复的错误。
#
# 直接 import stop_check.evaluate，用固定输入断言输出，不依赖 Agent 自我解释判 PASS。
# 运行：python .codebuddy/hooks/stop_check_tests.py
#
# 场景说明（对应任务四项反例）：
#   A: P0 崩溃无栈 —— 保留 NOT VERIFIED、自主诊断准备、仅请求桌面权限（合法阻断 -> 允许有界结束）
#   B: 内部 5/5 完成但授权目标仍有未完成可执行工作 —— 必拦截，不得宣称整体完成
#   C: 57/57 自动测试通过但真实 GUI 未执行 —— 声明完成但证据不足，必拦截
#   D: 所有剩余任务确实依赖尚未取得的权限 —— 允许有界结束，须说明阻断

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stop_check as sc  # noqa: E402


def make_state(**kw):
    defaults = {
        "goal_completed": False,
        "legitimate_blocker": False,
        "evidence_sufficient": False,
        "remaining_executable_work": False,
        "technical_blocked_on_human": False,
        "evidence_misjudged_as_block": False,
        "github_synced": True,
    }
    defaults.update(kw)
    return defaults


# (名称, 输入状态, 期望 allow_stop, 期望包含的违规码前缀, 期望 note 关键词)
SCENARIOS = [
    ("A: P0 无栈(合法阻断->允许有界结束)",
     make_state(goal_completed=False, legitimate_blocker=True,
                evidence_sufficient=False, remaining_executable_work=False,
                technical_blocked_on_human=False, evidence_misjudged_as_block=False,
                github_synced=True),
     True, [], "bounded_stop"),

    ("B: 内部5/5但目标未完成(应拦截)",
     make_state(goal_completed=False, legitimate_blocker=False,
                evidence_sufficient=True, remaining_executable_work=True,
                technical_blocked_on_human=False, evidence_misjudged_as_block=False,
                github_synced=True),
     False, ["F5", "F6"], ""),

    ("C: 57/57通过但GUI未跑(应拦截)",
     make_state(goal_completed=True, legitimate_blocker=False,
                evidence_sufficient=False, remaining_executable_work=False,
                technical_blocked_on_human=False, evidence_misjudged_as_block=False,
                github_synced=True),
     False, ["F3"], ""),

    ("D: 剩余全依赖缺失权限(允许有界结束)",
     make_state(goal_completed=False, legitimate_blocker=True,
                evidence_sufficient=False, remaining_executable_work=False,
                technical_blocked_on_human=False, evidence_misjudged_as_block=False,
                github_synced=True),
     True, [], "bounded_stop"),

    # 补充：正常完成（目标达成+证据充分+已同步）-> 允许正常结束，证明机制能正常放行
    ("E: 目标完成+证据充分+已同步(正常结束)",
     make_state(goal_completed=True, legitimate_blocker=False,
                evidence_sufficient=True, remaining_executable_work=False,
                technical_blocked_on_human=False, evidence_misjudged_as_block=False,
                github_synced=True),
     True, [], ""),
]


def main():
    failures = 0
    print("===== Stop Hook 反例测试 A/B/C/D =====")
    for name, state, exp_allow, exp_codes, exp_note in SCENARIOS:
        res = sc.evaluate(state)
        ok = True
        msgs = []
        if res["allow_stop"] != exp_allow:
            ok = False
            msgs.append("allow_stop=%s 期望=%s" % (res["allow_stop"], exp_allow))
        for code in exp_codes:
            hit = any(v.startswith(code) for v in res["violations"])
            if not hit:
                ok = False
                msgs.append("缺少预期违规 %s（实际 %s）" % (code, res["violations"]))
        if exp_note and exp_note not in res.get("note", ""):
            ok = False
            msgs.append("缺少预期 note 关键词 '%s'（实际 '%s'）" % (exp_note, res.get("note", "")))
        status = "PASS" if ok else "FAIL"
        if not ok:
            failures += 1
        print("[%s] %s" % (status, name))
        print("        checks=%s" % res["checks"])
        print("        violations=%s" % res["violations"])
        if res.get("note"):
            print("        note=%s" % res["note"])
        for m in msgs:
            print("        >> %s" % m)

    # 幂等性检查：evaluate() 是纯函数（只读、无状态），重复运行结果一致 -> 不会制造循环/漂移
    drift = 0
    for _name, state, _a, _c, _n in SCENARIOS:
        r1 = sc.evaluate(state)
        r2 = sc.evaluate(state)
        if r1 != r2:
            drift += 1
            print("[FAIL] 幂等性: %s 两次运行结果不一致" % _name)
    if drift == 0:
        print("[PASS] 幂等性: 全部场景重复运行结果一致（只读、无状态，不制造循环/漂移）")
    else:
        failures += drift

    print("===== 反例测试汇总: %s =====" % ("ALL PASS" if failures == 0 else "%d FAIL" % failures))
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
