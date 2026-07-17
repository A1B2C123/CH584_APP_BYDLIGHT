# 真 A/B 双分区改造计划

## 1. Flash 布局

```text
0x00000  Bootloader / IAP
0x04000  Partition A   (120 KB)
0x22000  Partition B   (120 KB)
0x3E000  Flash end
```

APP 工程中：

- A 分区使用 `Ld/Link.ld`
- B 分区使用 `Ld/Link_B.ld`

## 2. 当前产物规则

每次构建后，A/B 两个分区各自产出三类文件：

| 文件 | 用途 | 说明 |
|------|------|------|
| `APP_X.bin.tmp` | 裸镜像 | offset 0 即分区起始地址对应内容，用于 header 校验、手工烧录、IAP 校验 |
| `APP_X.hex` | 烧录文件 | 由 `.bin.tmp` 导出，作为正式烧录产物 |
| `APP_X.bin` | OTA 镜像 | 前 `0x4000` 字节全 0，后接 `.bin.tmp` 内容，供 OTA `stream-skip` 使用 |

补充：

- `BackupUpgrade_OTA.hex` 仍然会生成，它是 MRS 默认构建产物之一
- 当前真正用于 A/B 烧录的是 `APP_A.hex` / `APP_B.hex`
- 当前真正用于 OTA 传输的是 `APP_A.bin` / `APP_B.bin`

## 3. 当前代码状态确认

| 模块 | 当前状态 | 结论 |
|------|----------|------|
| `Ld/Link_B.ld` | 已存在 | B 分区链接脚本已落地 |
| `tools/patch_crc32.py` | `FIRMWARE_START=0x0000`，`--link-base` 必填 | 已按裸镜像模型改造完成 |
| `tools/make_ota_image.py` | 已存在 | 已替代旧 `dd` 前补零逻辑 |
| `APP/include/ota_crc.h` | 已定义 `OTA_CrcHeader_t` | APP 侧头结构已落地 |
| `APP/ota_crc.c` | 已实现 `verify_link_base()` | APP 侧 link_base 校验已落地 |
| `APP/byd_ota.c` | CRC32 通过后调用 `verify_link_base()` | OTA 写入保护已落地 |
| `IAP/include/ota.h` | 已新增 `OTA_MAGIC_OFFSET` / `OTA_LINK_BASE_OFFSET` / `OTA_MAGIC_VALUE` | IAP 常量已落地 |
| `CH584_IAP.../APP/peripheral_main.c` | 已实现 `verify_link_base()` 并在跳转前校验 | IAP 侧保护已落地 |
| `obj/makefile` / `.cproject` / `BackupUpgrade_OTA.wvproj` | 已改为 `patch_crc32.py --link-base` + `make_ota_image.py` | 构建链已切到 Python 后处理 |

## 4. 当前构建后处理流程

### A 分区

```text
ELF
  → objcopy --change-addresses -0x4000
  → APP_A.bin.tmp
  → patch_crc32.py APP_A.bin.tmp --link-base 0x4000
  → APP_A.hex
  → make_ota_image.py APP_A.bin.tmp APP_A.bin --prefix-size 0x4000
```

### B 分区

```text
ELF (Link_B.ld)
  → objcopy --change-addresses -0x22000
  → APP_B.bin.tmp
  → patch_crc32.py APP_B.bin.tmp --link-base 0x22000
  → APP_B.hex
  → make_ota_image.py APP_B.bin.tmp APP_B.bin --prefix-size 0x4000
```

## 5. 手工验证 B 分区启动

注意：

- 不能把 `APP_B.bin` 从 `0x0000` 烧录
- 正确烧录对象是 `APP_B.bin.tmp`
- 正确烧录地址是 `0x22000`

推荐验证步骤：

1. 用 `APP_B.bin.tmp` 烧录到 `0x22000`
2. 配置 IAP 状态，使当前活动分区为 B
3. 重启设备
4. 观察串口、BLE、灯效功能是否正常

验证点：

- 串口启动日志正常
- BLE 可连接
- 主要灯效流程正常

## 6. OTA 双向验证目标

完整目标是验证以下两条链：

1. A 运行时，升级 `APP_B.bin` 到 B 分区并成功切换到 B
2. B 运行时，升级 `APP_A.bin` 到 A 分区并成功切换回 A

验证时必须确认：

- A/B 两个 OTA 包 MD5 不相同
- A/B 的 `link_base` 各自正确
- OTA REPORT 后 IAP 能正确跳转到目标分区

## 7. 当前注意事项

1. `patch_crc32.py` 已经不是旧模型
   - 现在是裸镜像模型
   - `FIRMWARE_START=0x0000`
   - `--link-base` 为必填参数

2. OTA 镜像前补零已经不是 `dd`
   - 当前使用 `make_ota_image.py`

3. `.hex` 产物现状
   - `APP_A.hex` / `APP_B.hex` 是当前 A/B 正式烧录产物
   - `BackupUpgrade_OTA.hex` 仍然存在，但不应用于真 A/B 分区烧录和交付

4. 文档落点
   - 本文件只描述当前已经落地的实际状态
   - 不再沿用旧版“待改造”叙述
