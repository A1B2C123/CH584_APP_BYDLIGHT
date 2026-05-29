# 可用 Skills 速查

## 项目级 (`./claude/skills/`)

| 名称 | 用途 | 触发 |
|------|------|------|
| c-review | CH584 特化代码审查（crypto、.highcode、volatile） | `/skill c-review` |
| build-verify | 编译验证（工具链查找、构建、错误解析） | `/skill build-verify` |
| ota-package | OTA 固件打包（BYD zip 格式） | `/skill ota-package` |

## 全局级 (`~/.claude/skills/`)

| 名称 | 用途 | 触发 |
|------|------|------|
| embedded-c-review | 通用嵌入式 C 审查（c-review 的兜底） | `/skill embedded-c-review` |
| init-claude-md | 为新项目生成 CLAUDE.md | `/skill init-claude-md` |
| brainstorming | 头脑风暴，想法→设计 | `/skill brainstorming` |
| planning-with-files-zh | Manus 风格文件规划 | `/skill planning-with-files-zh` |
| pdf-vision-reader | PDF 视觉分析 | `/skill pdf-vision-reader` |
| find-skills | 查找和安装新技能 | `/skill find-skills` |
| goal | 持久化长期目标跟踪 | `/goal` |

## 子 Agent 快捷（后台运行，只返回结论）

| 名称 | 用途 | 用法 |
|------|------|------|
| explore | 代码库宽网调查 | `explore task: "..."` |
| research | 代码+网络联合调研 | `research task: "..."` |
| review | 审查当前分支变更 | `review task: "..."` |
| security-review | 安全专项审查 | `security_review task: "..."` |
