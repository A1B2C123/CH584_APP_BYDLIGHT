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

    # ---- CHAR9 写回调（修复后：同步发 State2） ----
    def handle_char9_write(self, value: int):
        """车机写 CHAR9（灯效选择）"""
        self.color_mode = value & 0x07
        self.MODEGROUP1Char9[0] = self.color_mode
        self.MODEGROUP1_Char9Notify(bytes([value]))
        # 修复后：同步发 State2，不走延迟
        self.notify_state2_sync_snapshot(0x01)

    # ---- CHAR9 写回调（修复前：延迟发 State2） ----
    def handle_char9_write_old(self, value: int):
        """旧逻辑：CHAR9 写回调 + 延迟 50ms State2"""
        self.color_mode = value & 0x07
        self.MODEGROUP1Char9[0] = self.color_mode
        self.MODEGROUP1_Char9Notify(bytes([value]))
        self.g_state2DeferredPending = 1
        self.ble.schedule_task(
            self.STATE2_DEFERRED_SYNC_DELAY_MS,
            self._deferred_state2_handler
        )

    def _deferred_state2_handler(self):
        if self.g_state2DeferredPending:
            self.g_state2DeferredPending = 0
            self.notify_state2_sync_snapshot(0x01)

    # ---- CHAR3 写回调（接收端同步） ----
    def handle_char3_sync(self, sync_payload: bytes):
        """车机写 CHAR3 全量同步"""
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

        # 回包 + fanout
        self.notify_state2_sync_snapshot(0x01)
        self.notify_modegroup1_sync_params_all()

        # 修复后：补 CHAR1 notify + 更新 GATT 属性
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
    # 测试1: CHAR9 写回调 - 修复后（同步 State2）
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.handle_char9_write(6)  # 切换到自定义颜色
    events = ble.get_event_sequence()

    tests.append(TestCase(
        "T01-CHAR9同步State2",
        "车机写CHAR9(color_mode=6)，CHAR9 echo和State2应同时发出（T+0ms）",
        ["T+0ms CHAR9_echo", "T+0ms CHAR3_State2"]
    ))
    results.append(run_test(tests[-1], ble, events))

    # ============================================================
    # 测试2: CHAR9 写回调 - 修复前（延迟 State2）
    # 对比：旧逻辑有 50ms 间隔
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.handle_char9_write_old(6)  # 旧逻辑
    ble.advance_time(1)  # T+1ms
    # 此时只有 CHAR9 echo，State2 还没发
    events_at_1ms = ble.get_event_sequence()
    ble.advance_time(50)  # T+51ms，State2 应该发了
    events_at_51ms = ble.get_event_sequence()

    tests.append(TestCase(
        "T02-CHAR9旧逻辑延迟对比",
        "旧逻辑：CHAR9在T+0ms，State2在T+51ms（50ms延迟+1ms精度），有间隔",
        ["T+0ms CHAR9_echo", "T+51ms CHAR3_State2"]
    ))
    results.append(run_test(tests[-1], ble, events_at_51ms))

    # 验证 T+1ms 时还没有 State2
    state2_at_1ms = [e for e in events_at_1ms if "State2" in e]
    t02_sub = len(state2_at_1ms) == 0
    print(f"  {'PASS' if t02_sub else 'FAIL'} T+1ms时State2未发出: {events_at_1ms}")
    results.append(t02_sub)

    # ============================================================
    # 测试3: CHAR3 同步后补 CHAR1 notify
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    sync_payload = bytes([
        1,    # sleep_switch=1 (开)
        6,    # color_mode=6 (自定义)
        1,    # run_mode=1 (拾音)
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
        "T03-CHAR3同步补CHAR1",
        "车机写CHAR3全量同步，应发State2+6参数fanout+CHAR1 notify",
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

    # 验证 CHAR1 GATT 属性已更新
    char1_ok = fw.MODESTATE1Char1[0] == 1
    print(f"  {'PASS' if char1_ok else 'FAIL'} MODESTATE1Char1[0]={fw.MODESTATE1Char1[0]} (expect 1)")
    results.append(char1_ok)

    # ============================================================
    # 测试4: CHAR3 同步 sleep_switch=0
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    sync_payload2 = bytes([
        0,    # sleep_switch=0 (关)
        3,    # color_mode=3 (浪漫)
        0,    # run_mode=0 (常亮)
        1,    # light_dir=1
        1,    # auto_bright_switch=1
        70,   # auto_bright_val
        50,   # manual_bright_val
        0, 0, 0, 0, 0, 0, 0, 0, 0,
    ])
    fw.handle_char3_sync(sync_payload2)
    events = ble.get_event_sequence()

    # 检查 CHAR1 notify 的数据是 0x00
    char1_events = ble.get_char_events("CHAR1_sleep_switch")
    char1_data_ok = len(char1_events) == 1 and char1_events[0].data == b'\x00'
    print(f"\n{'='*60}")
    print(f"{'PASS' if char1_data_ok else 'FAIL'} T04-CHAR3同步sleep_switch=0")
    print(f"  CHAR1 notify data: {char1_events[0].data.hex() if char1_events else 'NONE'} (expect 00)")
    results.append(char1_data_ok)

    # 验证 GATT 属性
    char1_gatt_ok = fw.MODESTATE1Char1[0] == 0
    print(f"  {'PASS' if char1_gatt_ok else 'FAIL'} MODESTATE1Char1[0]={fw.MODESTATE1Char1[0]} (expect 0)")
    results.append(char1_gatt_ok)

    # ============================================================
    # 测试5: CHAR9 切换灯效（从主题到自定义）
    # ============================================================
    ble = MockBLE()
    fw = FirmwareState(ble)
    fw.color_mode = 1  # 初始：运动主题
    fw.handle_char9_write(6)  # 切换到自定义
    events = ble.get_event_sequence()

    # 确认 CHAR9 echo 和 State2 同时发出
    char9_time = None
    state2_time = None
    for e in ble.events:
        if e.char == "CHAR9_echo":
            char9_time = e.timestamp_ms
        if e.char == "CHAR3_State2":
            state2_time = e.timestamp_ms

    same_time = char9_time == state2_time
    print(f"\n{'='*60}")
    print(f"{'PASS' if same_time else 'FAIL'} T05-CHAR9和State2同时发出")
    print(f"  CHAR9_echo at T+{char9_time}ms, State2 at T+{state2_time}ms")
    results.append(same_time)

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
