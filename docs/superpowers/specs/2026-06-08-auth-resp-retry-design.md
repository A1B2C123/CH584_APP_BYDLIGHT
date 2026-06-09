# AUTH_RESP 超时重发机制

## Context

BLE 加密握手流程：设备发送 AUTH_RESP (0x2002) notify → 车机收到后回复 AUTH_RESULT (0x2006)。

问题：`EVENT_Char3Notify()` 返回 SUCCESS 只是 BLE 栈入队成功，不代表射频发送成功。AUTH_RESP (199B) 可能在射频层丢失。车机没收到就不会回 AUTH_RESULT，设备等到 supervision timeout (9600ms) 断连。

日志证据：两次断连 (17:42, 19:38) 均表现为 `CHAR3 notify ok` 但无 AUTH_RESULT 收到，~9s 后 reason=0x08 SUPERVISION 断连。

## 设计

### 参数

| 参数 | 值 | 说明 |
|------|-----|------|
| 超时时间 | 3000ms | 车机通常 200ms 内回复，3s 留足余量 |
| 最大重试 | 2 次 | 总计发送 3 次（1 原始 + 2 重试） |
| 事件位 | `AUTH_RESP_RETRY_EVT = 0x8000` | peripheral.h 最高空闲位 |

### 流程

```
touch_send_dev_auth_resp()
    ↓
AUTH_RESP notify 入队
    ↓
缓存 AUTH_RESP 帧到 static 变量
    ↓
启动 AUTH_RESP_RETRY_EVT (3000ms)
    ↓
收到 AUTH_RESULT (0x2006)
    → 取消定时器 (tmos_stop_task)
    → 握手正常继续
    ↓
超时触发 (AUTH_RESP_RETRY_EVT)
    → 检查重试计数 < 2
    → 重发缓存的 AUTH_RESP 帧
    → 重试计数 +1
    → 重新启动 AUTH_RESP_RETRY_EVT (3000ms)
    ↓
再次超时且重试计数 >= 2
    → 放弃，打印日志
    → 等待 supervision timeout 自然断连
```

### 关键设计决策

1. **缓存 AUTH_RESP 帧**：签名在 `touch_send_dev_auth_resp()` 内生成，函数返回后签名丢失。需要把完整的 AUTH_RESP 帧（含签名）缓存到 static 变量，重发时直接用缓存帧。

2. **取消时机**：收到 AUTH_RESULT 时调用 `tmos_stop_task(Peripheral_TaskID, AUTH_RESP_RETRY_EVT)`。同时重置重试计数。

3. **序列号不变**：重发用相同的帧（相同 seq、相同签名），车机侧应该能处理重复帧（幂等）。

4. **断连清理**：GAPROLE_WAITING 时取消定时器、清空缓存。

5. **HANDSHAKE 触发不受影响**：AUTH_RESP_RETRY_EVT 超时重发的是 AUTH_RESP 帧，不触发 ECC 预计算。

### 修改文件

| 文件 | 改动 |
|------|------|
| `APP/include/peripheral.h` | 新增 `AUTH_RESP_RETRY_EVT (0x8000)` |
| `APP/peripheral.c` | 新增：缓存变量、重试计数、重发事件处理、取消逻辑 |

### 不需要改的文件

- `Enc/ecc_dsa.c`：签名逻辑不变
- `touch_send_dev_auth_resp()`：发送逻辑不变，只在末尾加缓存+启动定时器

### 日志

```
AUTH_RESP RETRY: cached frame (len=199)
AUTH_RESP RETRY: timeout, resending (attempt 1/3)
AUTH_RESP RETRY: resend ok len=199
AUTH_RESP RETRY: timeout, resending (attempt 2/3)
AUTH_RESP RETRY: resend ok len=199
AUTH_RESP RETRY: max retries reached, giving up
```

收到 AUTH_RESULT 时：
```
AUTH_RESP RETRY: AUTH_RESULT received, cancelled
```

### 边界情况

1. **第一次就成功**：收到 AUTH_RESULT，取消定时器，无重发
2. **第一次丢失，重发成功**：第一次超时后重发，车机回复 AUTH_RESULT
3. **全部丢失**：重试 2 次后放弃，等 supervision timeout 断连
4. **AUTH_RESULT 延迟到达**：超时前到达 → 取消定时器；超时后到达 → 定时器已触发，但 AUTH_RESULT 仍正常处理
5. **断连时定时器还在**：GAPROLE_WAITING 中取消定时器

### 验证

1. 正常握手：无重发日志
2. 模拟丢包：日志显示重发 + AUTH_RESULT 收到
3. 全部丢包：日志显示 2 次重试后放弃
4. 断连后：定时器被取消，无残留
