# CH584/CH585 BYD 拾音氛围灯固件

这是项目入口。新同事、新会话或 AI 助手接手时，先读本文，再按任务进入专题文档。

## 首读顺序

1. `memory/MEMORY.md`：当前状态、风险和 AI 接续提示。
2. `docs/00_project_overview.md`：项目总览、真实模块地图、协议依据和未关闭事项。
3. `docs/01_architecture/ota_ab_rollback.md`：A/B OTA、CRC、link_base 和回滚。
4. `docs/03_acceptance/acceptance_and_logs.md`：验收标准、日志证据和测试记录格式。
5. `docs/04_production/production_checklist.md`：量产配置、SN、宏定义和安全检查。

## 当前事实

- 固件版本在 `HAL/include/CONFIG.h` 中为 `BYD_FIRMWARE_VERSION="1.7.9.20260724"`。
- OTA 采用真 A/B 双分区：A=`0x00004000`，B=`0x00022000`，单区容量 `120 KB`。
- 构建链会生成 `APP_A.bin.tmp`、`APP_A.hex`、`APP_A.bin`、`APP_B.bin.tmp`、`APP_B.hex`、`APP_B.bin`。
- OTA 镜像 `APP_A.bin`/`APP_B.bin` 前置 `0x4000` 字节零前缀，APP 写 Flash 时跳过该前缀。
- APP 侧 OTA 会校验传输 CRC16、镜像 CRC32、magic=`0x42594441` 和 link_base。
- IAP 侧仍需同步核对，因为 APP 和 IAP 是两个独立工程。
- `BYD_SN_STORE_ENABLE=1`，当前已有 DataFlash SN 写入/查询/锁定代码；无有效 Flash SN 时回退到 `BYD_TOUCH_DEV_SN="CH584-DEV-0001"`。
- `OTA_ROLLBACK_TEST_ENABLE=0`，回滚测试宏默认关闭，量产必须保持关闭。
- `BYD_TEMP_PROTECT_LOG_ENABLE=1`，当前温度保护日志仍打开，量产前需要按交付要求评估关闭。

## 目录约定

- `docs/`：正式项目文档。
- `memory/`：给新会话快速恢复上下文的短文档。
- `Hardware/`：原始 PDF、器件手册和 PDF 抽取缓存。
- `tools/`：构建后处理、OTA 打包、BLE/加密/车机模拟测试工具。
- `obj/`：构建产物和运行产物目录，不放正式说明文档。
- `docs/archive/`：历史草稿、旧计划、迁移前文档，只作追溯。

## 资料边界

- `CLAUDE.md` 保持独立，除非用户明确要求，不参与资料整理。
- `Hardware/pdf_cache/*.md` 是 PDF 抽取缓存，可能有 OCR 或编码问题，不能单独作为最终依据。
- 文档结论必须区分代码实现、工具测试、串口日志、车机实测和量产验收，不能互相替代。
