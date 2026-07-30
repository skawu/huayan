"""Command line interface for the Huayan build orchestrator.

This is the only Python entry point invoked by ``build.cmd``. It performs
argument parsing, dispatch and exit-code propagation. No build logic lives
here; everything is delegated to :mod:`huayan_build.orchestrator`.
"""

from __future__ import annotations

import argparse
import sys
from typing import Optional, Sequence

from . import orchestrator as orchestrator_mod


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="huayan_build",
        description="Huayan 统一构建编排器（由 build.cmd 调用）。",
    )
    sub = parser.add_subparsers(dest="command", required=True)

    def add_recipe(p, default: str) -> None:
        p.add_argument("--recipe", default=default, help="Recipe 名称（默认 %(default)s）")
        p.add_argument("--verbose", action="store_true", help="输出调试信息")

    p_doctor = sub.add_parser("doctor", help="环境体检")
    add_recipe(p_doctor, "dev")

    p_env = sub.add_parser("env", help="输出机器/人类可读环境信息")
    add_recipe(p_env, "dev")
    p_env.add_argument("--machine", action="store_true", help="输出机器可读 JSON")

    p_explain = sub.add_parser("explain", help="输出构建计划（不执行）")
    add_recipe(p_explain, "dev")

    p_verify = sub.add_parser("verify", help="静态校验（不执行完整构建）")
    add_recipe(p_verify, "dev")

    p_dev = sub.add_parser("dev", help="开发流水线：配置/构建/测试/安装/smoke")
    add_recipe(p_dev, "dev")

    p_release = sub.add_parser("release", help="发布流水线：构建/安装/打包/验证")
    add_recipe(p_release, "release")

    p_nightly = sub.add_parser("nightly", help="夜间全量流水线：全平台全量构建/测试/安装")
    add_recipe(p_nightly, "nightly-full-platform")

    p_report = sub.add_parser("report", help="显示最近一次构建报告")

    p_ci = sub.add_parser("ci", help="CI 流水线（统一入口）")
    p_ci.add_argument("--recipe", required=True, help="CI Recipe 名称")
    p_ci.add_argument("--verbose", action="store_true", help="输出调试信息")

    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    parser = build_parser()
    args = parser.parse_args(argv)

    command = args.command
    verbose = getattr(args, "verbose", False)

    try:
        if command == "doctor":
            return orchestrator_mod.run_doctor(args.recipe, verbose=verbose)
        if command == "env":
            return orchestrator_mod.run_env(args.recipe, machine=args.machine)
        if command == "explain":
            return orchestrator_mod.run_explain(args.recipe)
        if command == "verify":
            return orchestrator_mod.run_verify(args.recipe, verbose=verbose)
        if command == "dev":
            return orchestrator_mod.run_dev(args.recipe, verbose=verbose)
        if command == "release":
            return orchestrator_mod.run_release(args.recipe, verbose=verbose)
        if command == "nightly":
            return orchestrator_mod.run_nightly(args.recipe, verbose=verbose)
        if command == "report":
            return orchestrator_mod.run_report()
        if command == "ci":
            return orchestrator_mod.run_ci(args.recipe, verbose=verbose)
    except orchestrator_mod.BuildError as exc:  # pragma: no cover - safety net
        from . import log as log_mod

        log_mod.configure_logging()
        log_mod.fail(exc.message)
        for suggestion in exc.suggested_actions:
            log_mod.info(f"   → {suggestion}")
        return exc.exit_code
    except KeyboardInterrupt:  # pragma: no cover
        return 130

    parser.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main())
