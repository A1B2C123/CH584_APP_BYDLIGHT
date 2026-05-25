---
name: ota-package
description: >
  BYD 氛围灯 OTA 固件打包。编译后直接将 bin 打包成 zip（A/B 分区 + Config.xml）。
  触发词：打包、ota打包、固件打包、package
allowed-tools: Bash, Read, Write, Grep
---

# OTA 固件打包

将编译产出的 bin 打包成 BYD 车机要求的 zip 格式。

## 前提

.cproject 已配置 Post-build step，编译时自动生成 `.bin`（含 0x4000 地址偏移），无需手动 hex→bin 转换。

编译命令（CLI）：
```bash
cd obj && make clean && make -j$(nproc) all
```

编译产物：
```
obj/BackupUpgrade_OTA.bin   ← 直接用于打包
obj/BackupUpgrade_OTA.hex
```

> 如果 `.bin` 不存在，检查 .cproject 的 `postbuildStep` 是否被覆盖。详见 memory/postbuild_bin_generation.md。

## 信息读取

**必须从代码文件读取，不依赖 CLAUDE.md、memory 或文件名。**

### 版本号

读取 `Profile/devinfo_service.c` 中的 `devInfoFirmwareRev`：
```c
const uint8_t devInfoFirmwareRev[] = "1.4.7.20260522";
```

提取引号内的字符串作为版本号（如 `1.4.7.20260522`）。

### 左右侧

**Step 1**: 读取 `HAL/include/CONFIG.h` 中的 `BYD_AMBIENT_RIGHT_SIDE` 宏：
```c
#define BYD_AMBIENT_RIGHT_SIDE              1   // 或 0
```

- `1` = 右灯 (RIGHT)
- `0` = 左灯 (LEFT)

**Step 2**: 根据宏值确定 ModelID（来自 `Profile/devinfo_service.c`）：

| `BYD_AMBIENT_RIGHT_SIDE` | 侧 | ModelID | 文件名后缀 |
|--------------------------|------|---------|-----------|
| `0` | LEFT | `0x780B73` | `_LEFT` |
| `1` | RIGHT | `0x167501` | `_RIGHT` |

## 打包步骤

### Step 1: 确认 bin 存在

```bash
ls -la obj/BackupUpgrade_OTA.bin
```

如果不存在，先执行编译。

### Step 2: 读取版本号和左右侧

从代码文件读取（**禁止从 CLAUDE.md 或 memory 读取**）：
- `VERSION`：`Profile/devinfo_service.c` → `devInfoFirmwareRev`
- `SIDE`：`HAL/include/CONFIG.h` → `BYD_AMBIENT_RIGHT_SIDE`（0=LEFT, 1=RIGHT）
- `MODEL_ID`：`Profile/devinfo_service.c` → `devInfoModelNumber` 条件编译

### Step 3: 计算 MD5

```bash
md5sum obj/BackupUpgrade_OTA.bin
```

### Step 4: 创建目录结构

```bash
DIR_NAME="${VERSION}_${SIDE}"
OUTPUT_DIR="D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/ota升级包"
mkdir -p "$OUTPUT_DIR/$DIR_NAME"
cp obj/BackupUpgrade_OTA.bin "$OUTPUT_DIR/$DIR_NAME/${VERSION}_A.bin"
cp obj/BackupUpgrade_OTA.bin "$OUTPUT_DIR/$DIR_NAME/${VERSION}_B.bin"
```

A 和 B 分区内容相同（同一份固件）。

### Step 5: 生成 Config.xml

```xml
<Configure>
  <ModelID Used="true">MODEL_ID</ModelID>
  <MD5 Used="true" FileName="VERSION_A.bin">MD5值</MD5>
  <MD5 Used="true" FileName="VERSION_B.bin">MD5值</MD5>
</Configure>
```

### Step 6: 打包 zip（包含文件夹）

```bash
powershell -Command "Compress-Archive -Path '$OUTPUT_DIR/$DIR_NAME' -DestinationPath '$OUTPUT_DIR/$DIR_NAME.zip' -Force"
```

**注意**: `Compress-Archive` 传入文件夹路径（不是 `/*`），zip 内会包含文件夹本身。

### Step 7: 验证并清理

```bash
# 验证 zip 内容
powershell -Command "Expand-Archive -Path '$OUTPUT_DIR/$DIR_NAME.zip' -DestinationPath '$OUTPUT_DIR/_verify' -Force; Get-ChildItem -Recurse '$OUTPUT_DIR/_verify' | Select-Object FullName, Length"

# 确认无误后清理临时目录
rm -rf "$OUTPUT_DIR/_verify" "$OUTPUT_DIR/$DIR_NAME"
```

## 输出

```
D:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\ota升级包\
└── 1.4.7.20260522_LEFT.zip   # 可直接发给车机的 OTA 包
    ├── 1.4.7.20260522_LEFT/
    │   ├── 1.4.7.20260522_A.bin
    │   ├── 1.4.7.20260522_B.bin
    │   └── Config.xml
```

## bin 文件格式

Post-build step 中 objcopy 已处理地址偏移：
- 0x0000-0x3FFF：16KB 零填充（对应 FLASH 起始地址 0x4000 之前的区域）
- 0x4000 起：固件代码

与 `AssemblingFileTool.exe` 生成的格式一致。

## 注意事项

- A/B 分区固件内容相同，MD5 也相同
- zip 内必须有版本号文件夹，不能直接放 bin 和 xml
- Windows 环境用 `powershell -Command "Compress-Archive"` 而非 `zip` 命令
- **版本号和左右侧必须从代码文件读取**（`devinfo_service.c` + `CONFIG.h`），不从 CLAUDE.md、memory、文件名解析
- **不要清理 `ota升级包` 目录下的旧文件**，每次打包直接覆盖同名 zip 即可，旧文件由用户自行管理
