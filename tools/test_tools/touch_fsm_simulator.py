#!/usr/bin/env python3
"""
触摸状态机模拟器 V4 - 实时滑动 + 11级位置 + 去抖优化
完全复制 protocol.c 新 Touch_Process 逻辑

用法: python touch_fsm_simulator.py
"""

import sys, time
from enum import IntEnum
from dataclasses import dataclass, field
from typing import List, Tuple


class Op(IntEnum):
    NONE = 0; CLICK = 1; DCLICK = 2; LONG = 3; SLIDE = 4


KEY_1=0x04; KEY_2=0x02; KEY_3=0x01; KEY_4=0x08; KEY_5=0x10; KEY_6=0x20

TICK_MS=10; LONG_PRESS_MS=600; DCLICK_WAIT_MS=120  # 双击窗口：120ms
RELEASE_CONFIRM=10  # 松手确认：100ms，过滤SG3259M滑动过渡间隙
LONG_LOCK_TIMEOUT=100; UNLOCK_COOLDOWN=10
SLIDE_DEBOUNCE_TICKS=5  # 滑动去抖：50ms冷却，过滤5-10Hz手抖
MIN_SLIDE_DISPLACEMENT=2  # 位移至少2个半步触发滑动（1太敏感，噪声误触发）

# 状态常量
ST_IDLE=0; ST_DEBOUNCE=1; ST_PRESS=2; ST_RELEASE=3; ST_LOCK=4

# 物理位置 → key值映射
POS_TO_KEY = {1:KEY_6, 2:KEY_5, 3:KEY_4, 4:KEY_3, 5:KEY_2, 6:KEY_1}


def key_to_pos_fine(key):
    """返回 fine_pos (2-12)，偶数=单键，奇数=相邻双键中点"""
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
    # 相邻三键：取中间键位置（SG3259M滑动过渡常见组合）
    if key == KEY_6+KEY_5+KEY_4: return 4
    if key == KEY_5+KEY_4+KEY_3: return 6
    if key == KEY_4+KEY_3+KEY_2: return 8
    if key == KEY_3+KEY_2+KEY_1: return 10
    # 相邻四键：取中间两键中点
    if key == KEY_6+KEY_5+KEY_4+KEY_3: return 5
    if key == KEY_5+KEY_4+KEY_3+KEY_2: return 7
    if key == KEY_4+KEY_3+KEY_2+KEY_1: return 9
    return 0  # 非相邻多键组合 = 噪声


def pos_to_key(phys_pos):
    """物理位置(1-6) → key bitmask（单键）"""
    return POS_TO_KEY.get(phys_pos, 0)


def pos_to_dual_key(p1, p2):
    """两个相邻物理位置(1-6) → 双键 bitmask"""
    assert abs(p2-p1) == 1, f"positions {p1} and {p2} are not adjacent"
    return pos_to_key(p1) | pos_to_key(p2)


@dataclass
class TouchFSM:
    state: int = ST_IDLE
    timer: int = 0
    press_cnt: int = 0
    start_pos: int = 0
    last_pos: int = 0
    max_pos: int = 0
    min_pos: int = 0
    slide_T: int = 0
    slide_V: int = 0
    last_slide_step: int = 0
    last_slide_pos: int = 0   # 锚点算法：上次SLIDE触发时的位置（与固件一致）
    slide_cooldown: int = 0
    debounce_pos: int = 0
    debounce_cnt: int = 0
    release_cnt: int = 0
    long_locked: int = 0
    lock_timer: int = 0
    cooldown: int = 0
    dclick_pending_release: int = 0
    last_release_pos: int = 0    # 上次松手位置（跨按压SLIDE检测）
    release_timer: int = 0       # 松手后经过的时间
    press_moved: int = 0   # 按压期间是否发生过位置变化（排除短滑误触双击）
    prev_had_slide: int = 0  # 上次交互是否触发过SLIDE，阻断cross-slide
    last_slide_direction: int = 0  # 上次SLIDE的实际方向：0x00=DOWN, 0x01=UP

    def process(self, kv):
        op = Op.NONE
        self.timer += TICK_MS
        if self.timer > 65000: self.timer = 65000  # 防止溢出回绕

        # ST_IDLE
        if self.state == ST_IDLE:
            if self.cooldown > 0:
                self.cooldown -= 1
            self.release_timer += TICK_MS

            # 双击后阻塞残余按压
            if self.dclick_pending_release:
                if kv == 0:
                    self.dclick_pending_release = 0
                return op

            if kv == 0:
                if self.long_locked:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN
            elif not self.long_locked and self.cooldown == 0:
                pos = key_to_pos_fine(kv)
                if pos:
                    # 跨按压SLIDE检测：上次松手位置 → 本次按压位置
                    # 阈值=4(2个物理键)：小位移留给双击检测，大位移才是滑动
                    if self.last_release_pos != 0 and self.release_timer <= 300 and not self.prev_had_slide:
                        cross_diff = pos - self.last_release_pos
                        cross_abs = abs(cross_diff)
                        if cross_abs >= 5 and self.slide_cooldown == 0:
                            self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                            self.press_moved = 1
                            self.last_slide_pos = pos
                            scaled = (cross_abs + 1) // 2
                            if scaled > 5: scaled = 5
                            if scaled < 1: scaled = 1
                            self.slide_V = scaled
                            if cross_diff > 0:
                                self.slide_T = 0x00  # fine_pos增大=物理下滑
                                op = Op.SLIDE
                            else:
                                self.slide_T = 0x01  # fine_pos减小=物理上滑
                                op = Op.SLIDE

                    self.state = ST_DEBOUNCE
                    self.debounce_pos = pos
                    self.debounce_cnt = 1
                    self.start_pos = pos
                    self.last_pos = pos
                    self.max_pos = pos
                    self.min_pos = pos
                    # press_moved 不在此清零：保留到 ST_RELEASE 双击窗口结束后再清
                    self.timer = 0
            elif self.long_locked:
                self.lock_timer += 1
                if self.lock_timer >= LONG_LOCK_TIMEOUT:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN

        # ST_DEBOUNCE
        elif self.state == ST_DEBOUNCE:
            if kv:
                pos = key_to_pos_fine(kv)
                if pos:
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                        if self.debounce_cnt >= 2:
                            self.state = ST_PRESS
                            self.start_pos = pos
                            self.last_pos = pos
                            self.max_pos = pos
                            self.min_pos = pos
                            self.last_slide_step = 0
                            self.last_slide_pos = pos  # 锚点初始化为起始位置
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1
                        self.start_pos = pos
                        self.last_pos = pos
                        self.max_pos = pos
                        self.min_pos = pos
            else:
                self.state = ST_IDLE

        # ST_PRESS
        elif self.state == ST_PRESS:
            # 位置追踪
            if kv:
                pos = key_to_pos_fine(kv)
                if pos:
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                        if self.debounce_cnt >= 2:
                            self.last_pos = pos
                            if pos > self.max_pos: self.max_pos = pos
                            if pos < self.min_pos: self.min_pos = pos
                            if pos != self.start_pos: self.press_moved = 1
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1
                        if pos != self.start_pos: self.press_moved = 1

            # 滑动冷却计数器
            if self.slide_cooldown > 0:
                self.slide_cooldown -= 1

            # 滑动检测：相对于上次锚点的增量触发（与固件一致）
            # 去抖阈值=2（20ms），快速滑动时也能触发
            # timer < 300ms 时才检测，防止长按期间噪声触发 SLIDE
            if self.debounce_cnt >= 2 and self.timer < 550:
                diff = self.last_pos - self.last_slide_pos
                abs_diff = abs(diff)

                if abs_diff >= MIN_SLIDE_DISPLACEMENT and self.slide_cooldown == 0:
                    self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                    self.last_slide_pos = self.last_pos  # 更新锚点
                    self.timer = 0  # 重置timer，防止连续滑动时超550ms守卫
                    self.press_moved = 1  # SLIDE触发即标记有位移，阻止后续DCLICK
                    self.prev_had_slide = 1  # 标记本次交互有SLIDE，阻止cross-slide
                    # 缩放半步差值到 1-5 范围：(abs_diff+1)/2, clamp [1,5]
                    scaled = (abs_diff + 1) // 2
                    if scaled > 5: scaled = 5
                    if scaled < 1: scaled = 1
                    self.slide_V = scaled
                    if diff > 0:
                        self.slide_T = 0x00  # fine_pos增大=物理下滑
                        self.last_slide_direction = 0x00
                        op = Op.SLIDE
                    elif diff < 0:
                        self.slide_T = 0x01  # fine_pos减小=物理上滑
                        self.last_slide_direction = 0x01
                        op = Op.SLIDE

            # 长按检测
            if self.timer >= LONG_PRESS_MS and kv:
                disp = self.max_pos - self.min_pos
                if disp < 2:
                    op = Op.LONG
                    self.state = ST_LOCK
                    self.long_locked = 1
                    self.lock_timer = 0
                    self.press_cnt += 1
                    return op

            # 松手检测
            if kv == 0:
                self.release_cnt += 1
                if self.release_cnt >= RELEASE_CONFIRM:
                    self.state = ST_RELEASE
                    self.press_cnt += 1
                    self.timer = 0
                    self.release_cnt = 0
                    self.last_slide_step = 0
                    self.last_release_pos = self.last_pos  # 记录松手位置
                    self.release_timer = 0                  # 重置松手计时
                    self.last_slide_pos = 0   # 复位滑动锚点
                    self.slide_cooldown = 0
            else:
                self.release_cnt = 0

        # ST_RELEASE
        elif self.state == ST_RELEASE:
            self.release_timer += TICK_MS

            if kv:
                pos2 = key_to_pos_fine(kv)
                if pos2:
                    # 跨按压SLIDE检测：松手位置 → 新按压位置
                    # 上次交互有SLIDE时跳过，防止连续下滑误触发cross-slide
                    if self.last_release_pos != 0 and self.release_timer <= 300 and not self.prev_had_slide:
                        cross_diff = pos2 - self.last_release_pos
                        cross_abs = abs(cross_diff)
                        if cross_abs >= 5 and self.slide_cooldown == 0:
                            self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                            self.press_moved = 1
                            self.last_slide_pos = pos2
                            scaled = (cross_abs + 1) // 2
                            if scaled > 5: scaled = 5
                            if scaled < 1: scaled = 1
                            self.slide_V = scaled
                            if cross_diff > 0:
                                self.slide_T = 0x00  # fine_pos增大=物理下滑
                                op = Op.SLIDE
                            else:
                                self.slide_T = 0x01  # fine_pos减小=物理上滑
                                op = Op.SLIDE
                            self.state = ST_DEBOUNCE
                            self.debounce_pos = pos2
                            self.debounce_cnt = 1
                            self.start_pos = pos2
                            self.last_pos = pos2
                            self.max_pos = pos2
                            self.min_pos = pos2
                            self.timer = 0
                            return op
                    diff = pos2 - self.start_pos
                    adiff = abs(diff)
                    if adiff <= 4 and not self.press_moved:
                        op = Op.DCLICK
                        self.state = ST_IDLE
                        self.dclick_pending_release = 1
                        self.press_moved = 0  # 双击已触发，清零
                        self.press_cnt += 1
                        return op
            if self.timer >= DCLICK_WAIT_MS:
                self.state = ST_IDLE
                self.press_cnt = 0
                self.press_moved = 0  # 双击窗口过期，清零
                self.prev_had_slide = 0  # 完全闲置后才重置

        # ST_LOCK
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
    for ticks, kv in tc.steps:
        for _ in range(ticks):
            op = fsm.process(kv)
            if op != Op.NONE:
                result.append(op)
    ok = result == tc.expect
    status = "PASS" if ok else "FAIL"
    out.write(f"\n{'='*60}\n")
    out.write(f"[{status}] {tc.name}\n")
    out.write(f"  {tc.desc}\n")
    out.write(f"  expect: {[e.name for e in tc.expect]}\n")
    out.write(f"  actual: {[e.name for e in result]}\n")
    if not ok:
        out.write(f"  fsm: state={fsm.state} start={fsm.start_pos} last={fsm.last_pos} step={fsm.last_slide_step}\n")
    out.flush()
    return ok


def make_tests():
    """生成测试用例"""
    tests = []

    # --- 长按 ---
    tests.append(TC("T01-长按600ms", "单键按压61ticks触发长按",
        [(61, pos_to_key(3))], [Op.LONG]))

    tests.append(TC("T02-长按先双键再稳定", "前5tick双键，后56tick单键。双键→单键仅1半步，不触发SLIDE",
        [(5, pos_to_dual_key(3,4)), (56, pos_to_key(3))], [Op.LONG]))

    # --- 双击 ---
    tests.append(TC("T03-标准双击", "第一次按8tick→松10tick(RELEASE_CONFIRM)→等5tick→再按8tick",
        [(8, pos_to_key(3)), (10, 0), (5, 0), (8, pos_to_key(3)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("T04-双击偏差1个键", "pos3→pos4偏差±1键仍判双击",
        [(8, pos_to_key(3)), (3, 0), (12, 0), (8, pos_to_key(4)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("T05-双击偏差2个键", "pos3→pos5偏差±2键仍判双击",
        [(8, pos_to_key(3)), (3, 0), (12, 0), (8, pos_to_key(5)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    tests.append(TC("T06-双击偏差3个键→触发跨按压SLIDE", "pos3→pos6偏差6半步(≥5)，触发跨按压SLIDE",
        [(8, pos_to_key(3)), (3, 0), (12, 0), (8, pos_to_key(6)), (3, 0), (40, 0)],
        [Op.SLIDE]))  # 跨按压SLIDE（diff=6 ≥ 5）

    # --- 实时滑动 ---
    tests.append(TC("T07-实时上滑2格", "pos3→pos4(10tick)→pos5(10tick)，每步发一次SLIDE",
        [(10, pos_to_key(3)),  # 进入DEBOUNCE→PRESS
         (15, pos_to_key(4)),  # 移动1步 → SLIDE V=1
         (15, pos_to_key(5)),  # 再移1步 → SLIDE V=1
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))  # 两次增量滑动

    tests.append(TC("T08-实时下滑1格", "pos5→pos4下滑1步",
        [(10, pos_to_key(5)),
         (15, pos_to_key(4)),  # 下滑1步 → SLIDE V=1
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    tests.append(TC("T09-滑动经过双键中点并到pos4", "pos3→双键中点(delta=1不触发)→pos4(delta=2触发，增量V=1)",
        [(10, pos_to_key(3)),
         (10, pos_to_dual_key(3,4)),  # 双键中点 → delta=1, 更新last_slide_step=1但不触发
         (10, pos_to_key(4)),         # pos4 → delta=2, diff=1, SLIDE V=1
         (3, 0), (30, 0)],
        [Op.SLIDE]))  # 到达pos4时触发一次，V=1

    tests.append(TC("T10-大跨度快速滑动", "pos2→pos6掠过中间，diff=4半步→缩放V=2",
        [(10, pos_to_key(2)),
         (10, pos_to_key(6)),  # 跳4半步 → SLIDE V=2 (缩放后)
         (3, 0), (30, 0)],
        [Op.SLIDE]))

    # --- 长按后冷却 ---
    tests.append(TC("T11-长按后冷却期忽略触摸", "长按→松手→冷却期内按被忽略",
        [(61, pos_to_key(3)), (8, 0), (2, pos_to_key(4)), (10, 0)],
        [Op.LONG]))

    # --- 原地抖动 → 位移<2不触发SLIDE ---
    tests.append(TC("T12-原地抖动不触发SLIDE", "pos3↔双键中点抖动，位移1半步<阈值2，不触发SLIDE",
        [(10, pos_to_key(3)), (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)), (5, pos_to_dual_key(3,4)),
         (3, 0), (30, 0)],
        []))  # 位移不足，被过滤

    # --- 快速双击 + 滑动混合 ---
    # 滑动触发意味着 press_moved=1，不再允许双击（有位移的操作不是双击）
    tests.append(TC("T13-滑动后不再触发双击", "滑动完成→松手→220ms内再按，因press_moved=1不触发DCLICK",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),   # SLIDE, press_moved=1
         (3, 0),                # 松手
         (8, 0),                # RELEASE中
         (8, pos_to_key(3)),    # 220ms内再按，但press_moved=1阻止DCLICK
         (3, 0), (25, 0)],
        [Op.SLIDE]))

    # --- 快速短滑误触双击修复 ---
    # pos3(fine=6) → 双键中点(fine=7)：仅1半步位移，不触发SLIDE，但press_moved=1阻止DCLICK
    tests.append(TC("T13b-快速短滑不误触双击", "快速短滑(仅1半步，不触发SLIDE)→松手→再按，press_moved=1阻止DCLICK",
        [(5, pos_to_key(3)),     # 短按pos3，进入PRESS
         (5, pos_to_dual_key(3,4)),  # 快速移到双键中点(1半步)，press_moved=1，但delta=1<2不触发SLIDE
         (3, 0),                 # 松手
         (8, 0),                 # RELEASE中
         (8, pos_to_key(3)),     # 220ms内再按pos3
         (3, 0), (25, 0)],
        []))  # press_moved=1阻止DCLICK，无SLIDE（位移不足）

    # --- 边界测试：599ms不触发长按 ---
    tests.append(TC("T14-599ms不触发长按", "差1ms不到阈值",
        [(59, pos_to_key(3)), (3, 0), (25, 0)], []))

    # --- 长按锁超时后可操作 ---
    tests.append(TC("T15-长按锁超时后恢复", "长按→超时→冷却→新滑动",
        [(61, pos_to_key(3)),
         (100, pos_to_key(3)),   # 保持按，直到超时解锁
         (15, 0),                # 冷却
         (10, pos_to_key(3)),
         (15, pos_to_key(4)),
         (3, 0), (25, 0)],
        [Op.LONG, Op.SLIDE]))

    # --- 初始双键按下去抖 ---
    tests.append(TC("T16-初始双键按压去抖并滑动", "双键中点(fine=7)按稳后→pos3(fine=6, delta=-1不触发)→pos2(fine=4, delta=-3触发)",
        [(5, pos_to_dual_key(3,4)),  # 双键 DEBOUNCE
         (15, pos_to_dual_key(3,4)), # 稳定→PRESS(start=7)
         (10, pos_to_key(3)),        # pos3(fine=6): delta=-1 < MIN_SLIDE_DISPLACEMENT
         (10, pos_to_key(2)),        # pos2(fine=4): delta=-3 ≥ MIN_SLIDE_DISPLACEMENT → SLIDE
         (3, 0), (30, 0)],
        [Op.SLIDE]))  # 只有到达pos2时触发一次

    # --- 双击偏差4 fine units = 2 keys（边界） ---
    tests.append(TC("T17-双击边界偏差2个键", "pos3→pos5偏差4 fine units 仍为双击",
        [(8, pos_to_key(3)), (3, 0), (12, 0),
         (8, pos_to_key(5)), (3, 0), (30, 0)],
        [Op.DCLICK]))

    # --- 滑动反向但回到原点 ---
    # 锚点算法：pos3→pos4(SLIDE UP, anchor=pos4)→回pos3(diff=-2, SLIDE DOWN, anchor=pos3)
    tests.append(TC("T18-滑动反向回原点触发两次SLIDE", "pos3→pos4(SLIDE UP)→回pos3(SLIDE DOWN)",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),   # SLIDE UP, anchor=pos4
         (10, pos_to_key(3)),   # diff=-2 from anchor, SLIDE DOWN, anchor=pos3
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))  # 锚点算法：两次SLIDE

    # ============================================================
    # 真实用户场景测试
    # ============================================================

    # --- 场景1：从顶部滑到底部调节亮度 ---
    tests.append(TC("S01-全行程调节亮度", "pos1→pos2→pos3→pos4→pos5→pos6 逐格下滑",
        [(10, pos_to_key(1)),
         (10, pos_to_key(2)),   # 步1
         (10, pos_to_key(3)),   # 步2
         (10, pos_to_key(4)),   # 步3
         (10, pos_to_key(5)),   # 步4
         (10, pos_to_key(6)),   # 步5 → 总共5次SLIDE
         (3, 0), (30, 0)],
        [Op.SLIDE]*5))

    # --- 场景2：快速轻触（双击切换模式）---
    tests.append(TC("S02-快速双击切换", "pos3快速连按两次，松手确认后30ms内再按",
        [(5, pos_to_key(3)),
         (10, 0), (3, 0),   # 100ms release + 30ms wait = 30ms in ST_RELEASE < 80ms
         (5, pos_to_key(3)),
         (3, 0), (25, 0)],
        [Op.DCLICK]))

    # --- 场景3：按住微抖（手指疲劳时的自然抖动） ---
    # 新逻辑：抖动位移<2被过滤，不产生SLIDE，只触发长按
    tests.append(TC("S03-按住时微抖不触发SLIDE只触发LONG", "pos3↔双键中点微抖600ms+，位移<2被过滤",
        [(10, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (8, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),
         (10, pos_to_key(3)),   # 总时长>600ms
         (3, 0), (30, 0)],
        [Op.LONG]))  # 抖动完全过滤，只触发长按

    # --- 场景4：按在两个键交界处稳定不动 ---
    tests.append(TC("S04-交界处不动触发长按", "双键中点稳定按压>600ms",
        [(5, pos_to_dual_key(3,4)),
         (62, pos_to_dual_key(3,4)),   # 稳定>600ms
         (3, 0), (30, 0)],
        [Op.LONG]))

    # --- 场景5：滑到顶部或底部越界 ---
    tests.append(TC("S05-滑动到底部极限", "pos4→pos5→pos6→底部不动",
        [(10, pos_to_key(4)),
         (10, pos_to_key(5)),   # 步1
         (10, pos_to_key(6)),   # 步2
         (20, pos_to_key(6)),   # 保持到底，不再触发SLIDE
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))

    # --- 场景6：缓慢精细调节 ---
    # 锚点算法：SLIDE后锚点更新，半步(距锚点=1)不触发，整步(距锚点=2)才触发
    tests.append(TC("S06-慢速精确调节", "pos3→双键中点(距锚点1不触发)→pos4(距锚点2触发)→双键4.5(距锚点1不触发)→pos5(距锚点2触发)",
        [(5, pos_to_key(3)),
         (20, pos_to_dual_key(3,4)),  # 距锚点pos3=1 < 2，不触发
         (20, pos_to_key(4)),         # 距锚点pos3=2，触发SLIDE，锚点=pos4
         (20, pos_to_dual_key(4,5)),  # 距锚点pos4=1 < 2，不触发
         (20, pos_to_key(5)),         # 距锚点pos4=2，触发SLIDE，锚点=pos5
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE]))  # 2次滑动（半步被过滤）

    # --- 场景7：按下后反悔松手（极短按） ---
    tests.append(TC("S07-短按松手无操作", "快速按一下（30ms）松手",
        [(3, pos_to_key(3)), (3, 0), (30, 0)], []))

    # --- 场景8：滑动后立即长按 ---
    # 用户滑到目标位置后停住不动，等长按触发
    tests.append(TC("S08-滑动到位后停住", "pos3→pos4(滑动)→保持600ms→长按",
        [(10, pos_to_key(3)),
         (15, pos_to_key(4)),   # SLIDE
         (65, pos_to_key(4)),   # 保持600ms+
         (3, 0), (30, 0)],
        [Op.SLIDE]))  # 应该只有SLIDE，没有LONG（disp=2表示移了1个键）

    # --- 场景9：手指大面积覆盖三个键 ---
    tests.append(TC("S09-三个键被忽略", "手指覆盖3个键→无效，后续单键长按正常",
        [(15, KEY_3+KEY_4+KEY_5),  # 0x01|0x08|0x10=0x19 无效组合
         (62, pos_to_key(3)),      # 正常按pos3 >600ms
         (3, 0), (30, 0)],
        [Op.LONG]))  # 噪音后正常按压应触发长按

    # --- 场景10：双击+滑动手势混合 ---
    tests.append(TC("S10-双击后松手等待再滑动", "双击→等250ms松手→等250ms再按下滑动（模拟真实操作节奏）",
        [(8, pos_to_key(3)), (3, 0), (12, 0), (8, pos_to_key(3)), (3, 0),  # 双击
         (25, 0),         # 等250ms确保前次手势完全结束
         (8, pos_to_key(3)),     # 新按压
         (15, pos_to_key(4)),    # 滑动
         (3, 0), (30, 0)],
        [Op.DCLICK, Op.SLIDE]))

    # ============================================================
    # 幽灵双击修复测试
    # ============================================================

    # --- 幽灵双击修复：双击后残余按压不产生第二次双击 ---
    tests.append(TC("F01-双击后残余按压不误触", "双击触发后残余按压→松手→快速再按，不应再触发双击",
        [(8, pos_to_key(3)), (3, 0), (10, 0), (8, pos_to_key(3)),   # 双击（第2次按下瞬间触发）
         # DCLICK fires here, residual press follows:
         (10, pos_to_key(3)),     # 残余按压（被dclick_pending_release阻塞）
         (3, 0),                  # 松手 → 清除阻塞
         (5, 0),                  # 等待双击窗口结束
         (8, pos_to_key(3)),      # 新按压（应在ST_IDLE重新开始，不是RELEASE）
         (3, 0), (30, 0)],        # 松手
        [Op.DCLICK]))  # 只有一次DCLICK，第二次不应触发

    # --- 幽灵双击修复：双击后残留→松手→等窗口过期→新按，依然正常 ---
    tests.append(TC("F02-双击后残留→等待→新按压", "验证双击残留阻塞不影响后续正常操作",
        [(8, pos_to_key(3)), (3, 0), (10, 0), (8, pos_to_key(3)),   # 双击
         (10, pos_to_key(3)),     # 残余按压（被阻塞）
         (3, 0),                  # 松手
         (5, 0),                  # 等RELEASE过期
         (8, pos_to_key(3)),      # 新按
         (15, pos_to_key(4)),     # 滑动
         (3, 0), (30, 0)],
        [Op.DCLICK, Op.SLIDE]))   # 双击+新滑动，不应有第二声DCLICK

    # --- 双击完直接松手不按 ---
    tests.append(TC("F03-双击后直接松手", "最正常的双击操作，触发后不再碰",
        [(8, pos_to_key(3)), (3, 0), (10, 0), (8, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.DCLICK]))

    # --- 快速连续滑动不触发双击（核心 bug 修复验证）---
    # 模拟用户快速滑过多个位置，debounce_cnt 始终到不了阈值，
    # 但 press_moved 应在 debounce 重置时被设置（pos != start_pos）
    tests.append(TC("T19-快速连续滑动不误触双击", "pos3→4→5→6快速滑过(每tick变一次)→松手→再按pos3",
        [(5, pos_to_key(3)),           # 进入 DEBOUNCE→PRESS (start=6)
         (1, pos_to_key(4)),           # 快速移到pos4，debounce重置，press_moved=1
         (1, pos_to_key(5)),           # 快速移到pos5
         (1, pos_to_key(6)),           # 快速移到pos6
         (3, 0),                       # 松手
         (8, 0),                       # RELEASE中
         (8, pos_to_key(3)),           # 220ms内再按pos3
         (3, 0), (25, 0)],
        []))  # press_moved=1 阻止 DCLICK，无事件

    # --- 快速往返滑动不触发双击 ---
    tests.append(TC("T20-快速往返滑动不误触双击", "pos3→4→3→4快速往返→松手→再按",
        [(5, pos_to_key(3)),           # PRESS (start=6)
         (1, pos_to_key(4)),           # 快速移到pos4，press_moved=1
         (1, pos_to_key(3)),           # 快速回到pos3
         (1, pos_to_key(4)),           # 再到pos4
         (3, 0),                       # 松手
         (8, 0),
         (8, pos_to_key(3)),           # 再按
         (3, 0), (25, 0)],
        []))  # press_moved=1，无双击

    # --- 滑动后跨按压双击误触（硬件实测场景）---
    # 用户滑动(pos3→pos5触发SLIDE)→松手→快速按pos3→再按pos2
    # 旧逻辑：第二次按压press_moved=0，adiff=|pos2-pos3|=1≤4，误触DCLICK
    # 新逻辑：press_moved跨按压保留（上一次有SLIDE），阻止DCLICK
    tests.append(TC("T21-滑动后跨按压不误触双击", "pos3→pos6(SLIDE)→release→快速按pos3→pos2，press_moved阻止DCLICK",
        [(10, pos_to_key(3)),
         (15, pos_to_key(6)),   # SLIDE UP (diff=6)
         (11, 0),               # release confirmed (110ms > 100ms)
         (8, pos_to_key(3)),    # 新按压pos3 (cross-press SLIDE diff=6)
         (3, 0),                # release
         (11, 0),               # release confirmed
         (8, pos_to_key(2)),    # 快速按pos2，在双击窗口内
         (3, 0), (25, 0)],
        [Op.SLIDE, Op.SLIDE]))  # 2次SLIDE，DCLICK被press_moved阻止

    # --- 正常双击仍然工作（无滑动时press_moved=0）---
    tests.append(TC("T22-无滑动时双击正常", "pos3按→release→快速按pos3→release，正常DCLICK",
        [(8, pos_to_key(3)),
         (3, 0), (10, 0),       # release, 等100ms
         (8, pos_to_key(3)),    # 220ms内再按
         (3, 0), (30, 0)],
        [Op.DCLICK]))

    # --- 跨按压SLIDE：快速来回滑动 ---
    # 用户在 pos3(6) 和 pos5(10) 之间快速来回，每次松手→按到新位置 = 一次SLIDE
    tests.append(TC("T23-跨按压来回滑动", "pos3→release→pos6(SLIDE diff=6)→release→pos3(SLIDE diff=6)",
        [(10, pos_to_key(3)),     # press at pos3
         (11, 0),                 # release (110ms > RELEASE_CONFIRM=100ms)
         (10, pos_to_key(6)),     # press at pos6, cross-press SLIDE (diff=6 ≥ 5)
         (11, 0),                 # release
         (10, pos_to_key(3)),     # press at pos3, cross-press SLIDE (diff=6)
         (3, 0), (25, 0)],
        [Op.SLIDE, Op.SLIDE]))

    # --- 跨按压+双击窗口内SLIDE ---
    # 松手后220ms内按到不同位置 = SLIDE（不是DCLICK）
    tests.append(TC("T24-双击窗口内跨按压SLIDE", "pos3→release→100ms内按pos6，触发SLIDE而非DCLICK",
        [(10, pos_to_key(3)),
         (11, 0),                 # release
         (5, 0),                  # 等50ms（在双击窗口内）
         (10, pos_to_key(6)),     # press pos6, cross-press SLIDE (diff=6)
         (3, 0), (25, 0)],
        [Op.SLIDE]))

    # --- SG3259M真实过渡行为：多键组合 → 0x00 → 多键组合 ---
    # 模拟手指从pos3滑到pos5，中间经过三键/四键过渡组合
    T3 = KEY_3  # 0x01
    T4 = KEY_4  # 0x08
    T5 = KEY_5  # 0x10
    T6 = KEY_6  # 0x20
    # SG3259M过渡：三键/四键映射到中间位置，与锚点差值累积后触发SLIDE
    tests.append(TC("T25-SG3259M过渡多键组合不中断SLIDE", "pos3→三键→四键→pos2，累积位移触发SLIDE",
        [(10, T3+T4),                # 双键fine=7, anchor=7
         (3, T3+T4+T5),             # 三键fine=6, diff=1 < 2, 不触发
         (3, T3+T4+T5),             # debounce_cnt=2, last_pos=6, diff=1 < 2
         (3, T4+T5+T6),             # 三键fine=4, diff=4-7=-3, |3|≥2 → SLIDE! anchor=4
         (3, T5+T6),                # 双键fine=3, diff=3-4=-1 < 2
         (3, 0), (25, 0)],
        [Op.SLIDE]))  # 位移累积到阈值时触发1次SLIDE

    return tests


def main():
    tests = make_tests()
    # 使用UTF-8输出避免Windows GBK编码问题
    import io
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
    p = sum(1 for t in tests if run(t, sys.stdout))
    f = len(tests) - p
    print(f"\n{'='*60}")
    print(f"总计: {len(tests)}  通过: {p}  失败: {f}")
    if f:
        print("有测试用例失败!")
        sys.exit(1)
    print("全部通过!")
    sys.exit(0)


if __name__ == "__main__":
    main()
