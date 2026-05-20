#!/usr/bin/env python3
"""
触摸滑条客户体验测试 V1.0
模拟真实用户的各种使用场景，评估方案B（半步精度+冷却防抖）的体验

测试维度：
  1. 日常使用场景（亮度调节、模式切换）
  2. 特殊用户群体（老人/儿童/手抖）
  3. 极端环境（颠簸/振动/误触）
  4. 连续操作压力测试
  5. 边界条件验证

用法: python customer_experience_test.py
"""

import sys, time
from enum import IntEnum
from dataclasses import dataclass
from typing import List, Tuple


class Op(IntEnum):
    NONE = 0; CLICK = 1; DCLICK = 2; LONG = 3; SLIDE = 4


KEY_1=0x04; KEY_2=0x02; KEY_3=0x01; KEY_4=0x08; KEY_5=0x10; KEY_6=0x20

TICK_MS=10; LONG_PRESS_MS=600; DCLICK_WAIT_MS=220
RELEASE_CONFIRM=3; LONG_LOCK_TIMEOUT=100; UNLOCK_COOLDOWN=10
SLIDE_DEBOUNCE_TICKS=3

ST_IDLE=0; ST_DEBOUNCE=1; ST_PRESS=2; ST_RELEASE=3; ST_LOCK=4

POS_TO_KEY = {1:KEY_6, 2:KEY_5, 3:KEY_4, 4:KEY_3, 5:KEY_2, 6:KEY_1}


def key_to_pos_fine(key):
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


def pos_to_key(phys_pos):
    return POS_TO_KEY.get(phys_pos, 0)


def pos_to_dual_key(p1, p2):
    assert abs(p2-p1) == 1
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
    slide_cooldown: int = 0
    debounce_pos: int = 0
    debounce_cnt: int = 0
    release_cnt: int = 0
    long_locked: int = 0
    lock_timer: int = 0
    cooldown: int = 0
    dclick_pending_release: int = 0

    def process(self, kv):
        op = Op.NONE
        self.timer += TICK_MS

        if self.state == ST_IDLE:
            if self.cooldown > 0:
                self.cooldown -= 1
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
                    self.state = ST_DEBOUNCE
                    self.debounce_pos = pos
                    self.debounce_cnt = 1
                    self.start_pos = pos
                    self.last_pos = pos
                    self.max_pos = pos
                    self.min_pos = pos
                    self.timer = 0
            elif self.long_locked:
                self.lock_timer += 1
                if self.lock_timer >= LONG_LOCK_TIMEOUT:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN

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
            if kv:
                pos = key_to_pos_fine(kv)
                if pos:
                    if pos == self.debounce_pos:
                        self.debounce_cnt += 1
                        if self.debounce_cnt >= 2:
                            self.last_pos = pos
                            if pos > self.max_pos: self.max_pos = pos
                            if pos < self.min_pos: self.min_pos = pos
                    else:
                        self.debounce_pos = pos
                        self.debounce_cnt = 1

            if self.slide_cooldown > 0:
                self.slide_cooldown -= 1

            dh = self.last_pos - self.start_pos
            ds = dh
            ds = max(-10, min(10, ds))
            if ds != self.last_slide_step and self.slide_cooldown == 0:
                diff = ds - self.last_slide_step
                self.last_slide_step = ds
                self.slide_cooldown = SLIDE_DEBOUNCE_TICKS
                if diff > 0:
                    self.slide_T = 0x01
                    self.slide_V = diff
                    op = Op.SLIDE
                elif diff < 0:
                    self.slide_T = 0x00
                    self.slide_V = -diff
                    op = Op.SLIDE

            if self.timer >= LONG_PRESS_MS and kv:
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
                    self.last_slide_step = 0
                    self.slide_cooldown = 0
            else:
                self.release_cnt = 0

        elif self.state == ST_RELEASE:
            if kv:
                pos2 = key_to_pos_fine(kv)
                if pos2:
                    diff = pos2 - self.start_pos
                    adiff = abs(diff)
                    if adiff <= 4:
                        op = Op.DCLICK
                        self.state = ST_IDLE
                        self.dclick_pending_release = 1
                        self.press_cnt += 1
                        return op
            if self.timer >= DCLICK_WAIT_MS:
                self.state = ST_IDLE
                self.press_cnt = 0

        elif self.state == ST_LOCK:
            if kv == 0:
                self.long_locked = 0
                self.lock_timer = 0
                self.cooldown = UNLOCK_COOLDOWN
                self.state = ST_IDLE
            else:
                self.lock_timer += 1
                if self.lock_timer >= LONG_LOCK_TIMEOUT:
                    self.long_locked = 0
                    self.lock_timer = 0
                    self.cooldown = UNLOCK_COOLDOWN
                    self.state = ST_IDLE
        else:
            self.state = ST_IDLE

        return op


@dataclass
class TestScenario:
    id: str
    name: str
    user_type: str          # 用户类型
    scenario: str           # 场景描述
    steps: List[Tuple[int, int]]
    expect_ops: List[Op]     # 期望的操作序列
    expect_slide_count: int # 期望的SLIDE次数
    experience_score: int   # 期望的体验评分(1-5)


def run_scenario(scenario: TestScenario):
    """执行单个场景并返回结果"""
    fsm = TouchFSM()
    result_ops = []
    
    for ticks, kv in scenario.steps:
        for _ in range(ticks):
            op = fsm.process(kv)
            if op != Op.NONE:
                result_ops.append(op)
    
    # 统计实际结果
    actual_slide_count = sum(1 for op in result_ops if op == Op.SLIDE)
    ops_match = result_ops == scenario.expect_ops
    
    return {
        'ops_match': ops_match,
        'actual_ops': result_ops,
        'actual_slide_count': actual_slide_count,
        'fsm_state': fsm.state,
        'fsm_start': fsm.start_pos,
        'fsm_last': fsm.last_pos,
        'fsm_step': fsm.last_slide_step
    }


def generate_scenarios():
    """生成完整的客户体验测试场景"""
    scenarios = []
    
    # ================================================================
    # 场景组A：日常使用（普通用户）
    # ================================================================
    
    scenarios.append(TestScenario(
        "A01", "调亮一点", "普通用户",
        "开车时想调亮氛围灯，从pos3向下滑到pos4（微调1格）",
        [(8, pos_to_key(3)),
         (15, pos_to_key(4)),   # 滑动1格
         (3, 0), (30, 0)],
        [Op.SLIDE], 1, 5  # 完美体验
    ))
    
    scenarios.append(TestScenario(
        "A02", "大幅调暗", "普通用户",
        "觉得太亮了，从顶部pos1一路滑到底部pos6（全行程）",
        [(10, pos_to_key(1)),
         (12, pos_to_key(2)),   # 步1
         (12, pos_to_key(3)),   # 步2
         (12, pos_to_key(4)),   # 步3
         (12, pos_to_key(5)),   # 步4
         (12, pos_to_key(6)),   # 步5
         (3, 0), (30, 0)],
        [Op.SLIDE]*5, 5, 5  # 流畅体验
    ))
    
    scenarios.append(TestScenario(
        "A03", "切换颜色模式", "普通用户",
        "双击切换到下一个颜色主题（运动→浪漫）",
        [(6, pos_to_key(3)),
         (3, 0), (8, 0),
         (6, pos_to_key(3)),
         (3, 0), (25, 0)],
        [Op.DCLICK], 0, 5  # 精准响应
    ))
    
    scenarios.append(TestScenario(
        "A04", "长按进入设置", "普通用户",
        "长按打开/关闭某个功能",
        [(62, pos_to_key(3)),
         (3, 0), (30, 0)],
        [Op.LONG], 0, 5  # 准确触发
    ))
    
    scenarios.append(TestScenario(
        "A05", "后悔不想调了", "普通用户",
        "刚碰到滑条又立刻松手（<100ms短按）",
        [(3, pos_to_key(3)),
         (3, 0), (30, 0)],
        [], 0, 5  # 无反应，正确
    ))
    
    # ================================================================
    # 场景组B：精细操作用户（追求精准控制）
    # ================================================================
    
    scenarios.append(TestScenario(
        "B01", "微调亮度±5%", "精细用户",
        "只想微调一点点，手指移动半个键位距离",
        [(8, pos_to_key(3)),
         (20, pos_to_dual_key(3,4)),  # 移动到中点（半步）
         (3, 0), (30, 0)],
        [Op.SLIDE], 1, 5  # 半步精度生效！
    ))
    
    scenarios.append(TestScenario(
        "B02", "缓慢精确调节", "精细用户",
        "非常缓慢地逐级调节，每步停留200ms确认位置",
        [(6, pos_to_key(3)),
         (20, pos_to_dual_key(3,4)),  # 半步1
         (20, pos_to_key(4)),         # 半步2 → 整步1
         (20, pos_to_dual_key(4,5)),  # 半步3
         (20, pos_to_key(5)),         # 半步4 → 整步2
         (3, 0), (30, 0)],
        [Op.SLIDE]*4, 4, 5  # 4次半步都捕获！
    ))
    
    scenarios.append(TestScenario(
        "B03", "滑动后反悔回退", "精细用户",
        "滑过头了，往回退一格",
        [(8, pos_to_key(3)),
         (15, pos_to_key(4)),   # 下滑1格
         (12, pos_to_key(3)),   # 回退1格
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE], 2, 5  # 双向都响应
    ))
    
    # ================================================================
    # 场景组C：特殊用户（老人/手抖/帕金森）
    # ================================================================
    
    scenarios.append(TestScenario(
        "C01", "手抖用户-轻微抖动", "手抖用户",
        "按压时手指自然抖动（±半格范围），但意图是长按",
        [(10, pos_to_key(3)),
         (5, pos_to_dual_key(3,4)),  # 抖到右边
         (8, pos_to_key(3)),          # 抖回来
         (5, pos_to_dual_key(3,4)),   # 又抖过去
         (8, pos_to_key(3)),          # 抖回来
         (10, pos_to_dual_key(3,4)),  # 还在抖
         (8, pos_to_key(3)),          # 总时长>600ms
         (10, pos_to_key(3)),         # 稳定住
         (3, 0), (30, 0)],
        [Op.SLIDE]*4 + [Op.LONG], 5, 3  # 会产生多余SLIDE，体验一般
    ))
    
    scenarios.append(TestScenario(
        "C02", "手抖用户-严重抖动", "手抖用户",
        "帕金森级别的大幅抖动（±1-2格）",
        [(10, pos_to_key(3)),
         (8, pos_to_key(5)),    # 大幅抖到右边2格
         (8, pos_to_key(2)),    # 抖到左边1格
         (8, pos_to_key(4)),    # 又到右边
         (8, pos_to_key(3)),    # 回来
         (50, pos_to_key(3)),   # 勉强稳住>500ms
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE], 3, 2  # 体验较差，多次误触发
    ))
    
    scenarios.append(TestScenario(
        "C03", "老人-动作迟缓", "老年用户",
        "反应慢，按键时间长，移动缓慢",
        [(15, pos_to_key(3)),      # 按压慢
         (40, pos_to_key(4)),       # 移动很慢
         (40, pos_to_key(5)),       # 继续慢移
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE], 2, 4  # 正常工作
    ))
    
    scenarios.append(TestScenario(
        "C04", "儿童-乱按乱滑", "儿童用户",
        "小孩子乱摸，快速来回滑动",
        [(5, pos_to_key(3)),
         (8, pos_to_key(5)),    # 快速右滑
         (6, pos_to_key(2)),    # 快速左滑
         (8, pos_to_key(6)),    # 再右滑
         (5, pos_to_key(1)),    # 极速左滑
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE, Op.SLIDE], 4, 3  # 有冷却保护，不会太疯狂
    ))
    
    # ================================================================
    # 场景组D：极端环境（车机特殊场景）
    # ================================================================
    
    scenarios.append(TestScenario(
        "D01", "颠簸路面-轻微震动", "车载环境",
        "车在减速带上行驶时操作滑条（叠加周期性抖动）",
        [(10, pos_to_key(3)),
         (8, pos_to_key(3)),    # 震动1: 位置不变
         (7, pos_to_dual_key(3,4)),  # 震动2: 偏移半格
         (9, pos_to_key(3)),    # 震动3: 回来
         (15, pos_to_key(4)),   # 用户主动滑动
         (8, pos_to_key(4)),    # 震动4
         (6, pos_to_dual_key(4,5)),  # 震动5
         (10, pos_to_key(4)),   # 用户保持
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE], 2, 4  # 冷却机制过滤部分震动
    ))
    
    scenarios.append(TestScenario(
        "D02", "急刹车时的意外触碰", "车载环境",
        "急刹车导致身体前倾，手掌意外压到滑条然后松开",
        [(5, pos_to_key(3)),    # 意外碰到
         (3, 0),               # 迅速离开
         (30, 0)],              # 等待
        [], 0, 5  # 短按不触发，安全！
    ))
    
    scenarios.append(TestScenario(
        "D03", "转弯时身体倾斜", "车载环境",
        "转弯时身体倾斜压到滑条并滑动一段",
        [(8, pos_to_key(3)),
         (20, pos_to_key(4)),   # 身体倾斜导致滑动
         (20, pos_to_key(5)),   # 继续滑动
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE], 2, 3  # 会产生调节，可能不是本意
    ))
    
    scenarios.append(TestScenario(
        "D04", "空调出风口直吹", "车载环境",
        "手指被风吹得微微颤动（高频小幅抖动）",
        [(10, pos_to_key(3)),
         (3, pos_to_dual_key(3,4)),  # 风吹偏移
         (4, pos_to_key(3)),          # 弹回
         (3, pos_to_dual_key(3,4)),   # 又偏
         (4, pos_to_key(3)),          # 回
         (3, pos_to_dual_key(3,4)),   # 偏
         (4, pos_to_key(3)),          # 回
         (50, pos_to_key(3)),         # 保持稳定
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE], 3, 3  # 高频抖动被冷却压制
    ))
    
    # ================================================================
    # 场景组E：连续操作压力测试
    # ================================================================
    
    scenarios.append(TestScenario(
        "E01", "连续快速切换模式", "重度用户",
        "连续双击5次快速浏览所有颜色主题",
        [(6, pos_to_key(3)), (3, 0), (8, 0), (6, pos_to_key(3)), (3, 0), (15, 0),
         (6, pos_to_key(3)), (3, 0), (8, 0), (6, pos_to_key(3)), (3, 0), (15, 0),
         (6, pos_to_key(3)), (3, 0), (8, 0), (6, pos_to_key(3)), (3, 0), (15, 0),
         (6, pos_to_key(3)), (3, 0), (8, 0), (6, pos_to_key(3)), (3, 0), (25, 0)],
        [Op.DCLICK]*5, 0, 5  # 5次都成功
    ))
    
    scenarios.append(TestScenario(
        "E02", "滑动+双击混合操作", "熟练用户",
        "先滑动调亮度，再双击换颜色，再滑动，再长按",
        [(8, pos_to_key(3)),
         (15, pos_to_key(4)),    # 滑动
         (3, 0), (8, 0),
         (6, pos_to_key(3)), (3, 0), (10, 0), (6, pos_to_key(3)), (3, 0), (15, 0),  # 双击
         (8, pos_to_key(4)),
         (15, pos_to_key(5)),    # 再次滑动
         (65, pos_to_key(5)),    # 长按
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.DCLICK, Op.SLIDE, Op.LONG], 3, 5  # 全部正确
    ))
    
    scenarios.append(TestScenario(
        "E03", "反复微调找最佳亮度", "完美主义者",
        "来回滑动微调，寻找完美的亮度值",
        [(8, pos_to_key(3)),
         (15, pos_to_key(4)),   # +1
         (12, pos_to_dual_key(3,4)),  # -0.5
         (12, pos_to_key(3)),    # -0.5 (回到原位)
         (15, pos_to_key(4)),    # +1
         (15, pos_to_dual_key(4,5)),  # +0.5
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE, Op.SLIDE, Op.SLIDE], 5, 4  # 5次微调都响应
    ))
    
    # ================================================================
    # 场景组F：边界和异常情况
    # ================================================================
    
    scenarios.append(TestScenario(
        "F01", "刚好600ms临界点", "边界测试",
        "按压时间恰好等于长按阈值",
        [(60, pos_to_key(3)),  # 刚好600ms
         (3, 0), (30, 0)],
        [Op.LONG], 0, 5  # 应该触发
    ))
    
    scenarios.append(TestScenario(
        "F02", "599ms差1ms", "边界测试",
        "按压时间差1ms不到阈值",
        [(59, pos_to_key(3)),
         (3, 0), (30, 0)],
        [], 0, 5  # 不应触发
    ))
    
    scenarios.append(TestScenario(
        "F03", "双击间隔219ms", "边界测试",
        "两次点击间隔刚好在双击窗口边缘",
        [(8, pos_to_key(3)), (3, 0), (21, 0),  # 210ms
         (8, pos_to_key(3)), (3, 0), (25, 0)],
        [Op.DCLICK], 0, 5  # 应该判为双击
    ))
    
    scenarios.append(TestScenario(
        "F04", "双击间隔221ms", "边界测试",
        "两次点击间隔超出双击窗口1ms",
        [(8, pos_to_key(3)), (3, 0), (22, 0),  # 220ms
         (8, pos_to_key(3)), (3, 0), (25, 0)],
        [], 0, 4  # 不应该判为双击（边界情况）
    ))
    
    scenarios.append(TestScenario(
        "F05", "同时按下两个非相邻键", "异常输入",
        "手指同时按在pos1和pos3上（中间跳过pos2）",
        [(15, pos_to_key(1) | pos_to_key(3)),  # 无效组合
         (62, pos_to_key(3)),                  # 后续正常按压
         (3, 0), (30, 0)],
        [Op.LONG], 0, 5  # 忽略无效输入，后续正常
    ))
    
    scenarios.append(TestScenario(
        "F06", "滑动到极限再继续施压", "边界测试",
        "已经滑到底部(pos6)，继续用力往下压",
        [(10, pos_to_key(3)),
         (12, pos_to_key(4)),
         (12, pos_to_key(5)),
         (12, pos_to_key(6)),     # 到底部
         (50, pos_to_key(6)),     # 继续施压
         (3, 0), (30, 0)],
        [Op.SLIDE, Op.SLIDE, Op.SLIDE], 3, 5  # 到底后不再触发
    ))
    
    return scenarios


def evaluate_experience(scenario: TestScenario, result: dict) -> dict:
    """
    评估单个场景的用户体验
    
    返回：
    - score: 1-5分
    - issues: 问题列表
    - highlights: 亮点列表
    """
    score = scenario.experience_score
    issues = []
    highlights = []
    
    # 检查操作是否匹配
    if not result['ops_match']:
        score = min(score, 2)
        issues.append("操作序列不符合预期")
    
    # 检查SLIDE次数是否合理
    if result['actual_slide_count'] > scenario.expect_slide_count * 2:
        score = min(score, 2)
        issues.append(f"过度敏感:预期{scenario.expect_slide_count}次滑动,实际{result['actual_slide_count']}次")
    elif result['actual_slide_count'] == 0 and scenario.expect_slide_count > 0:
        score = min(score, 2)
        issues.append("无响应:预期有滑动但未检测到")
    
    # 根据用户类型调整评价标准
    if "手抖" in scenario.user_type:
        if result['actual_slide_count'] <= 2:
            highlights.append("冷却机制有效抑制抖动")
        elif result['actual_slide_count'] > 5:
            score = min(score, 3)
            issues.append("抖动过滤不够，可能影响体验")
    
    if "儿童" in scenario.user_type:
        if result['actual_slide_count'] < 6:
            highlights.append("防止儿童乱操作效果良好")
    
    if "精细" in scenario.user_type or "完美主义" in scenario.scenario:
        if result['actual_slide_count'] >= scenario.expect_slide_count:
            highlights.append("半步精度满足精细控制需求")
        else:
            score = min(score, 3)
            issues.append("精度不足，无法满足精细操作")
    
    if "车载" in scenario.user_type:
        if len(result['actual_ops']) <= 3:
            highlights.append("抗干扰能力强")
        elif len(result['actual_ops']) > 5:
            score = min(score, 3)
            issues.append("环境干扰导致误操作")
    
    return {
        'score': max(1, min(5, score)),
        'issues': issues,
        'highlights': highlights
    }


def print_report(scenarios: List[TestScenario], results: List[dict]):
    """打印详细的体验报告"""
    
    print("\n" + "="*80)
    print("📊 触摸滑条客户体验测试报告")
    print("="*80)
    print(f"\n{'ID':<6} {'场景名称':<22} {'用户类型':<10} {'匹配':<6} {'滑动次数':<12} {'评分':<6}")
    print("-"*80)
    
    total_score = 0
    total_scenarios = len(scenarios)
    pass_count = 0
    
    for scenario, result in zip(scenarios, results):
        eval_result = evaluate_experience(scenario, result)
        total_score += eval_result['score']
        
        match_str = "✅" if result['ops_match'] else "❌"
        if result['ops_match']:
            pass_count += 1
        
        slide_info = f"{result['actual_slide_count']}次 (预期{scenario.expect_slide_count})"
        
        score_stars = "⭐" * eval_result['score']
        
        print(f"{scenario.id:<6} {scenario.name:<22} {scenario.user_type:<10} {match_str:<6} {slide_info:<12} {eval_result['score']}/5 {score_stars}")
        
        if eval_result['issues']:
            print(f"       ⚠️  问题: {'; '.join(eval_result['issues'])}")
        if eval_result['highlights']:
            print(f"       ✨ 亮点: {'; '.join(eval_result['highlights'])}")
    
    avg_score = total_score / total_scenarios if total_scenarios > 0 else 0
    pass_rate = pass_count / total_scenarios * 100 if total_scenarios > 0 else 0
    
    print("\n" + "="*80)
    print("📈 统计汇总")
    print("="*80)
    print(f"总场景数: {total_scenarios}")
    print(f"通过率:   {pass_rate:.1f}% ({pass_count}/{total_scenarios})")
    print(f"平均评分: {avg_score:.2f}/5.00")
    
    # 按用户类型分组统计
    user_types = {}
    for scenario, result in zip(scenarios, results):
        ut = scenario.user_type
        if ut not in user_types:
            user_types[ut] = {'count': 0, 'score': 0}
        user_types[ut]['count'] += 1
        er = evaluate_experience(scenario, result)
        user_types[ut]['score'] += er['score']
    
    print("\n👥 各用户类型体验评分:")
    print("-"*60)
    for ut, data in sorted(user_types.items()):
        avg = data['score'] / data['count']
        bar = "█" * int(avg) + "░" * (5 - int(avg))
        print(f"  {ut:<12}: {avg:.2f}/5 [{bar}] ({data['count']}个场景)")
    
    # 总体评级
    print("\n" + "="*80)
    print("🎯 总体评级")
    print("="*80)
    if avg_score >= 4.5:
        grade = "A+ (卓越)"
        comment = "用户体验极佳，产品可立即发布！"
    elif avg_score >= 4.0:
        grade = "A  (优秀)"
        comment = "体验优秀，建议进行小范围用户测试。"
    elif avg_score >= 3.5:
        grade = "B+ (良好)"
        comment = "整体良好，少数场景需优化。"
    elif avg_score >= 3.0:
        grade = "B  (合格)"
        comment = "基本可用，建议优化后再发布。"
    else:
        grade = "C  (需改进)"
        comment = "存在明显问题，需要重点优化。"
    
    print(f"等级: {grade}")
    print(f"评语: {comment}")


def main():
    import io
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8')
    
    print("🚀 开始执行客户体验测试...")
    print(f"   测试时间: {time.strftime('%Y-%m-%d %H:%M:%S')}")
    print(f"   方案版本: 方案B (半步精度 + 冷却防抖)")
    print()
    
    scenarios = generate_scenarios()
    results = []
    
    for i, scenario in enumerate(scenarios, 1):
        result = run_scenario(scenario)
        results.append(result)
        
        status = "PASS" if result['ops_match'] else "FAIL"
        print(f"[{i}/{len(scenarios)}] [{status}] {scenario.id}-{scenario.name}")
    
    # 打印详细报告
    print_report(scenarios, results)
    
    # 给出优化建议
    print("\n" + "="*80)
    print("💡 优化建议")
    print("="*80)
    
    low_score_scenarios = [(s, r, evaluate_experience(s, r)) 
                          for s, r in zip(scenarios, results) 
                          if evaluate_experience(s, r)['score'] <= 3]
    
    if low_score_scenarios:
        print("\n需要关注的问题场景:")
        for scenario, result, eval_r in low_score_scenarios[:5]:  # 只显示前5个
            print(f"\n  ⚠️  {scenario.id} {scenario.name}")
            print(f"      用户: {scenario.user_type}")
            print(f"      场景: {scenario.scenario}")
            print(f"      问题: {'; '.join(eval_r['issues'])}")
            
            if "手抖" in scenario.user_type:
                print(f"      建议: 可考虑增加SLIDE_DEBOUNCE_TICKS至4-5以增强抖动过滤")
            if "过度敏感" in str(eval_r['issues']):
                print(f"      建议: 可适当降低BYD_MIC_SMOOTH_ALPHA_PCT或增加冷却时间")
    else:
        print("\n✨ 所有场景表现优秀，无需额外优化！")
    
    print("\n" + "="*80)
    print("测试完成!")
    print("="*80)


if __name__ == "__main__":
    main()
