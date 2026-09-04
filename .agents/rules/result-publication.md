# Canonical Result Publication / Owner Discovery Gate

> 状态：规范
> 适用：所有 Developer / Coding Agent 执行包终态出口与 Owner 调度发现。

## 1. 核心不变量

聊天不是任务状态。Developer 进入 `completed | partial | blocked | needs-decision | waiting-review` 任一终态前，必须先把一个合法 `agent-result/v1` 记录发布到当前 canonical GitHub Issue，并取得 exact read-back `RESULT0` receipt。

执行顺序固定为：

`work execution → canonical result publish → exact read-back/validate → optional thin chat acknowledgement`

禁止：

`work execution → chat result → user relay → Owner learns state`

用户人工转发 Agent 结果永远不是正常恢复机制。

## 2. 唯一机器入口

Developer terminal gate：

`python tools/ai-governance/publish_agent_result.py --issue <N> --status <status> --summary <thin-summary> ... --json`

只有返回 `RESULT0`，Agent 才可向用户返回正常终态消息。

若发布、read-back、identity/epoch 校验失败：
- 不得声称原任务 `completed/blocked/waiting-review/needs-decision` 已正常交付；
- 不得要求用户复制/转发结果给 Owner；
- 必须 fail-closed 为 result-publication failure，并停止依赖该结果的后续调度。

## 3. agent-result/v1 绑定

canonical result 至少绑定：
- Issue；
- Work Goal；
- 当前 Ready epoch（若存在）；
- terminal status；
- current round；
- active PR / exact head（适用时）；
- thin summary；
- concise evidence pointers。

旧 Ready epoch、错误 Work Goal、错误 Issue、非法状态或厚重执行报告均不得成为 Owner authority。

详细过程、日志、diff、验证证据继续写对应 Issue/PR；result envelope 只承载状态和最小证据指针。

## 4. Owner Discovery

Owner 调度不得消费用户转述或 Agent聊天正文作为任务事实。标准只读入口：

`python tools/ai-governance/discover_agent_results.py --json`

Owner只消费通过当前 Issue / Work Goal / Ready epoch 校验的最新 `agent-result/v1`。stale/malformed result 仅作为审计历史，不得推进 review/dependency/merge。

`waiting-review` 结果必须再用 live PR/head 做 exact-head Review；`completed` 仍需完成 provenance 验证（PR merged + merge SHA + Issue closure + main ancestry），result本身不能替代事实读取。

## 5. 与 Ready / Claim / Runtime 的关系

- Ready 是 Owner→Developer 唯一普通派发事件；
- Claim 是 Developer执行租约；
- machine/runtime carrier 是 Developer运行状态；
- `agent-result/v1` 是 Developer→Owner 的唯一普通终态事件；
- chat 只允许作为可选薄通知。

四者不得互相替代，也不得通过聊天补写缺失的机器状态。

## 6. 黑盒验收

V3控制面只有在以下真实场景通过后才算闭环：

1. Owner发布真实 Ready；
2. Developer仅收到泛化命令 `执行当前 Ready 工作`；
3. Developer执行结束并先发布 `agent-result/v1`；
4. 用户不转发任何 Agent 回复；
5. Owner仅收到 `执行当前 Owner 调度` 后，可自行发现结果并继续 Review/merge/replan；
6. 人工 relay 数量为 0。

本规则不引入第二任务数据库、scheduler、daemon或webhook。

CI status not inspected by private-repository policy.
