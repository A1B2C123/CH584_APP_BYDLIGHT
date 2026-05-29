# 任务计划：滑动触摸条 SLIDE 检测 + 双击误触修复

## 目标
修复滑动触摸条时不触发 SLIDE、误触双击、长按误触滑动等问题。

## 最终参数（2026-05-28）

| 参数 | 值 | 说明 |
|------|-----|------|
| `MIN_SLIDE_DISPLACEMENT` | 2 | 2个半步触发（1太敏感噪声误触发） |
| `SLIDE_DEBOUNCE_TICKS` | 5 | 50ms冷却防抖 |
| `RELEASE_CONFIRM` | 10 | 100ms松手确认（过滤SG3259M过渡间隙） |
| `DCLICK_WAIT_MS` | 120 | 120ms双击窗口 |
| `SLIDE timer guard` | <550ms | 超过不检测SLIDE（长按600ms） |
| 跨按压SLIDE阈值 | 5 | 2.5个物理键位移触发 |
| SLIDE时`timer=0` | — | 重置timer，连续滑动不被守卫阻断 |

## 修改文件清单

### `HAL/Touch_Key/protocol.h`
- `RELEASE_CONFIRM`: 3→10
- `DCLICK_WAIT_MS`: 220→120
- `MIN_SLIDE_DISPLACEMENT`: 2（保持不变）

### `HAL/Touch_Key/protocol.c`
1. **KeyToPosFine 扩展**：增加三键/四键相邻组合映射（SG3259M过渡期间的多键组合不再返回0）
2. **pos=0 保留 debounce 状态**：无效多键组合不中断位置追踪
3. **press_moved debounce 重置时设置**：位置变化即标记有位移
4. **SLIDE 去抖阈值 3→2**：20ms确认位置（原30ms）
5. **SLIDE timer 守卫 <550ms**：防止长按期间噪声触发SLIDE
6. **SLIDE 触发时 timer=0**：重置timer，连续滑动不被守卫阻断
7. **跨按压SLIDE检测**（新增）：ST_IDLE和ST_RELEASE中，比较上次松手位置与本次按压位置，位移≥5触发SLIDE
8. **press_moved 跨按压保留**：不在ST_IDLE→ST_DEBOUNCE清零，改在ST_RELEASE超时/DCLICK时清零
9. **last_release_pos / release_timer**（新增变量）：记录松手位置和时间
10. **I2C 失败重试**：Touch_GetCurrPos 首次返回0时重试一次
11. **诊断日志**：每100ms打印kv/pos/anchor/debounce（可移除）

### `tools/test_tools/touch_fsm_simulator.py`
- 同步所有固件修改
- 39个测试用例全部通过

## 测试用例覆盖

| 类别 | 测试 | 说明 |
|------|------|------|
| 长按 | T01, T02, T14, T15 | 600ms触发、冷却期 |
| 双击 | T03-T06, T17, T22 | 标准/偏差/边界 |
| 滑动 | T07-T10, T13, T16, T18 | 实时/大跨度/反向 |
| 噪声 | T12, S03, S09 | 抖动/微抖/三键 |
| 快速操作 | T19-T21, T23-T24 | 快速滑动/跨按压SLIDE |
| SG3259M | T25 | 多键过渡组合 |
| 场景 | S01-S10, F01-F03 | 全行程/双击混合 |

## 验证方法
```bash
python tools/test_tools/touch_fsm_simulator.py
```
