# 资料迁移索引

迁移时间：2026-07-20

## 目标

- `CLAUDE.md` 不动。
- 根目录保留项目入口 `README.md`。
- 正式说明文档统一进入 `docs/`。
- AI 接续资料统一进入 `memory/MEMORY.md`。
- `obj/` 回归构建产物目录，不再放正式说明文档。

## 从 `obj/` 迁入归档

| 原路径 | 新路径 |
| --- | --- |
| `obj/ab_partition_plan.md` | `docs/archive/legacy_obj_docs/ab_partition_plan.md` |
| `obj/link_base_protection.md` | `docs/archive/legacy_obj_docs/link_base_protection.md` |
| `obj/ota_final_acceptance_checklist.md` | `docs/archive/legacy_obj_docs/ota_final_acceptance_checklist.md` |
| `obj/project_handover.md` | `docs/archive/legacy_obj_docs/project_handover.md` |
| `obj/project_master_guide.md` | `docs/archive/legacy_obj_docs/project_master_guide.md` |

## 从根目录或 memory 迁入归档

| 原路径 | 新路径 |
| --- | --- |
| `progress.md` | `docs/archive/legacy_root_docs/progress.md` |
| `task_plan.md` | `docs/archive/legacy_root_docs/task_plan.md` |
| `findings.md` | `docs/archive/legacy_root_docs/findings.md` |
| `pdf_full_content.md` | `docs/archive/legacy_root_docs/pdf_full_content.md` |
| `pdf_content.txt` | `docs/archive/legacy_root_docs/pdf_content.txt` |
| `拾音氛围灯+BLE+协议 (1)_response.md` | `docs/archive/legacy_root_docs/拾音氛围灯+BLE+协议 (1)_response.md` |
| `memory/session_handover.md` | `docs/archive/legacy_root_docs/session_handover.md` |

## 当前正式入口

| 路径 | 用途 |
| --- | --- |
| `README.md` | 项目首读入口 |
| `memory/MEMORY.md` | 新会话/AI 接续短文档 |
| `docs/00_project_overview.md` | 项目总览、真实模块地图和当前风险 |
| `docs/01_architecture/ota_ab_rollback.md` | OTA A/B 与回滚机制 |
| `docs/03_acceptance/acceptance_and_logs.md` | 验收标准和日志证据 |
| `docs/04_production/production_checklist.md` | 量产检查清单 |

## 已合并/删除的短索引

| 旧路径 | 处理 |
| --- | --- |
| `docs/README.md` | 内容合并到根 `README.md` |
| `docs/02_protocols/README.md` | 内容合并到 `docs/00_project_overview.md` |
| `docs/05_debug_logs/README.md` | 内容合并到 `docs/03_acceptance/acceptance_and_logs.md` |
| `docs/03_acceptance/ota_acceptance.md` | 重命名并扩展为 `docs/03_acceptance/acceptance_and_logs.md` |
