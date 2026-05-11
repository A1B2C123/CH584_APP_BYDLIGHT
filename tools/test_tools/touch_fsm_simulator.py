#!/usr/bin/env python3
"""
触摸状态机模拟器 V3 - 仅支持: 长按 / 双击 / 滑动 (无单击)
完整复制 protocol.c Touch_Process 逻辑 (含cooldown机制)

用法: python touch_fsm_simulator.py
"""

import sys
from enum import IntEnum
from dataclasses import dataclass
from typing import List, Tuple


class Op(IntEnum):
    NONE = 0; CLICK = 1; DCLICK = 2; LONG = 3; SLIDE = 4


KEY_1=0x04; KEY_2=0x02; KEY_3=0x01; KEY_4=0x08; KEY_5=0x10; KEY_6=0x20

TICK_MS=10; LONG_PRESS_MS=600; SLIDE_MAX_PRESS_MS=480
DCLICK_WAIT_MS=220; RELEASE_CONFIRM=3
LONG_LOCK_TIMEOUT=100; UNLOCK_COOLDOWN=10


@dataclass
class TouchFSM:
    state=0; timer=0; press_cnt=0; start_pos=0; last_pos=0
    slide_T=0; slide_V=0; press_dur=0; debounce_pos=0
    debounce_cnt=0; release_cnt=0; long_locked=0
    max_pos=0; min_pos=0; lock_timer=0; cooldown=0

    def kp(self, key):
        if key==KEY_6:return 1
        if key==KEY_5:return 2
        if key==KEY_4:return 3
        if key==KEY_3:return 4
        if key==KEY_2:return 5
        if key==KEY_1:return 6
        if key==KEY_5+KEY_6:return 1
        if key==KEY_4+KEY_5:return 2
        if key==KEY_3+KEY_4:return 3
        if key==KEY_2+KEY_3:return 4
        if key==KEY_1+KEY_2:return 5
        return 0

    def kps(self, key):
        if key==KEY_6:return 1
        if key==KEY_5:return 2
        if key==KEY_4:return 3
        if key==KEY_3:return 4
        if key==KEY_2:return 5
        if key==KEY_1:return 6
        return 0

    def adj(self, key):
        return key in [KEY_1+KEY_2,KEY_2+KEY_3,KEY_3+KEY_4,KEY_4+KEY_5,KEY_5+KEY_6]

    def process(self, kv):
        op = Op.NONE
        self.timer += TICK_MS

        if self.state == 0:
            if self.cooldown > 0:
                self.cooldown -= 1

            if kv == 0:
                if self.long_locked:
                    self.long_locked=0; self.lock_timer=0; self.cooldown=UNLOCK_COOLDOWN
            elif not self.long_locked and self.cooldown == 0:
                pos=self.kp(kv)
                if pos:
                    self.state=1; self.start_pos=pos; self.last_pos=pos
                    self.max_pos=pos; self.min_pos=pos; self.debounce_pos=pos
                    self.debounce_cnt=0; self.release_cnt=0; self.timer=0
            elif self.long_locked:
                self.lock_timer+=1
                if self.lock_timer>=LONG_LOCK_TIMEOUT:
                    self.long_locked=0; self.lock_timer=0; self.cooldown=UNLOCK_COOLDOWN

        elif self.state == 1:
            if kv!=0 and not self.adj(kv):
                cp=self.kps(kv)
                if cp:
                    if cp==self.debounce_pos:
                        self.debounce_cnt+=1
                        if self.debounce_cnt>=2:
                            self.last_pos=cp
                            if cp>self.max_pos:self.max_pos=cp
                            if cp<self.min_pos:self.min_pos=cp
                    else:
                        self.debounce_pos=cp;self.debounce_cnt=1

            if self.timer>=LONG_PRESS_MS and kv!=0:
                ad=max(abs(self.max_pos-self.start_pos),abs(self.min_pos-self.start_pos))
                if ad<=1:
                    op=Op.LONG;self.state=0;self.long_locked=1;self.lock_timer=0
                    self.press_cnt+=1;return op

            if kv==0:
                self.release_cnt+=1
                if self.release_cnt>=RELEASE_CONFIRM:
                    self.state=2;self.press_dur=self.timer;self.press_cnt+=1
                    self.timer=0;self.release_cnt=0
                    if self.debounce_cnt>0 and self.debounce_pos!=self.last_pos:
                        self.last_pos=self.debounce_pos
                        if self.debounce_pos>self.max_pos:self.max_pos=self.debounce_pos
                        if self.debounce_pos<self.min_pos:self.min_pos=self.debounce_pos
            else:
                self.release_cnt=0

        elif self.state == 2:
            if kv!=0 and self.kp(kv)!=0:
                p2=self.kp(kv);ad=abs(p2-self.start_pos)
                if p2<=6 and ad<=2:
                    op=Op.DCLICK;self.state=0;self.press_cnt+=1
            else:
                ad=max(abs(self.max_pos-self.start_pos),abs(self.min_pos-self.start_pos))
                if ad>=1 and self.press_dur<SLIDE_MAX_PRESS_MS:
                    sd=self.last_pos-self.start_pos
                    if sd<0:self.slide_T=0x00;self.slide_V=-sd
                    else:self.slide_T=0x01;self.slide_V=sd
                    self.slide_V=max(1,min(6,self.slide_V))
                    op=Op.SLIDE;self.state=0
                elif self.timer>=DCLICK_WAIT_MS:
                    self.state=0;self.press_cnt=0
        else:
            for a in ['start_pos','last_pos','max_pos','min_pos','debounce_pos',
                      'debounce_cnt','long_locked','lock_timer','cooldown','press_cnt']:
                setattr(self,a,0)
            self.state=0
        return op


def pk(p):return{1:KEY_6,2:KEY_5,3:KEY_4,4:KEY_3,5:KEY_2,6:KEY_1}.get(p,0)


@dataclass
class TC:
    name:str;desc:str;steps:List[Tuple[int,int]];expect:List[Op]


def run(tc):
    f=TouchFSM();r=[]
    for ticks,kv in tc.steps:
        for _ in range(ticks):
            o=f.process(kv)
            if o!=Op.NONE:r.append(o)
    ok=r==tc.expect
    print(f"\n{'='*60}\n[{'PASS'if ok else'FAIL'}] {tc.name}\n  {tc.desc}\n  expect:{[e.name for e in tc.expect]}\n  actual:{[e.name for e in r]}")
    return ok


def main():
    tests=[
        TC("T01-长按600ms","持续按压610ms(61ticks)触发长按",
           [(61,pk(3))],[Op.LONG]),

        TC("T02-标准双击","第一次80ms松手,150ms内第二次按下",
           [(8,pk(3)),(3,0),(15,0),(8,pk(3)),(3,0),(30,0)],
           [Op.DCLICK]),

        TC("T03-双击偏移2格","pos3→pos5偏移±2内仍判双击",
           [(8,pk(3)),(3,0),(12,0),(8,pk(5)),(3,0),(30,0)],
           [Op.DCLICK]),

        TC("T04-双击偏移超范围→丢弃","偏移3格超出±2静默丢弃",
           [(8,pk(3)),(3,0),(12,0),(8,pk(6)),(3,0),(40,0)],[]),

        TC("T05-滑动2格上滑","pos3→pos5时长<480ms",
           [(5,pk(3)),(8,pk(4)),(10,pk(5)),(3,0),(25,0)],[Op.SLIDE]),

        TC("T06-滑动1格短距","pos3→pos4仅1格识别为滑动V=1",
           [(5,pk(3)),(8,pk(4)),(3,0),(25,0)],[Op.SLIDE]),

        TC("T07-滑动3格下划","pos1→pos4下划3格T=00V=3",
           [(5,pk(1)),(8,pk(2)),(8,pk(3)),(8,pk(4)),(3,0),(25,0)],[Op.SLIDE]),

        TC("T08-长按后噪声不误触","长按后I2C噪声在cooldown期内被忽略",
           [(61,pk(3)),(5,0),(2,pk(3)),(2,0),(2,pk(2)),(20,0)],
           [Op.LONG]),

        TC("T09-I2C噪声下单按不误判长按","快速点击但I2C抖动",
           [(5,pk(3)),(2,0),(3,pk(3)),(2,0),(4,pk(3)),(2,0),
            (3,pk(3)),(4,0),(30,0)],[]),

        TC("T10-long_lock超时后可正常操作","I2C异常1秒后解锁+冷却期后恢复滑动",
           [(61,pk(3)),(100,pk(3)),(15,pk(3)),(5,pk(4)),(20,pk(4)),(3,0),(25,0)],
           [Op.LONG,Op.SLIDE]),

        TC("T11-原地抖动→丢弃","手指微抖无净位移",
           [(10,pk(3)),(5,KEY_3+KEY_4),(8,pk(3)),
            (5,KEY_3+KEY_4),(3,0),(30,0)],[]),

        TC("T12-慢速滑动>480ms→丢弃","缓慢滑动超时阈值",
           [(10,pk(3)),(20,pk(4)),(20,pk(5)),(20,pk(6)),(3,0),(30,0)],[]),

        TC("T13-单击无二次按下→丢弃","只按一次等超时",
           [(8,pk(3)),(3,0),(25,0)],[]),

        TC("T14-边界599ms不触发长按","差1ms不到阈值",
           [(59,pk(3)),(3,0),(25,0)],[]),

        TC("T15-cooldown期内忽略按下","长按松手后100ms内新按下被忽略",
           [(61,pk(3)),(8,0),(2,pk(4)),(10,0)],[Op.LONG]),
    ]

    p=sum(1for t in tests if run(t));f=len(tests)-p
    print(f"\n{'='*60}\n总计:{len(tests)} 通过:{p} 失败:{f}")
    if f:sys.exit(1)
    print("全部通过!");sys.exit(0)


if __name__=="__main__":main()
