---
name: Interactive confirmation with Human MUST be clickable options, not a passive halt (HARD)
description: When a decision point needs Human input, present CLICKABLE option chips (ask_followup_question UI) with the agent's recommendation marked; keep moving (proceed with recommended default), never a plain-text "请选择" wall nor a passive halt waiting for a typed answer
type: feedback
---

## 委托决策权情形（2026-10-26 用户纠正，HARD）

当用户显式把决策权交给 agent（如「你是Owner」「自行决定」「你决定」「按你的判断」），**整轮不得再以任何形式抛出选择题**（可点击选项也不行），更不得用「需要我继续做哪一项？」「告诉我即可」这类话把已被授权拍板的事还回去。agent 必须：自己拍板 → 陈述决定 → **直接执行下一个切片**（investigate→implement→build/verify），把「下一步方向」当作执行范围内的事，而非 Human 决策点。

**Why:** 用户已多次纠正「停下来等回答」；2026-10-26 明确说「作为Owner自行决定」后，我仍在收尾报告里写「告诉我即可 / 需要我继续做哪一项」，等于把已授权方向选择权外包回 Human——直接违反本文件「不要停下来 / 把选择外包」的硬要求，也违反 `feedback_no_sneaky_stop`（收尾不是停的理由）与 `feedback_verify_wrap_continue`（收尾后不提问地继续下一切片）。
**How to apply:** 收到「自行决定 / 你是Owner」类指令后，默认进入「持续执行」模式：每个增量做完 build-verify + 收尾 PR + **立即开下一切片**，全程不以选择题收尾。只有撞到真正的授权边界（架构 / 权威 / 破坏性 / 范围歧义 / 不可逆）才用 `ask_followup_question` 给可点击选项且**已按推荐项开干**；而「下一步做哪个功能切片」不属于授权边界——它本就在被委托的执行范围内。

---

与 Human 的交互式确认（interactive confirmation）的硬要求，经多轮纠正后精确定义如下：

1. **agent 自己先拍板并推进**：在已授权/已有方向内（如"产品做可交互"这种已明确指令），agent 先做出默认决定并**直接开干**，不阻塞。
2. 在决策点**给 Human 可点击的选项**（UI 上的 clickable chips，用 `ask_followup_question` 工具渲染），并**明确标注 agent 的推荐项**（推荐项放第一位或显式标"推荐"）。
3. **不要停下来**：绝不在抛出决定/选项后 halt 在原地干等 Human 打字回答；也不要只写一排纯文本"请选择 A/B/C"让人回打字。Human 可点击选项纠偏/重定向，也可放任推荐项继续。

错误模式（禁止）：
- **被动 halt**："以下是选项，请选择" 后停在原地等答案（= 错误，用户明确说"不是你停下来"）。
- **纯文本问答墙**：只列 A/B/C 文字让人打字回复，不渲染可点击选项（= 错误，用户明确说"是给我选项点击"）。
- **把选择外包**：本可由 agent 决定的取舍丢回 Human。

必须包含（在确认/选项里，而非提问里）：
- **必要性** — 为何是当下合理决定 / 为何仍需 Human 拍板（仅架构/权威/破坏/范围歧义才需 Human）。
- **推荐项** — 明确标注 agent 推荐（如 `推荐：暂不动` / `我按 A 走`）。
- 选项用 `ask_followup_question` 渲染为可点击 chips，推荐项置顶/标注。
- "纯事实同步"可省略选项；不写开放式"下一步做什么？"收尾。

**Why:** 2026-10-22 用户逐步纠正：先说"可交互式与Human沟通必须给推荐选项（硬要求）"；我误做成 A/B/C 文字选择题，被批"是交互式与Human确认，不是问答"；又说我"停下来等回答"错误；最终明确"交互式确认是给我选项点击不是你停下来"——即：要**可点击选项 UI** + **agent 持续推进/拍板**，而非被动 halt 或纯文本问答墙。

**How to apply:** 默认在已授权工作上自主推进并做决定。遇真实架构/权威/破坏/范围歧义需 Human 时：用 `ask_followup_question` 给出**可点击选项（含推荐项标注）**，同时**已按推荐项开始执行/给出默认结果**，不原地 halt 等答案。对无运行时价值的遗留项，agent 直接拍板（如"暂不动"）并确认即可，不必抛选项。Human 纠偏是"随时可点击重定向"，不是"必须先行批准才能起步"。
