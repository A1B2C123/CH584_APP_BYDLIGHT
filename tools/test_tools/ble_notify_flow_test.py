#!/usr/bin/env python3
"""
BLE 通知流程模拟测试
验证 CHAR9/CHAR3/CHAR1 写回调的通知序列是否正确

用法: python ble_notify_flow_test.py
"""

import sys
import io
from dataclasses import dataclass, field
from typing import List, Tuple


# ============================================================
# 模拟 BLE 通知系统
# ============================================================

class NotifyEvent:
    """一次 BLE notify 事件"""
    def __init__(self, char: str, data: bytes, timestamp_ms: int):
        self.char = char
        self.data = data
        self.timestamp_ms = timestamp_ms

    def __repr__(self):
        data_hex = self.data.hex() if self.data else ""
        return f"T+{self.timestamp_ms}ms {self.char} [{data_hex}]"


class MockBLE:
    """模拟 BLE 通知收集器"""
    def __init__(self):
        self.events: List[NotifyEvent] = []
        self.time_ms = 0
        self.pending_tasks: List[Tuple[int, callable]] = []

    def notify(self, char: str, data: bytes):
        self.events.append(NotifyEvent(char, data, self.time_ms))

    def schedule_task(self, delay_ms: int, callback):
        self.pending_tasks.append((self.time_ms + delay_ms, callback))

    def advance_time(self, dt_ms: int):
        self.time_ms += dt_ms
        # 执行到期的定时任务
        executed = []
        for scheduled_time, callback in self.pending_tasks:
            if self.time_ms >= scheduled_time:
                callback()
                executed.append((scheduled_time, callback))
        for item in executed:
            self.pending_tasks.remove(item)

    def get_char_events(self, char: str) -> List[NotifyEvent]:
        return [e for e in self.events if e.char == char]

    def get_event_sequence(self) -> List[str]:
        return [f"T+{e.timestamp_ms}ms {e.char}" for e in self.events]

    def clear(self):
        self.events.clear()
        self.pending_tasks.clear()
        self.time_ms = 0


# ============================================================
# 模拟固件状态
# ============================================================

class FirmwareState:
    """模拟固件运行时状态"""
    def __init__(self, ble: MockBLE):
        self.ble = ble
        # ModeGroup1 mirrors
        self.MODEGROUP1Char5 = bytearray(1)   # run_mode
        self.MODEGROUP1Char7 = bytearray(1)   # light_dir
        self.MODEGROUP1Char9 = bytearray(1)   # color_mode
        self.MODEGROUP1Char11 = bytearray(18)  # color hex18
        self.MODEGROUP1Char13 = bytearray(1)  # auto_bright_switch
        self.MODEGROUP1Char15 = bytearray(1)  # manual_bright_val
        # MODESTATE1
        self.MODESTATE1Char1 = bytearray(1)   # sleep_switch
        # frame payload
        self.sleep_switch = 0
        self.color_mode = 0
        self.run_mode = 0
        self.light_dir = 0
        self.auto_bright_switch = 0
        self.auto_bright_val = 65
        self.manual_bright_val = 65
        self.custom_rgb = bytearray(3)
        self.grad_start_rgb = bytearray(3)
        self.grad_end_rgb = bytearray(3)
        # deferred sync
        self.g_state2DeferredPending = 0
        self.STATE2_DEFERRED_SYNC_DELAY_MS = 50

    def build_state2_payload(self) -> bytes:
        """构建 State2 16字节载荷"""
        return bytes([
            self.sleep_switch,
            self.color_mode,
            self.run_mode,
            self.light_dir,
            self.auto_bright_switch,
            self.auto_bright_val,
            self.manual_bright_val,
            self.custom_rgb[0], self.custom_rgb[1], self.custom_rgb[2],
            self.grad_start_rgb[0], self.grad_start_rgb[1], self.grad_start_rgb[2],
            self.grad_end_rgb[0], self.grad_end_rgb[1], self.grad_end_rgb[2],
        ])

    def notify_state2_sync_snapshot(self, flag: int):
        """发送 State2 快照"""
        payload = self.build_state2_payload()
        self.ble.notify("CHAR3_State2", payload)

    def notify_modegroup1_sync_params_all(self):
        """扇出 6 个 ModeGroup1 参数"""
        self.ble.notify("CHAR5_run_mode", bytes([self.MODEGROUP1Char5[0]]))
        self.ble.notify("CHAR7_light_dir", bytes([self.MODEGROUP1Char7[0]]))
        self.ble.notify("CHAR9_color_mode", bytes([self.MODEGROUP1Char9[0]]))
        self.ble.notify("CHAR13_auto_bright", bytes([self.MODEGROUP1Char13[0]]))
        self.ble.notify("CHAR15_manual_bright", bytes([self.MODEGROUP1Char15[0]]))

    def MODEGROUP1_Char9Notify(self, data: bytes):
        self.ble.notify("CHAR9_echo", data)

    def MODESTATE1_Char1Notify(self, data: bytes):
        self.ble.notify("CHAR1_sleep_switch", data)

    # ---- CHAR9 写回调（当前固件：值检查 + deferred echo + deferred State2） ----
    def handle_char9_write(self, value: int):
        """车机写 CHAR9（灯效选择）"""
        new_color = value & 0x07
        if new_color != self.color_mode:  # 值变化检查
            self.color_mode = new_color
            self.MODEGROUP1Char9[0] = self.color_mode
            # Deferred echo (0ms → next tick)
            self.ble.schedule_task(0, lambda: self.MODEGROUP1_Char9Notify(bytes([value])))
            # Deferred State2 (50ms)
            self.g_state2DeferredPending = 1
            self.ble.schedule_task(50, self._deferred_state2_handler)

    def _deferred_state2_handler(self):
        if self.g_state2DeferredPending:
            self.g_state2DeferredPending = 0
            self.notify_state2_sync_snapshot(0x01)

    # ---- CHAR3 写回调（当前固件：memcmp检查 + 条件回复） ----
    def handle_char3_sync(self, sync_payload: bytes):
        """车机写 CHAR3 全量同步"""
        old_payload = self.build_state2_payload()

        # 应用新状态
        self.sleep_switch = sync_payload[0]
        self.color_mode = sync_payload[1]
        self.run_mode = sync_payload[2]
        self.light_dir = sync_payload[3]
        self.auto_bright_switch = sync_payload[4]
        self.auto_bright_val = sync_payload[5]
        self.manual_bright_val = sync_payload[6]

        # 更新 ModeGroup1 mirrors
        self.MODEGROUP1Char5[0] = self.run_mode
        self.MODEGROUP1Char7[0] = self.light_dir
        self.MODEGROUP1Char9[0] = self.color_mode
        self.MODEGROUP1Char13[0] = self.auto_bright_switch
        self.MODEGROUP1Char15[0] = self.manual_bright_val

        # memcmp 检查：状态没变就不发任何包
        if sync_payload != old_payload:
            # 回包 + fanout
            self.notify_state2_sync_snapshot(0x01)
            self.notify_modegroup1_sync_params_all()
            # 补 CHAR1 notify
            vb = self.sleep_switch & 0x01
            self.MODESTATE1Char1[0] = vb
            self.MODESTATE1_Char1Notify(bytes([vb]))


# ============================================================
# 测试用例
# ============================================================

@dataclass
class TestCase:
    name: str
    desc: str
    expect_events: List[str]  # 期望的通知序列（T+Xms CHAR_NAME）


def run_test(tc: TestCase, ble: MockBLE, actual_events: List[str]) -> bool:
    ok = actual_events == tc.expect_events
    status = "PASS" if ok else "FAIL"
    print(f"\n{'='*60}")
    print(f"[{status}] {tc.name}")
    print(f"  {tc.desc}")
    print(f"  expect: {tc.expect_events}")
    print(f"  actual: {actual_events}")
    if not ok:
        # 找出差异
        for i, (e, a) in enumerate(zip(tc.expect_events, actual_events)):
            if e != a:
                print(f"  diff at [{i}]: expect={e} actual={a}")
        if len(tc.expect_events) != len(actual_events):
            print(f"  length: expect={len(tc.expect_events)} actual={len(actual_events)}")
    return ok


def main():
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
    tests = []
    results = []

    # ============================================================
    # 测试1: CHAR9 写回调 - deferred echo + deferred State2
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.handle_char9_write(6)  # 切换到自定义颜色
    # 0ms deferred echo 会在下一 tick 发出
    ble.advance_time(0)
    events_after_echo = ble.get_event_sequence()
    # 50ms deferred State2
    ble.advance_time(50)
    events_after_state2 = ble.get_event_sequence()

    tests.append(TestCase(
        "T01-CHAR9 deferred echo + State2",
        "车机写CHAR9(color_mode=6)，0ms后echo，50ms后State2",
        ["T+0ms CHAR9_echo", "T+50ms CHAR3_State2"]
    ))
    results.append(run_test(tests[-1], ble, events_after_state2))
    # 确认 T+0ms 时只有 echo
    echo_only = len([e for e in events_after_echo if "State2" in e]) == 0
    print(f"  {'PASS' if echo_only else 'FAIL'} T+0ms时State2未发出: {events_after_echo}")
    results.append(echo_only)

    # ============================================================
    # 测试2: CHAR9 值变化检查 - 相同值不处理
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.color_mode = 3  # 当前颜色=3
    fw.handle_char9_write(3)  # 写入相同颜色
    ble.advance_time(100)  # 推进100ms
    events = ble.get_event_sequence()

    tests.append(TestCase(
        "T02-CHAR9值变化检查",
        "写相同颜色(color_mode=3)，值没变应跳过所有处理",
        []  # 没有任何 notify
    ))
    results.append(run_test(tests[-1], ble, events))

    # ============================================================
    # 测试3: CHAR3 同步 - 状态改变了发全部
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.color_mode = 0  # 初始状态
    sync_payload = bytes([
        1,    # sleep_switch=1
        6,    # color_mode=6 (变化!)
        1,    # run_mode=1
        2,    # light_dir=2
        0,    # auto_bright_switch=0
        65,   # auto_bright_val
        80,   # manual_bright_val
        0xFF, 0x00, 0x00,  # custom_rgb red
        0x00, 0xFF, 0x00,  # grad_start green
        0x00, 0x00, 0xFF,  # grad_end blue
    ])
    fw.handle_char3_sync(sync_payload)
    events = ble.get_event_sequence()

    tests.append(TestCase(
        "T03-CHAR3状态改变->发全部",
        "状态变化了，应发State2回包+6参数fanout+CHAR1",
        [
            "T+0ms CHAR3_State2",
            "T+0ms CHAR5_run_mode",
            "T+0ms CHAR7_light_dir",
            "T+0ms CHAR9_color_mode",
            "T+0ms CHAR13_auto_bright",
            "T+0ms CHAR15_manual_bright",
            "T+0ms CHAR1_sleep_switch",
        ]
    ))
    results.append(run_test(tests[-1], ble, events))
    char1_ok = fw.MODESTATE1Char1[0] == 1
    print(f"  {'PASS' if char1_ok else 'FAIL'} MODESTATE1Char1[0]={fw.MODESTATE1Char1[0]} (expect 1)")
    results.append(char1_ok)

    # ============================================================
    # 测试4: CHAR3 同步 - 回路切断！状态相同不发任何包
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    # 设置初始状态
    fw.sleep_switch = 1
    fw.color_mode = 6
    fw.run_mode = 1
    fw.light_dir = 2
    fw.auto_bright_switch = 0
    fw.auto_bright_val = 65
    fw.manual_bright_val = 80
    fw.custom_rgb = bytearray([0xFF, 0x00, 0x00])
    fw.grad_start_rgb = bytearray([0x00, 0xFF, 0x00])
    fw.grad_end_rgb = bytearray([0x00, 0x00, 0xFF])

    # 写入完全相同的状态（模拟双灯回路）
    same_payload = bytes([
        1, 6, 1, 2, 0, 65, 80,
        0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF,
    ])
    fw.handle_char3_sync(same_payload)
    events = ble.get_event_sequence()

    tests.append(TestCase(
        "T04-回路切断-相同状态不发包",
        "CHAR3收到相同状态，memcmp==0 → 不发任何notify",
        []  # 什么也不发！
    ))
    results.append(run_test(tests[-1], ble, events))

    # ============================================================
    # 测试5: 双灯回路模拟 - 完整一轮同步后停止
    # ============================================================
    ble = MockBLE()
    fw_a = FirmwareState(ble)  # 灯A
    fw_b = FirmwareState(ble)  # 灯B

    # 用户点颜色6
    fw_a.handle_char9_write(6)
    ble.advance_time(0)  # echo
    ble.advance_time(50)  # State2

    # 车机转发State2给灯B
    state2_from_a = fw_a.build_state2_payload()  # color_mode=6
    fw_b.handle_char3_sync(state2_from_a)  # 灯B状态变化 → 应发包

    # 车机转发灯B的回包给灯A（回路！）
    state2_from_b = fw_b.build_state2_payload()  # 也是color_mode=6
    fw_a.handle_char3_sync(state2_from_b)  # 灯A已经是6 → memcmp==0 → 不发包

    events = ble.get_event_sequence()

    # 从事件序列中提取关键事件
    events_str = '\n'.join([f"    {e}" for e in events])

    tests.append(TestCase(
        "T05-双灯回路模拟",
        "灯A颜色变化→State2→灯B同步→State2回传→灯A收到相同状态→不发包",
        [
            "T+0ms CHAR9_echo",       # 灯A echo
            "T+50ms CHAR3_State2",    # 灯A State2
            "T+50ms CHAR3_State2",    # 灯B回包（状态变化）
            "T+50ms CHAR5_run_mode",  # 灯B fanout
            "T+50ms CHAR7_light_dir",
            "T+50ms CHAR9_color_mode",
            "T+50ms CHAR13_auto_bright",
            "T+50ms CHAR15_manual_bright",
            "T+50ms CHAR1_sleep_switch",
            # ← 灯A收到相同状态 → 无任何notify！回路切断
        ]
    ))
    results.append(run_test(tests[-1], ble, events))

    # ============================================================
    # 汇总
    # ============================================================
    passed = sum(1 for r in results if r)
    failed = len(results) - passed
    print(f"\n{'='*60}")
    print(f"总计: {len(results)}  通过: {passed}  失败: {failed}")
    if failed:
        print("有测试用例失败!")
        sys.exit(1)
    print("全部通过!")
    sys.exit(0)


if __name__ == "__main__":
    main()
