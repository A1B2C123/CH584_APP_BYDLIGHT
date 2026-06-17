#!/usr/bin/env python3
"""
触摸状态机模拟器 V5 - 与 protocol.c 固件逻辑 1:1 对齐
用于验证触摸条交互体验，发现逻辑问题

用法: python touch_fsm_simulator_v2.py
"""

import sys, io
from enum import IntEnum
from dataclasses import dataclass
from typing import List, Tuple


class Op(IntEnum):
    NONE = 0; CLICK = 1; DCLICK = 2; LONG = 3; SLIDE = 4


# 与 protocol.h 完全一致的参数
KEY_1=0x04; KEY_2=0x02; KEY_3=0x01; KEY_4=0x08; KEY_5=0x10; KEY_6=0x20
TICK_MS=10; LONG_PRESS_MS=600; DCLICK_WAIT_MS=350
RELEASE_CONFIRM=3; LONG_LOCK_TIMEOUT=30; UNLOCK_COOLDOWN=3
SLIDE_DEBOUNCE_TICKS=5; MIN_SLIDE_DISPLACEMENT=2; PRESS_POS_DEBOUNCE=3

ST_IDLE=0; ST_DEBOUNCE=1; ST_PRESS=2; ST_RELEASE=3; ST_DEBOUNCE2=4; ST_LOCK=5

POS_TO_KEY = {1:KEY_6, 2:KEY_5, 3:KEY_4, 4:KEY_3, 5:KEY_2, 6:KEY_1}


def key_to_pos_fine(key):
    """与固件 KeyToPosFine 完全一致：只接受单键和相邻双键"""
    if key == KEY_6: return 2
    if key == KEY_5: return 4
    if key == KEY_4: return 6
    if key == KEY_3: return 8
    if key == KEY_2: return 10
    if key == KEY_1: return 12
    if key == KEY_5+KEY_6: return 3
    if key == KEY_4+KEY_5: return 5
    if key == KEY_3+KEY_4: return 7
    if key == KEY_2+KEY_3: return 9
    if key == KEY_1+KEY_2: return 11
    return 0


def pos_to_key(phys):
    return POS_TO_KEY.get(phys, 0)


def pos_to_dual_key(p1, p2):
    return pos_to_key(p1) | pos_to_key(p2)


@dataclass
class TouchFSM:
    """与 protocol.c Touch_Process 1:1 对齐的状态机"""
    state: int = ST_IDLE
    timer: int = 0
    press_cnt: int = 0
    start_pos: int = 0
    last_pos: int = 0
    max_pos: int = 0
    min_pos: int = 0
    slide_T: int = 0
    slide_V: int = 0
    last_slide_pos: int = 0
    slide_cooldown: int = 0
    debounce_pos: int = 0
    debounce_cnt: int = 0
    release_cnt: int = 0
    press_moved: int = 0
    prev_had_slide: int = 0
    last_slide_direction: int = 0
    last_release_pos: int = 0
    release_timer: int = 0
    long_locked: int = 0
    lock_timer: int = 0
    cooldown: int = 0
    dclick_pending_release: int = 0

    def process(self, kv):
        op = Op.NONE
        self.timer += TICK_MS
        if self.timer > 65000: self.timer = 65000

        if self.state == ST_IDLE:
            if self.cooldown > 0:
                self.cooldown -= 1

            if self.dclick_pending_release:
                if kv == 0:
                    self.dclick_pending_release = 0
                    self.timer = 0
                    self.press_cnt = 0
                return op

            if kv == 0:
                if self.long_locked:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN
            elif not self.long_locked and self.cooldown == 0:
                pos = key_to_pos_fine(kv)
                if pos != 0:
                    self.state = ST_DEBOUNCE
                    self.debounce_pos = pos
                    self.debounce_cnt = 1
                    self.start_pos = pos
                    self.last_pos = pos
                    self.max_pos = pos
                    self.min_pos = pos
                    self.press_moved = 0
                    self.press_cnt = 0
                    self.timer = 0
            elif self.long_locked:
                self.lock_timer += 1
                if self.lock_timer >= LONG_LOCK_TIMEOUT:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN

        elif self.state == ST_DEBOUNCE:
            if kv != 0:
                pos = key_to_pos_fine(kv)
                if pos != 0:
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                        if self.debounce_cnt >= 2:
                            self.state = ST_PRESS
                            self.start_pos = pos
                            self.last_pos = pos
                            self.max_pos = pos
                            self.min_pos = pos
                            self.last_slide_pos = pos
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1
                        self.start_pos = pos
                        self.last_pos = pos
                        self.max_pos = pos
                        self.min_pos = pos
            else:
                self.state = ST_IDLE

        elif self.state == ST_PRESS:
            if kv != 0:
                pos = key_to_pos_fine(kv)
                if pos != 0:
                    self.last_pos = pos  # 固件：立即更新
                    if pos > self.max_pos: self.max_pos = pos
                    if pos < self.min_pos: self.min_pos = pos
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1
                    if pos != self.start_pos: self.press_moved = 1

            if self.slide_cooldown > 0:
                self.slide_cooldown -= 1

            # 固件：无 debounce_cnt 限制，无 timer 重置
            if self.timer < 550:
                diff = self.last_pos - self.last_slide_pos
                abs_diff = abs(diff)
                if abs_diff >= MIN_SLIDE_DISPLACEMENT and self.slide_cooldown == 0:
                    self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                    self.last_slide_pos = self.last_pos
                    self.timer = 0  # 重置timer，550ms窗口从本次SLIDE重新开始
                    self.press_moved = 1
                    self.prev_had_slide = 1
                    scaled = (abs_diff + 1) // 2
                    if scaled > 5: scaled = 5
                    if scaled < 1: scaled = 1
                    self.slide_V = scaled
                    if diff > 0:
                        self.slide_T = 0x01
                        self.last_slide_direction = 0x01
                        op = Op.SLIDE
                    else:
                        self.slide_T = 0x00
                        self.last_slide_direction = 0x00
                        op = Op.SLIDE

            if self.timer >= LONG_PRESS_MS and kv != 0:
                disp = self.max_pos - self.min_pos
                if disp < 2:
                    op = Op.LONG
                    self.state = ST_LOCK
                    self.long_locked = 1
                    self.lock_timer = 0
                    self.press_cnt += 1
                    return op

            if kv == 0:
                self.release_cnt += 1
                if self.release_cnt >= RELEASE_CONFIRM:
                    self.state = ST_RELEASE
                    self.press_cnt += 1
                    self.timer = 0
                    self.release_cnt = 0
                    self.last_release_pos = self.last_pos
                    self.release_timer = 0
                    self.last_slide_pos = 0
                    self.slide_cooldown = 0
            else:
                self.release_cnt = 0

        elif self.state == ST_RELEASE:
            self.release_timer += TICK_MS

            if kv != 0:
                pos2 = key_to_pos_fine(kv)
                if pos2 != 0:
                    self.state = ST_DEBOUNCE2
                    self.debounce_pos = pos2
                    self.debounce_cnt = 1
                    self.timer = 0
                    return op

            if self.timer >= DCLICK_WAIT_MS:
                self.state = ST_IDLE
                self.press_cnt = 0
                self.press_moved = 0
                self.prev_had_slide = 0

        elif self.state == ST_DEBOUNCE2:
            if kv != 0:
                pos = key_to_pos_fine(kv)
                if pos != 0:
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                        if self.debounce_cnt >= 3:  # 固件：3 tick
                            # cross-slide
                            if self.last_release_pos != 0 and self.release_timer <= 300 and not self.prev_had_slide:
                                cross_diff = pos - self.last_release_pos
                                cross_abs = abs(cross_diff)
                                if cross_abs >= 5 and self.slide_cooldown == 0:
                                    self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                                    self.press_moved = 1
                                    self.prev_had_slide = 1
                                    self.last_slide_pos = pos
                                    scaled = (cross_abs + 1) // 2
                                    if scaled > 5: scaled = 5
                                    if scaled < 1: scaled = 1
                                    self.slide_V = scaled
                                    if cross_diff > 0: self.slide_T = 0x01
                                    else: self.slide_T = 0x00
                                    op = Op.SLIDE
                                    self.state = ST_DEBOUNCE
                                    self.debounce_pos = pos
                                    self.debounce_cnt = 1
                                    self.start_pos = pos
                                    self.last_pos = pos
                                    self.max_pos = pos
                                    self.min_pos = pos
                                    self.timer = 0
                                    return op

                            # 双击
                            diff = pos - self.start_pos
                            adiff = abs(diff)
                            if adiff <= 1 and not self.press_moved:
                                op = Op.DCLICK
                                self.state = ST_IDLE
                                self.dclick_pending_release = 1
                                self.press_cnt += 1
                                return op

                            # 新按压
                            self.state = ST_PRESS
                            self.start_pos = pos
                            self.last_pos = pos
                            self.max_pos = pos
                            self.min_pos = pos
                            self.last_slide_pos = pos
                            self.press_moved = 0
                            self.timer = 0
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1
            else:
                self.state = ST_RELEASE  # 消抖中松手回RELEASE

            if self.timer >= DCLICK_WAIT_MS:
                self.state = ST_IDLE
                self.press_cnt = 0
                self.press_moved = 0
                self.prev_had_slide = 0

        elif self.state == ST_LOCK:
            if kv == 0:
                self.long_locked = 0
                self.lock_timer = 0
                self.cooldown = UNLOCK_COOLDOWN
                self.state = ST_IDLE
                self.prev_had_slide = 0
            else:
                self.lock_timer += 1
                if self.lock_timer >= LONG_LOCK_TIMEOUT:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN
                    self.state = ST_IDLE
                    self.prev_had_slide = 0

        else:
            self.state = ST_IDLE

        return op


# ==============================================================
# 测试用例
# ==============================================================

@dataclass
class TC:
    name: str
    desc: str
    steps: List[Tuple[int, int]]
    expect: List[Op]


def run(tc, out):
    fsm = TouchFSM()
    result = []
    trace = []
    for ticks, kv in tc.steps:
        for _ in range(ticks):
            old_state = fsm.state
            op = fsm.process(kv)
            if op != Op.NONE:
                result.append(op)
                trace.append(f"  t={len(trace)}: {Op(op).name} state={fsm.state} pos={fsm.last_pos}")
    ok = result == tc.expect
    status = "PASS" if ok else "FAIL"
    out.write(f"\n{'='*60}\n")
    out.write(f"[{status}] {tc.name}\n")
    out.write(f"  {tc.desc}\n")
    out.write(f"  expect: {[e.name for e in tc.expect]}\n")
    out.write(f"  actual: {[e.name for e in result]}\n")
    if not ok:
        out.write(f"  fsm: state={fsm.state} start={fsm.start_pos} last={fsm.last_pos} press_moved={fsm.press_moved}\n")
        for t in trace:
            out.write(t + "\n")
    out.flush()
    return ok


def make_tests():
    tests = []

    # === 基础操作 ===
    tests.append(TC("T01-长按600ms", "单键按压61tick触发长按",
        [(61, pos_to_key(3))], [Op.LONG]))

    tests.append(TC("T02-599ms不触发长按", "差1tick不到阈值",
        [(59, pos_to_key(3)), (3, 0), (25, 0)], []))

    # === 双击 ===
    tests.append(TC("T03-标准双击", "pos3按→松→350ms内再按pos3",
        [(8, pos_to_key(3)), (3, 0), (10, 0),
         (8, pos_to_key(3)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("T04-双击偏差1半步", "pos3→dual_key(3,4)，adiff=1≤1，仍判双击",
        [(8, pos_to_key(3)), (3, 0), (10, 0),
         (8, pos_to_dual_key(3,4)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("T05-双击偏差2半步被拒", "pos3→pos5，adiff=2>1，不判双击",
        [(8, pos_to_key(3)), (3, 0), (10, 0),
         (8, pos_to_key(5)), (3, 0), (30, 0)],
        []))

    tests.append(TC("T06-双击窗口超时", "第一次按→松→等400ms→再按，不算双击",
        [(8, pos_to_key(3)), (3, 0), (40, 0),
         (8, pos_to_key(3)), (3, 0), (30, 0)],
        []))

    # === 实时滑动 ===
    tests.append(TC("T07-上滑2格", "pos3→pos4→pos5，每次触发SLIDE",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),
         (15, pos_to_key(5)),
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))

    tests.append(TC("T08-下滑1格", "pos5→pos4",
        [(10, pos_to_key(5)),
         (15, pos_to_key(4)),
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    tests.append(TC("T09-大跨度快速滑动", "pos2→pos6，diff=4半步→V=2",
        [(10, pos_to_key(2)),
         (10, pos_to_key(6)),
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    tests.append(TC("T10-原地抖动不触发", "pos3↔双键中点，位移1<阈值2",
        [(10, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (3, 0), (30, 0)],
        []))

    # === 滑动超时 ===
    tests.append(TC("T11-SLIDE后timer重置", "每次SLIDE后timer重置为0，550ms窗口从本次SLIDE重新开始",
        [(10, pos_to_key(3)),
         (44, pos_to_key(3)),  # 44tick, timer=540<550
         (10, pos_to_key(4)),  # SLIDE触发, timer重置
         (10, pos_to_key(3)),  # SLIDE触发, timer重置
         (10, pos_to_key(3)),  # 保持
         (10, pos_to_key(3)),
         (10, pos_to_key(4)),  # SLIDE触发（timer<550因为每次重置）
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE]))  # 3次SLIDE，timer每次重置

    # === 滑动+双击互斥 ===
    tests.append(TC("T12-滑动后不触发双击", "滑动→松手→再按，press_moved阻止双击",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),  # SLIDE, press_moved=1
         (3, 0), (10, 0),
         (8, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    # === 长按后冷却 ===
    tests.append(TC("T13-长按后冷却期", "长按→松手→冷却期内按被忽略",
        [(61, pos_to_key(3)), (3, 0), (2, pos_to_key(4)), (10, 0)],
        [Op.LONG]))

    tests.append(TC("T14-长按锁超时恢复", "长按→保持到超时→冷却→新滑动",
        [(61, pos_to_key(3)),
         (30, pos_to_key(3)),  # 保持到锁超时
         (3, 0), (3, 0),      # 冷却
         (10, pos_to_key(3)),
         (15, pos_to_key(4)),
         (3, 0), (25, 0)],
        [Op.LONG, Op.SLIDE]))

    # === cross-slide ===
    tests.append(TC("T15-cross-slide", "pos3→松→300ms内按pos6，位移6≥5触发cross-slide",
        [(10, pos_to_key(3)),
         (3, 0), (10, 0),     # 松手，等100ms
         (8, pos_to_key(6)),  # 按pos6，cross_diff=6≥5
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    tests.append(TC("T16-cross-slide位移不足", "pos3→松→按pos4，位移2<5不触发cross-slide",
        [(10, pos_to_key(3)),
         (3, 0), (10, 0),
         (8, pos_to_key(4)),  # cross_diff=2<5
         (3, 0), (30, 0)],
        []))

    # === 真实场景 ===
    tests.append(TC("S01-全行程滑动", "pos1→pos2→...→pos6 逐格",
        [(10, pos_to_key(1)),
         (10, pos_to_key(2)),
         (10, pos_to_key(3)),
         (10, pos_to_key(4)),
         (10, pos_to_key(5)),
         (10, pos_to_key(6)),
         (3, 0), (30, 0)],
        [Op.SLIDE]*5))

    tests.append(TC("S02-快速双击", "快速连按两次",
        [(5, pos_to_key(3)),
         (3, 0), (5, 0),
         (5, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("S03-按住微抖触发长按", "pos3↔双键中点微抖600ms+",
        [(10, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (10, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.LONG]))

    tests.append(TC("S04-滑到底部极限", "pos4→pos5→pos6→保持不触发",
        [(10, pos_to_key(4)),
         (10, pos_to_key(5)),
         (10, pos_to_key(6)),
         (20, pos_to_key(6)),
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))

    tests.append(TC("S05-慢速精确调节", "半步不触发，整步触发",
        [(5, pos_to_key(3)),
         (20, pos_to_dual_key(3,4)),  # 距锚点1<2，不触发
         (20, pos_to_key(4)),         # 距锚点2，触发
         (20, pos_to_dual_key(4,5)),  # 距锚点1，不触发
         (20, pos_to_key(5)),         # 距锚点2，触发
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))

    tests.append(TC("S06-双击后滑动", "双击→等200ms→新按压→滑动",
        [(8, pos_to_key(3)), (3, 0), (10, 0), (8, pos_to_key(3)),
         (3, 0), (20, 0),
         (8, pos_to_key(3)),
         (15, pos_to_key(4)),
         (3, 0), (30, 0)],
        [Op.DCLICK, Op.SLIDE]))

    tests.append(TC("S07-滑动反向回原点", "pos3→pos4(SLIDE)→回pos3(SLIDE)",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),
         (10, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))

    # === 幽灵双击防护 ===
    tests.append(TC("F01-双击后残余按压", "双击→残余按压被阻塞→松手→新按正常",
        [(8, pos_to_key(3)), (3, 0), (10, 0), (8, pos_to_key(3)),
         (10, pos_to_key(3)),  # 残余按压
         (3, 0), (5, 0),
         (8, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.DCLICK]))

    # === 快速滑动不误触双击 ===
    tests.append(TC("F02-快速滑动不误触双击", "pos3→4(SLIDE)→5(SLIDE)→6→松→再按，press_moved阻止双击",
        [(5, pos_to_key(3)),
         (1, pos_to_key(4)),   # diff=2, SLIDE触发, cooldown=5, timer重置
         (5, pos_to_key(5)),   # cooldown过后，diff=2, SLIDE触发
         (1, pos_to_key(6)),
         (3, 0), (10, 0),
         (8, pos_to_key(3)),
         (3, 0), (25, 0)],
        [Op.SLIDE, Op.SLIDE]))  # 两次SLIDE，双击被press_moved阻止

    return tests


def main():
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
    tests = make_tests()
    p = sum(1 for t in tests if run(t, sys.stdout))
    f = len(tests) - p
    print(f"\n{'='*60}")
    print(f"总计: {len(tests)}  通过: {p}  失败: {f}")
    if f:
        print("\n有测试用例失败!")
        sys.exit(1)
    print("\n全部通过!")
    sys.exit(0)


if __name__ == "__main__":
    main()
