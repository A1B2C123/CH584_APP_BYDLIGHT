# 项目交接说明

## 1. 文档目的

本文档用于项目交接，面向后续接手本工程的开发人员。

交接范围包括：

- CH584 APP 固件工程
- 真 A/B OTA 镜像生成流程
- BYD OTA 升级包生成流程

## 2. 工程入口

推荐直接使用下面这个工程文件打开项目：

- [BackupUpgrade_OTA.wvproj](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/BackupUpgrade_OTA.wvproj)

原因：

- 该文件保存了 MRS 工程配置
- 头文件路径使用的是工程相对路径
- 链接脚本路径使用的是工程相对路径
- post-build 配置已经集成在工程里

注意：

- 不要把 [obj/makefile](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/makefile) 当作交接入口
- `obj/makefile` 属于生成文件，重新导入工程后可能会被重新生成

## 3. 环境要求

目标机器至少需要具备以下环境：

- MounRiver Studio 2.4.0
- WCH RISC-V 工具链（通过 MRS 提供）
- Python 3，并且命令行为 `python`

当前有效构建链已经不再依赖 `dd`。  
OTA `.bin` 的组装现在由 `tools/make_ota_image.py` 完成。

## 4. 目录与路径说明

项目目录可以整体移动，不强依赖固定盘符或固定根目录。  
但需要满足以下前提：

- 保持工程目录结构完整
- 使用 `BackupUpgrade_OTA.wvproj` 打开工程
- 重新导入后，如有需要，让 MRS 重新生成构建输出

仓库中仍然可能存在一些带本机路径的信息，例如：

- 编辑器快照
- 日志文件
- 临时调试脚本

这些文件不能作为构建依据。

## 5. 主要构建产物

主要产物目录：

- [obj](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj)

关键产物说明：

- `APP_A.bin.tmp`
  - A 分区裸镜像
  - 链接地址为 `0x4000`
  - 可用于校验和手工烧录分析

- `APP_A.hex`
  - A 分区烧录文件

- `APP_A.bin`
  - A 分区 OTA 镜像
  - 格式为：前 `0x4000` 字节全 0 + 实际固件内容

- `APP_B.bin.tmp`
  - B 分区裸镜像
  - 链接地址为 `0x22000`

- `APP_B.hex`
  - B 分区烧录文件

- `BackupUpgrade_OTA.hex`
  - MRS 默认构建产物之一
  - 当前仍会生成
  - 不作为真 A/B 分区烧录或 OTA 交付文件使用

- `APP_B.bin`
  - B 分区 OTA 镜像
  - 格式为：前 `0x4000` 字节全 0 + 实际固件内容

## 6. 后处理脚本说明

当前 OTA 后处理涉及以下脚本：

- [patch_crc32.py](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/tools/patch_crc32.py)
  - 写入 OTA 头字段
  - 填充 `fw_size`、`crc32`、`magic`、`link_base`
  - `--link-base` 为必填参数

- [make_ota_image.py](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/tools/make_ota_image.py)
  - 将 `.bin.tmp` 组装为 OTA `.bin`
  - 即在裸镜像前补 `0x4000` 字节的全 0 区域

- [ota_pack.py](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/ota_pack.py)
  - 校验 A/B 镜像
  - 生成 BYD OTA 压缩包

## 7. 推荐使用流程

### 7.1 在 MRS 中编译

推荐流程：

1. 打开 `BackupUpgrade_OTA.wvproj`
2. 在 MRS 中执行 Build
3. 编译完成后确认 `obj/` 下重新生成以下文件：
   - `APP_A.bin.tmp`
   - `APP_A.bin`
   - `APP_B.bin.tmp`
   - `APP_B.bin`

### 7.2 OTA 打包

在 [obj](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj) 目录下执行：

```bash
python ota_pack.py
```

期望输出：

- `ota升级包/<版本号>_<LEFT|RIGHT>.zip`

压缩包内容固定为：

- `<版本号>_A.bin`
- `<版本号>_B.bin`
- `Config.xml`

## 8. ota_pack.py 已做的校验

当前 [ota_pack.py](D:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/obj/ota_pack.py) 已经内置以下校验：

- `APP_A.bin.tmp` 必须存在
- `APP_B.bin.tmp` 必须存在
- `APP_A.bin` 必须存在
- `APP_B.bin` 必须存在
- A 裸镜像 `magic == 0x42594441`
- B 裸镜像 `magic == 0x42594441`
- A 裸镜像 `link_base == 0x00004000`
- B 裸镜像 `link_base == 0x00022000`
- `APP_A.bin` 与 `APP_B.bin` 的 MD5 必须不同
- `Config.xml` 中的 `ModelID`、`FileName`、`MD5` 必须与实际产物一致
- zip 根目录文件集合必须精确匹配

## 9. link_base 保护说明

当前工程已实现 link_base 保护。

保护点包括：

- APP 侧 `APP/byd_ota.c`
  - CRC32 通过后会调用 `verify_link_base()`
- APP 侧 `APP/ota_crc.c`
  - 已实现 `verify_link_base()`
- IAP 侧 `CH584_IAP_BYDLIGHT_V00_SRC/APP/peripheral_main.c`
  - 跳转前会再次校验 `verify_link_base()`

其作用是防止：

- A 镜像被写到 B 分区
- B 镜像被写到 A 分区
- 旧格式镜像误通过
## 10. 常见问题与注意事项

### 10.1 工程能打开，但不能编译

通常不是源码问题，而是环境问题。

优先检查：

- MRS 版本是否正确
- WCH 工具链是否可用
- `python` 是否可在命令行执行

### 10.2 命令行直接 make 失败

这是可能出现的情况。原因通常是：

- 当前机器没有把 `make` 放进 PATH
- 命令行环境不是 MRS 对应的构建环境

交接后的标准做法是：

- 通过 `BackupUpgrade_OTA.wvproj` 用 MRS 打开
- 在 MRS 内执行 Build

### 10.3 手工烧录 B 分区时启动失败

不能把 `APP_B.bin` 从 `0x0000` 开始烧录。

正确方式：

- 使用 `APP_B.bin.tmp`
- 烧录地址为 `0x22000`

原因：

- `APP_B.bin` 是 OTA 传输镜像，前面带 `0x4000` 字节零区
- 如果从 `0x0000` 烧录，会覆盖 IAP 区域

### 10.4 OTA 打包成功，但 A/B 实际上是同一份内容

当前 `ota_pack.py` 已经通过 MD5 不同校验拦截这种情况。  
如果仍然出现相关问题，重点排查：

- B 镜像是否重新编译
- B 是否确实使用了 `Link_B.ld`
- `obj/` 下是否混入旧产物

### 10.5 重新打开工程后，MRS 生成文件和仓库快照不同

以下文件应视为生成物，而不是工程真源：

- `obj/makefile`
- `obj/*.o`
- `obj/*.elf`
- `obj/*.map`
- `obj/*.lst`

因此：

- 不要根据这些文件反向判断工程配置
- 以 `wvproj` 和源码目录为准

## 11. 交接后的推荐验收步骤

建议接手人按以下顺序做一次完整验收：

1. 打开 `BackupUpgrade_OTA.wvproj`
2. 在 MRS 中成功编译
3. 确认 A/B 产物重新生成
4. 在 `obj/` 目录执行 `python ota_pack.py`
5. 确认 OTA zip 成功生成
6. 确认 `APP_A.bin` 与 `APP_B.bin` 的 MD5 不相同
7. 如果有硬件条件，再继续验证：
   - B 裸镜像从 `0x22000` 可正常启动
   - A -> B OTA 正常
   - B -> A OTA 正常

## 12. 补充说明

- 当前 OTA 包命名规则为：`<版本号>_<LEFT|RIGHT>.zip`
- 左右侧与版本号来自 `CONFIG.h`
- `ModelID` 会与 `Profile/devinfo_service.c` 做一致性校验
