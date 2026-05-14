# AI Governance Tools

本目录存放 Huayan AI Project OS 的轻量治理工具。

## 使用原则

- 工具默认 dry-run。
- 工具不得自动合并 PR。
- 工具不得自动删除分支。
- 工具不得自动关闭 Issue。
- 工具不得直接写 main。
- GitHub 写操作必须先形成 Action Plan，并经过用户确认。

## 使用方式

查看单个脚本的参数：

```bash
python <script>.py --help
```

## 编码要求

所有工具和文档必须使用 UTF-8。文档提交前应执行文本编码检查，防止中文内容被错误写入为不可读文本。
