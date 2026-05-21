---
name: ota-package
description: >
  BYD 氛围灯 OTA 固件打包。将 BIN 固件打包成 zip，包含 A/B 分区和 Config.xml。
  触发词：打包、ota打包、固件打包、package
allowed-tools: Bash, Read, Write
---

# OTA 固件打包

将 BIN 固件打包成 BYD 车机要求的 zip 格式。

## 输入

用户提供 BIN 固件文件路径，例如：
```
D:\path\to\1.4.7.20260520_LEFT.BIN
```

从文件名解析：
- **版本号**: `1.4.7.20260520`
- **左右侧**: `LEFT` 或 `RIGHT`

## ModelID 映射

| 侧 | ModelID | 宏定义 |
|----|---------|--------|
| LEFT | `0x780B73` | `BYD_AMBIENT_RIGHT_SIDE=0` |
| RIGHT | `0x167501` | `BYD_AMBIENT_RIGHT_SIDE=1` |

## 目录结构

zip 包内必须包含版本号文件夹：

```
1.4.7.20260520_LEFT.zip
└── 1.4.7.20260520_LEFT/
    ├── 1.4.7.20260520_A.bin   # A分区固件（与B相同）
    ├── 1.4.7.20260520_B.bin   # B分区固件
    └── Config.xml             # 校验与配置
```

## 打包步骤

### Step 1: 计算 MD5

```bash
md5sum "<BIN文件路径>"
```

### Step 2: 创建目录结构

```bash
# 版本号目录名 = 文件名去掉 .BIN 后缀
DIR_NAME="1.4.7.20260520_LEFT"
mkdir -p "<输出目录>/$DIR_NAME"
cp "<BIN文件路径>" "<输出目录>/$DIR_NAME/1.4.7.20260520_A.bin"
cp "<BIN文件路径>" "<输出目录>/$DIR_NAME/1.4.7.20260520_B.bin"
```

A 和 B 分区内容相同（同一份固件）。

### Step 3: 生成 Config.xml

```xml
<Configure>
  <ModelID Used="true">0x780B73</ModelID>
  <MD5 Used="true" FileName="1.4.7.20260520_A.bin">MD5值</MD5>
  <MD5 Used="true" FileName="1.4.7.20260520_B.bin">MD5值</MD5>
</Configure>
```

### Step 4: 打包 zip（包含文件夹）

```bash
# Windows 用 PowerShell（系统无 zip 命令）
powershell -Command "Compress-Archive -Path '<输出目录>/$DIR_NAME' -DestinationPath '<输出目录>/$DIR_NAME.zip' -Force"
```

**注意**: `Compress-Archive` 传入文件夹路径（不是 `/*`），这样 zip 内会包含文件夹本身。

### Step 5: 验证并清理

```bash
# 验证 zip 内容
powershell -Command "Expand-Archive -Path '<zip路径>' -DestinationPath '<临时目录>' -Force; Get-ChildItem -Recurse '<临时目录>' | Select-Object FullName, Length"

# 确认无误后删除临时目录和解包后的文件夹
rm -rf "<临时目录>" "<输出目录>/$DIR_NAME"
```

## 输出

最终输出目录结构：
```
<输出目录>/
├── 1.4.7.20260520_LEFT.zip   # 可直接发给车机的 OTA 包
└── 1.4.7.20260520_LEFT.BIN  # 原始固件（保留）
```

## 注意事项

- A/B 分区固件内容相同，MD5 也相同
- zip 内必须有版本号文件夹，不能直接放 bin 和 xml
- Windows 环境用 `powershell -Command "Compress-Archive"` 而非 `zip` 命令
- 文件名中的 LEFT/RIGHT 必须保留，用于区分左右侧灯
