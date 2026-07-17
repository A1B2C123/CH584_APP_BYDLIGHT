# OTA 最终验收清单

## 1. 文档目的

本文档用于真 A/B OTA 方案的最终验收，目标是确认当前项目已经形成完整闭环，达到可交付、可复测、可交接的状态。

验收范围包括：

- A/B 镜像构建
- OTA 包生成
- APP + IAP + OTA 工具闭环
- 错误包与误操作保护
- 交接后可复现性

## 2. 最终通过标准

只有同时满足以下条件，才能判定 OTA 方案验收通过：

1. A/B 镜像构建正确
2. OTA zip 包生成正确
3. A 运行时可成功升级到 B
4. B 运行时可成功升级回 A
5. 发错包时可被拒绝
6. 坏包、旧包、篡改包可被拒绝
7. IAP 跳转标志位行为正确
8. 连续多轮切换稳定
9. 接手人按文档可复现构建和打包流程

---

## 3. 构建产物验收

在 [obj](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj) 目录下，必须存在以下文件：

- `APP_A.bin.tmp`
- `APP_A.hex`
- `APP_A.bin`
- `APP_B.bin.tmp`
- `APP_B.hex`
- `APP_B.bin`

补充说明：

- `APP_A.bin.tmp` / `APP_B.bin.tmp` 是裸镜像
- `APP_A.hex` / `APP_B.hex` 是当前正式烧录产物
- `APP_A.bin` / `APP_B.bin` 是 OTA 传输镜像

### 3.1 header 校验

执行：

```bash
cd obj
python ota_pack.py
```

必须看到类似输出：

```text
APP_A.bin.tmp: magic=0x42594441 link_base=0x00004000
APP_B.bin.tmp: magic=0x42594441 link_base=0x00022000
```

判定标准：

- A 的 `magic` 必须为 `0x42594441`
- B 的 `magic` 必须为 `0x42594441`
- A 的 `link_base` 必须为 `0x00004000`
- B 的 `link_base` 必须为 `0x00022000`

---

## 4. OTA 包生成验收

执行：

```bash
cd obj
python ota_pack.py
```

必须成功生成：

- `ota升级包/<版本号>_<LEFT|RIGHT>.zip`

### 4.1 A/B 差异性验收

必须确认：

- `APP_A.bin` 与 `APP_B.bin` 的 MD5 不同

这表示：

- A/B 不是同一份内容
- 真 A/B 区分已成立

### 4.2 Config.xml 验收

必须确认：

- `ModelID` 正确
- A 的 MD5 对应 A 文件
- B 的 MD5 对应 B 文件
- `FileName` 与 zip 内文件名完全一致

### 4.3 zip 内容验收

zip 根目录必须且只能包含以下 3 个文件：

- `<版本号>_A.bin`
- `<版本号>_B.bin`
- `Config.xml`

不允许出现：

- 子目录
- 多余日志
- 多余 txt
- 多余 xml
- 多余 bin

---

## 5. 静态一致性验收

### 5.1 后处理链一致性

必须确认以下入口已经使用 Python 后处理，而不是 `dd`：

- `BackupUpgrade_OTA.wvproj`
- `.cproject`
- `obj/makefile`
- `obj/build_AB.sh`
- `obj/build_B.sh`

必须满足：

- 使用 `patch_crc32.py --link-base`
- 使用 `make_ota_image.py`

### 5.2 link_base 保护一致性

必须确认：

- APP 侧 `verify_link_base()` 已实现
- OTA 完成后会做 `verify_link_base()` 校验
- IAP 跳转前会做 `verify_link_base()` 校验

### 5.3 文档一致性

以下文档必须与当前代码真实状态一致：

- [ab_partition_plan.md](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/ab_partition_plan.md)
- [link_base_protection.md](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/link_base_protection.md)
- [project_handover.md](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/project_handover.md)

---

## 6. 实机闭环验收

这是最终验收的核心部分。

### 6.1 B 分区独立启动验收

目的：

- 证明 B 分区不仅能生成，而且能独立运行

步骤：

1. 烧录 IAP
2. 将 `APP_B.bin.tmp` 烧录到 `0x22000`
3. 配置 IAP 启动状态为 B
4. 重启设备

通过标准：

- 串口有正常启动日志
- BLE 可以连接
- 灯效和主要功能正常
- 不死机、不反复复位

注意：

- 不能把 `APP_B.bin` 从 `0x0000` 烧录
- 正确烧录对象是 `APP_B.bin.tmp`

### 6.2 A -> B OTA 验收

目的：

- 证明设备运行 A 时，可以 OTA 升级到 B，并成功切换

步骤：

1. 当前设备运行 A
2. OTA 工具读取当前分区状态，确认是 A
3. 发送 `APP_B.bin`
4. OTA 写入完成
5. 设备重启
6. IAP 校验 B，并跳转 B

通过标准：

- OTA 传输成功
- CRC32 校验通过
- `link_base` 校验通过
- 重启后进入 B
- B 功能正常

### 6.3 B -> A OTA 验收

目的：

- 证明反向链路成立，形成真正闭环

步骤：

1. 当前设备运行 B
2. OTA 工具读取当前分区状态，确认是 B
3. 发送 `APP_A.bin`
4. OTA 写入完成
5. 设备重启
6. IAP 校验 A，并跳转 A

通过标准：

- OTA 传输成功
- CRC32 校验通过
- `link_base` 校验通过
- 重启后进入 A
- A 功能正常

---

## 7. 异常保护验收

### 7.1 发错包保护

场景 1：

- 设备运行 A
- 错误发送 `APP_A.bin`

场景 2：

- 设备运行 B
- 错误发送 `APP_B.bin`

通过标准：

- 错误镜像不得被错误切换为可启动分区
- 设备不得因为该操作进入错误固件

### 7.2 篡改包保护

建议至少测试以下异常包：

- 截断包
- 中间 bit flip
- 全 0 包
- 全 FF 包
- 错误 magic 包
- 错误 link_base 包

通过标准：

- OTA 应失败
- 不得切换分区
- IAP 不得跳坏镜像

### 7.3 旧格式包保护

使用不带新 header 的旧包进行测试。

通过标准：

- magic 不匹配
- 拒绝安装或拒绝启动
- 不得误通过

---

## 8. 标志位与状态机验收

重点检查以下状态字段：

- `ActiveFlag`
- `Bootable`
- `Successful`
- `BootCount`

必须确认：

1. OTA 成功写入后，目标分区标记正确
2. 重启后 IAP 按目标分区校验并跳转
3. 新分区启动成功后，`Successful` 状态置位正确
4. 校验失败时，坏分区不会继续保留为可启动

---

## 9. 稳定性回归验收

建议至少执行以下循环：

- `A -> B -> A` 连续 3 轮

每轮必须检查：

- OTA 是否成功
- 重启是否成功
- BLE 是否可重新连接
- 功能是否正常

通过标准：

- 连续 3 轮都成功
- 无卡死
- 无误跳转
- 无状态位混乱

---

## 10. 交接复现验收

目的：

- 证明项目交接后，接手人可复现构建与打包流程

必须确认：

1. 可通过 `BackupUpgrade_OTA.wvproj` 打开工程
2. MRS 中可完成 Build
3. `python ota_pack.py` 可成功打包
4. 接手人可依据文档完成上述操作

通过标准：

- 不依赖原开发者个人路径
- 不依赖 `dd`
- 不依赖隐含手工步骤

---

## 11. 建议留档证据

最终验收完成后，建议保留下列记录：

- A/B 包 MD5
- `ota_pack.py` 输出日志
- A -> B 串口日志
- B -> A 串口日志
- 错误包拦截日志
- 最终交付 zip 包
- 相关说明文档

---

## 12. 最终签收结论

建议验收结论按以下模板填写：

```text
验收日期：
验收版本：
左右侧：

构建产物验收：通过 / 不通过
OTA 打包验收：通过 / 不通过
A -> B 升级验收：通过 / 不通过
B -> A 升级验收：通过 / 不通过
异常保护验收：通过 / 不通过
稳定性回归验收：通过 / 不通过
交接复现验收：通过 / 不通过

最终结论：通过 / 不通过
备注：
```
