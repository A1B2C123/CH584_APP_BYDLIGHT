# OTA A/B 双分区回滚机制设计文档

**版本**: v1.0
**日期**: 2026-07-13
**状态**: 已实现

---

## 1. 设计目标

| 目标 | 说明 |
|------|------|
| 永不砖 | 新固件异常时必须可回滚到旧固件 |
| 零拷贝 | 不需要 B→A 拷贝，直接在目标分区运行 |
| 自动恢复 | crash 后自动回滚，无需人工干预 |
| 安全验证 | 跳转前校验分区完整性，防止跳到损坏分区 |

## 2. 架构设计

### 2.1 Flash 布局

```
┌──────────┬──────────────┬──────────────┬──────────────┐
│ IAP(16K) │  A区(120K)   │  B区(120K)   │ BLE库(192K)  │
│ 0x0000   │ 0x04000      │ 0x22000      │ 0x40000      │
└──────────┴──────────────┴──────────────┴──────────────┘
```

### 2.2 核心原则

- **任意时刻只有一个区运行**，另一个区作为备份
- **OTA 写入备份区**，写完后切换到备份区验证
- **验证失败可回滚**到原运行区
- **A/B 交替运行**，始终保留一个区作为备份

### 2.3 与传统方案对比

| 特性 | 传统方案（B→A 拷贝） | 本方案（直接运行 B） |
|------|---------------------|---------------------|
| 擦除操作 | 需要擦 A | 不需要 |
| 拷贝操作 | B→A 拷贝 | 不需要 |
| A 区保留旧固件 | ❌ 擦除了 | ✅ 始终保留 |
| 新固件验证 | ❌ 无 | ✅ B 区先运行验证 |
| 回滚能力 | ❌ 无 | ✅ B 失败可回滚 A |
| 风险点 | 擦 A 后拷贝失败 | B 区 crash 可恢复 |

## 3. 数据结构

### 3.1 DataFlash 存储

```c
/* 存放在 DataFlash，地址：OTA_DATAFLASH_ADD */
typedef struct {
    uint8_t ActiveFlag;      // 当前运行区：0x01=A区, 0x02=B区
    uint8_t VerifyStatus;    // 验证状态
    uint8_t BootCount;       // 验证启动计数器（crash 计数）
    uint8_t VersionMajor;    // 版本号主版本
    uint8_t VersionMinor;    // 版本号次版本
    uint8_t Reserved[3];     // 保留
} OTADataFlashInfo_t;  // 8 字节
```

### 3.2 验证状态定义

```c
#define VERIFY_NORMAL        0x00  // 正常状态（已验证通过）
#define VERIFY_A_VALIDATING  0x01  // A 区验证中
#define VERIFY_B_VALIDATING  0x02  // B 区验证中
#define BOOT_COUNT_MAX       3    // 最大尝试次数
```

### 3.3 CRC32 偏移定义

```c
#define OTA_FW_SIZE_OFFSET   0x0008u  // 固件大小偏移
#define OTA_CRC32_OFFSET     0x000Cu  // CRC32 校验值偏移
```

## 4. 状态机

```
┌─────────────┬────────────────────────────────────────────┐
│ 当前状态     │ 转换条件                                   │
├─────────────┼────────────────────────────────────────────┤
│ A_RUN       │ OTA完成 → B_VALIDATING                     │
│ B_RUN       │ OTA完成 → A_VALIDATING                     │
│ B_VALIDATING│ 运行5秒正常 → B_RUN (VERIFY_NORMAL)        │
│             │ crash 3次 → A_RUN (回滚，擦除B区)           │
│ A_VALIDATING│ 运行5秒正常 → A_RUN (VERIFY_NORMAL)        │
│             │ crash 3次 → B_RUN (回滚，擦除A区)           │
└─────────────┴────────────────────────────────────────────┘
```

## 5. 完整流程

### 5.1 正常 OTA 升级流程

```
车机 APP                           设备 APP                         设备 IAP
   │                                  │                                │
   ├─ BLE 连接 ──────────────────────→│                                │
   ├─ OTA START 帧 ──────────────────→│                                │
   │                                  ├─ 确定目标区（对侧）             │
   │                                  ├─ 擦除目标区                    │
   │                                  │                                │
   ├─ OTA DATA 帧（逐帧）────────────→│                                │
   │                                  ├─ 写入目标区                    │
   │                                  ├─ FLASH_ROM_VERIFY 回读校验     │
   │                                  ├─ CRC16 累积校验                │
   │                                  │                                │
   ├─ OTA DATA 帧（最后一帧）────────→│                                │
   │                                  ├─ CRC16 全包校验                │
   │                                  ├─ OTA_VerifyCRC32 整包校验      │
   │                                  │                                │
   ├─ OTA REPORT 帧 ─────────────────→│                                │
   │                                  ├─ 设置 ActiveFlag=目标区        │
   │                                  ├─ 设置 VerifyStatus=VALIDATING  │
   │                                  ├─ 设置 BootCount=0             │
   │                                  ├─ 写入 DataFlash（读-改-写）    │
   │                                  ├─ SYS_ResetExecute() 复位       │
   │                                  │                                │
   │                                  │                                ├─ 读取 DataFlash
   │                                  │                                ├─ 校验目标区有效性
   │                                  │                                ├─ BootCount++ → 跳目标区
   │                                  │                                │
   │                                  ├─ APP 启动                      │
   │                                  ├─ 所有初始化完成                │
   │                                  ├─ 启动 5 秒定时器               │
   │                                  ├─ 5 秒后标记 VERIFY_NORMAL      │
   │                                  ├─ 清零 BootCount               │
   │                                  │                                │
   │                                  │  旧分区保留作为备份             │
```

### 5.2 新固件 crash 回滚流程

```
设备 IAP                           设备 APP（新固件）
   │                                  │
   ├─ 读取 DataFlash                  │
   │   ActiveFlag=B, Verify=B_VALIDATING, Count=0
   │                                  │
   ├─ 校验 B 区有效性 + CRC32         │
   ├─ BootCount++ → Count=1           │
   ├─ 跳 B 区 ───────────────────────→│
   │                                  ├─ 启动...
   │                                  ├─ crash!（看门狗复位）
   │                                  │
   ├─ 读取 DataFlash                  │
   │   Count=1, 1<3 → 继续尝试        │
   ├─ 校验 B 区                       │
   ├─ BootCount++ → Count=2           │
   ├─ 跳 B 区 ───────────────────────→│
   │                                  ├─ crash!
   │                                  │
   ├─ 读取 DataFlash                  │
   │   Count=2, 2<3 → 继续尝试        │
   ├─ BootCount++ → Count=3           │
   ├─ 跳 B 区 ───────────────────────→│
   │                                  ├─ crash!
   │                                  │
   ├─ 读取 DataFlash                  │
   │   Count=3, 3>=3 → 回滚！         │
   ├─ ActiveFlag=A, Verify=NORMAL     │
   ├─ 擦除 B 区坏固件                 │
   ├─ 跳 A 区（旧固件恢复运行）        │
```

### 5.3 OTA 中途掉电

```
车机 APP                           设备
   │                                  │
   ├─ OTA DATA 帧（写入中）           │
   │                                  ├─ 写入 B 区第 N 帧...
   │                                  │
   ╳ 掉电 ╳                          ╳
   │                                  │
   │  恢复供电                        │
   │                                  ├─ IAP 启动
   │                                  ├─ 读取 DataFlash
   │                                  │   ActiveFlag=A（未改！）
   │                                  ├─ 校验 A 区有效
   │                                  ├─ 跳 A 区（旧固件正常运行）
   │                                  │
   │  B 区数据不完整，但不影响运行     │
```

### 5.4 VERIFY_NORMAL 时分区损坏

```
设备 IAP
   │
   ├─ 读取 DataFlash
   │   ActiveFlag=B, Verify=NORMAL
   │
   ├─ 校验 B 区有效性（validate_partition）
   │   SP 或 Reset_Handler 无效！
   │
   ├─ 尝试对侧 A 区
   │   A 区有效 → 切换 ActiveFlag=A
   │
   ├─ 跳 A 区运行
```

### 5.5 首次上电 A 区损坏

```
设备 IAP
   │
   ├─ 校验 A 区有效性
   │   无效！
   │
   ├─ 停在 IAP，等待串口烧录
   │   while(1) { wfi; }
```

## 6. 关键函数

### 6.1 IAP/peripheral_main.c

| 函数 | 功能 |
|------|------|
| `validate_partition(start, end)` | 校验分区有效性（SP 范围 + Reset_Handler 范围） |
| `verify_crc32(image_start)` | CRC32 完整性校验（256 字节块读取） |
| `OTA_ReadStatus(info)` | 从 DataFlash 读取状态 |
| `OTA_WriteStatus(info)` | 写入状态到 DataFlash（读-改-写） |
| `jump_to_A()` | 跳转到 A 区（完整环境清理） |
| `jump_to_B()` | 跳转到 B 区（完整环境清理） |
| `jump_APP()` | 主跳转逻辑（状态机） |

### 6.2 APP/byd_ota.c

| 函数 | 功能 |
|------|------|
| `BYD_OTA_MSG_REPORT` handler | OTA 完成后设置验证状态 |

### 6.3 APP/peripheral.c

| 函数 | 功能 |
|------|------|
| `Peripheral_Init()` | 启动 5 秒验证通过定时器 |
| `OTA_VERIFY_PASS_EVT` handler | 5 秒后标记 VERIFY_NORMAL |

## 7. 跳转规范

### 7.1 跳转前环境清理

```c
void jump_to_A(void)
{
    // 1. 关闭全局中断 + 所有外设中断
    PFIC_DisableAllIRQ();
    PFIC->IRER[0] = 0xFFFFFFFF;
    PFIC->IRER[1] = 0xFFFFFFFF;

    // 2. 清除所有挂起的中断标志
    PFIC->IPRR[0] = 0xFFFFFFFF;
    PFIC->IPRR[1] = 0xFFFFFFFF;

    // 3. 复位所有外设到默认状态
    GPIOA_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);
    GPIOB_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);

    // 4. 设置中断向量表到 A 区
    __set_MTVEC(IMAGE_A_START_ADD);

    // 5. 加载 A 区栈指针（8 字节对齐）
    uint32_t app_sp = *(volatile uint32_t *)IMAGE_A_START_ADD;
    app_sp &= ~0x7UL;
    __asm__ volatile("mv sp, %0" :: "r"(app_sp));

    // 6. 跳转到 A 区 Reset_Handler（向量表偏移 0x4）
    jumpA();  // = (*(void(**)(void))(IMAGE_A_START_ADD + 4))()
}
```

### 7.2 RISC-V 向量表布局

```
偏移 0x00：栈指针（SP）
偏移 0x04：Reset_Handler 入口地址

跳转必须跳 IMAGE_X_START_ADD + 4，不是首地址！
```

## 8. 分区有效性校验

```c
uint8_t validate_partition(uint32_t start_addr, uint32_t part_end)
{
    // 1. 读首 4 字节（栈指针 SP）
    // 2. 检查是否为擦除态或全零
    // 3. 检查 SP 是否在 RAM 范围内（0x20000000 ~ 0x20018000）
    // 4. 读 Reset_Handler 地址
    // 5. 检查 Reset_Handler 是否在当前分区范围内 [start_addr, part_end)
}
```

## 9. DataFlash 读-改-写

```c
void OTA_WriteStatus(OTADataFlashInfo_t *info)
{
    uint8_t page_buf[EEPROM_PAGE_SIZE];
    uint32_t page_start = OTA_DATAFLASH_ADD & ~(EEPROM_PAGE_SIZE-1);
    uint32_t offset = OTA_DATAFLASH_ADD & (EEPROM_PAGE_SIZE-1);

    // 1. 先读整页 256 字节到 RAM
    EEPROM_READ(page_start, page_buf, EEPROM_PAGE_SIZE);
    // 2. 修改 OTA 状态对应的 8 字节
    memcpy(page_buf + offset, info, sizeof(OTADataFlashInfo_t));
    // 3. 擦除整页
    EEPROM_ERASE(page_start, EEPROM_PAGE_SIZE);
    // 4. 回写整页数据
    EEPROM_WRITE(page_start, page_buf, EEPROM_PAGE_SIZE);
}
```

## 10. 安全边界汇总

| 场景 | 处理 | 状态 |
|------|------|------|
| 正常 OTA 升级 | 写备份区 → 校验 → 跳新分区验证 → 5 秒标记正常 | ✅ 已实现 |
| 新固件首次 crash | BootCount++ → 再试 | ✅ 已实现 |
| 连续 3 次 crash | 擦除坏分区 → 回滚旧分区 | ✅ 已实现 |
| OTA 中途掉电 | ActiveFlag 未改 → 跳旧分区 | ✅ 已实现 |
| VERIFY_NORMAL 时分区损坏 | validate_partition 检测 → 自动切换对侧 | ✅ 已实现 |
| DataFlash 损坏 | 默认 A 区运行 | ✅ 已实现 |
| 首次上电 A 区损坏 | 停在 IAP 等待烧录 | ✅ 已实现 |
| 跳转前环境清理 | 关中断 + 清挂起 + 设向量表 + 加载 SP | ✅ 已实现 |
| DataFlash 读-改-写 | 不破坏同页其他数据 | ✅ 已实现 |
| 版本防回滚 | — | ⏳ 待实现 |
| 固件签名验证 | — | ⏳ 待实现 |

## 11. 待实现功能

| 优先级 | 功能 | 说明 |
|--------|------|------|
| 🟡 高 | 版本防回滚 | 比较新固件版本号 ≥ 当前版本，禁止降级 |
| 🟡 高 | 固件签名验证 | ECDSA 签名校验，防止恶意固件 |
| 🟢 中 | OTA 进度上报 | 通过 BLE 实时上报擦除/写入/校验进度 |
| 🟢 中 | 升级日志持久化 | DataFlash 记录最近 5 次升级结果 |
| 🟢 低 | 断点续传 | 基于帧位图，断连后仅重传未收到的帧 |

## 12. 关键文件索引

| 文件 | 功能 |
|------|------|
| `IAP/peripheral_main.c` | Bootloader 主逻辑（跳转、校验、回滚） |
| `IAP/include/ota.h` | 数据结构定义 |
| `APP/include/ota.h` | 数据结构定义（同步） |
| `APP/byd_ota.c` | OTA 协议实现（REPORT handler 设置验证状态） |
| `APP/peripheral.c` | 5 秒验证通过标记 |
| `APP/main.c` | ReadImageFlag（读取 ActiveFlag） |
| `APP/ota_crc.c` | CRC32 校验（APP 层） |

---

## 13. 设计决策记录

### 13.1 为什么选择直接运行 B 区而不是 B→A 拷贝？

**传统方案**：OTA 写 B 区 → 拷贝 B→A → 跳 A 区运行
- 需要擦除 A 区（风险：擦除失败或拷贝失败会变砖）
- A 区旧固件被覆盖，无法回滚

**本方案**：OTA 写 B 区 → 直接跳 B 区运行
- A 区始终保留旧固件
- B 区验证失败可回滚 A 区
- 不需要擦除/拷贝操作

### 13.2 为什么用 5 秒验证而不是立即标记？

- 避免初始化过程中死机导致误判
- 等待所有外设初始化完成
- 等待 BLE 协议栈稳定
- 5 秒足以覆盖大多数初始化失败场景

### 13.3 为什么回滚时擦除坏分区？

- 防止 DataFlash 损坏时再次尝试跳坏分区
- 释放 Flash 空间
- 明确标记该分区不可用

### 13.4 为什么用 IPRR 而不是 IPR 清除挂起中断？

- `PFIC->IPR` 是只读寄存器（Interrupt Pending Register）
- `PFIC->IPRR` 是写入清除寄存器（Interrupt Pending Reset Register）
- 写 1 到 IPRR 对应位会清除该位的挂起状态

---

## 14. 故障注入测试矩阵

### 14.1 测试用例

| # | 场景 | 输入条件 | 期望分区状态 | 期望日志 | 期望启动区 |
|---|------|----------|-------------|----------|-----------|
| 1 | 正常 OTA 升级 | A 运行，OTA 写 B，REPORT | Active=B, Boot={B}, OK={B→等待5s} | "set Active=0x02 Boot=0x02 OK=0x00" | B |
| 2 | 5 秒健康检查通过 | B 运行，5 秒内无 crash | Active=B, Boot={B}, OK={A,B} | "5s passed, mark successful" | B |
| 3 | 新固件首次 crash | B 运行，启动后 crash | Active=B, Boot={B}, OK={}, cnt=1 | "Validating 0x02, count=1" | B |
| 4 | 新固件连续 3 次 crash | B 运行，连续 crash 3 次 | Active=A, Boot={A}, OK={A}, B 擦除 | "B failed 3 times, mark not bootable" | A |
| 5 | OTA 中途掉电 | OTA 写 B 区中途掉电 | Active=A, Boot={A}, OK={A} | IAP 启动，跳 A 区 | A |
| 6 | START 后断链 | START 后无 DATA 帧 | Active=A（未改） | 超时断连 | A |
| 7 | DATA 重复帧 | 同一帧号重复发送 | 位图去重，s_frames_done 不重复增加 | "dup frame" | — |
| 8 | DATA 越界帧 | frame_no > 512 | 拒绝 START | "total_frames exceeds bitmap" | A |
| 9 | CRC16 错帧 | 帧 CRC16 不匹配 | 重传 | "CRC mismatch" | — |
| 10 | CRC32 错镜像 | 整包 CRC32 不匹配 | 拒绝 reboot | "CRC32 verify fail" | A |
| 11 | DataFlash 单副本损坏 | ActiveFlag=0xFF | 默认 A 区 | "DataFlash CRC mismatch, using defaults" | A |
| 12 | DataFlash 双副本损坏 | 所有字段无效 | 默认 A 区 | "DataFlash CRC mismatch" | A |
| 13 | 版本降级包 | 目标版本 < 当前版本 | 拒绝升级 | "REJECT downgrade" | A |
| 14 | A 区损坏，B 区完好 | A 无效，B 有效 | 跳 B 区 | "A invalid, init B" | B |
| 15 | A/B 都损坏 | A 无效，B 无效 | 停 IAP | "FATAL: A and B both invalid" | IAP |
| 16 | 回滚时对侧也损坏 | B 失败 3 次，A 无效 | 停 IAP | "FATAL: B failed and A invalid" | IAP |
| 17 | VERIFY_NORMAL 时分区损坏 | Active=B，B 损坏 | 切换到 A | "Active bank invalid! try alt" | A |

### 14.2 验收标准

- 所有 17 个测试用例必须通过
- 日志输出必须与期望一致
- 最终启动分区必须与期望一致
- 无死机、无变砖、无无限循环

### 14.3 测试工具

- 车机模拟器（`BYD_Car_Simulator.exe`）：BLE 连接 + OTA 升级
- 串口调试工具：查看日志输出
- 恒温箱：温度相关测试（可选）
- 电源控制器：模拟掉电场景
