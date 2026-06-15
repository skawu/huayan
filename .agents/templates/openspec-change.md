# OpenSpec / Markdown Spec 判定模板

> 用途：判断一个 Issue 是否需要规格化，不用于替代 GitHub Issue。

## 判定结果

- Issue：#<编号>
- Spec 方式：not-required / OpenSpec change / Markdown Spec
- Owner Gate：not-required / required / pending / blocked

## 启用原因

选择符合项：

- [ ] 中大型功能闭环
- [ ] 多模块变更
- [ ] 架构影响明确
- [ ] 标准 C++ 后台业务或领域运行时变更
- [ ] 需要 Spec / Design / Tasks 分离

## 不启用原因

适用于小任务时填写：

- [ ] 小型文档修正
- [ ] 模板补齐
- [ ] 单脚本守卫
- [ ] Issue 范围已经足够明确

## Spec 摘要

- 背景：<为什么做>
- 目标：<做什么>
- 不做范围：<明确排除>
- 验收标准：<可验证标准>

## 输出位置

- OpenSpec change：`openspec/changes/<change-id>/`
- Markdown Spec：<文档路径或 Issue comment>

## 约束

- OpenSpec 不替代 Issue。
- OpenSpec tasks 不替代 Atomic Task Gate。
- OpenSpec apply 不得直接推 main。
- 最终计划与验证证据必须回写 GitHub。
