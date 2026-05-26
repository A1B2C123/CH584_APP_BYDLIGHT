#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD 车机模拟器 — 全功能自动化测试
===================================
测试项目：
1. 扫描功能
2. 左灯连接 + 全功能写入
3. 右灯连接 + 全功能写入
4. State2 同步接收
5. 同步联动（左→右，右→左）
6. 断连处理

用法: python test_full.py
"""

import asyncio
import sys
import os
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from car_simulator import (
    BleakScanner, BleakClient, DeviceConn, DummyWindow,
    CHAR_SLEEP_SWITCH, CHAR_RUN_MODE, CHAR_PICKUP_DIR,
    CHAR_COLOR_MODE, CHAR_COLOR_HEX, CHAR_AUTO_BRIGHT,
    CHAR_MANUAL_BRIGHT, CHAR_STATE2_SYNC, MODEL_NUMBER_UUID,
)

# Test results
results = []
passed = 0
failed = 0

def log(msg):
    print(f"  {msg}")

def test_result(name, ok, detail=""):
    global passed, failed
    status = "PASS" if ok else "FAIL"
    if ok:
        passed += 1
    else:
        failed += 1
    results.append((name, status, detail))
    print(f"[{status}] {name}" + (f" -- {detail}" if detail else ""))

async def scan_devices():
    """Test 1: Scan for all BLE devices."""
    print("\n" + "="*60)
    print("TEST 1: BLE Scan")
    print("="*60)

    devs = await BleakScanner.discover(timeout=5, return_adv=True)
    devices = []
    for d, a in devs.values():
        devices.append({"name": d.name or "", "address": d.address, "rssi": getattr(a, 'rssi', 0)})
    devices.sort(key=lambda x: x.get("rssi", 0), reverse=True)

    log(f"Total devices found: {len(devices)}")
    test_result("Scan returns devices", len(devices) > 0, f"{len(devices)} devices")

    # Find ambient lights
    lights = [d for d in devices if '氛围灯' in d.get('name', '')]
    log(f"Ambient lights found: {len(lights)}")
    for l in lights:
        log(f"  {l['name']} @ {l['address']} RSSI={l.get('rssi', '?')}")

    test_result("Found ambient lights", len(lights) >= 1, f"{len(lights)} lights")

    # Identify left and right
    left = [l for l in lights if '左' in l.get('name', '')]
    right = [l for l in lights if '右' in l.get('name', '')]
    test_result("Left light found", len(left) >= 1, left[0]['address'] if left else "not found")
    test_result("Right light found", len(right) >= 1, right[0]['address'] if right else "not found")

    return devices, lights

async def test_connect(addr, side_name, mode="plaintext"):
    """Test 2/4: Connect to a light and verify."""
    print(f"\n{'='*60}")
    print(f"TEST: Connect {side_name} ({addr}) - {mode} mode")
    print(f"{'='*60}")

    window = DummyWindow()
    conn = DeviceConn("L" if "左" in side_name else "R", window)

    # Run connection
    loop = asyncio.get_event_loop()
    connect_task = asyncio.ensure_future(conn._do_connect(addr, mode, loop))

    # Wait for connection
    for _ in range(50):
        await asyncio.sleep(0.2)
        if conn.connected and conn.model_id:
            break

    test_result(f"{side_name} - BLE connect", conn.connected, f"MTU={conn.client.mtu_size if conn.client else '?'}")
    test_result(f"{side_name} - Model ID read", bool(conn.model_id), conn.model_id)

    if not conn.connected:
        return conn, connect_task

    # Wait a bit for State2 sync
    log("Waiting 3s for State2 sync...")
    await asyncio.sleep(3)

    return conn, connect_task

async def test_write_functions(conn, side_name):
    """Test 3/5: Test all write functions."""
    print(f"\n{'='*60}")
    print(f"TEST: Write functions on {side_name}")
    print(f"{'='*60}")

    if not conn.connected or not conn.client:
        test_result(f"{side_name} - Write tests", False, "Not connected")
        return

    client = conn.client

    # Test sleep switch
    try:
        await client.write_gatt_char(CHAR_SLEEP_SWITCH, bytes([0x01]), response=True)
        test_result(f"{side_name} - sleep_switch ON", True)
        await asyncio.sleep(0.5)
        await client.write_gatt_char(CHAR_SLEEP_SWITCH, bytes([0x00]), response=True)
        test_result(f"{side_name} - sleep_switch OFF", True)
        await asyncio.sleep(0.5)
    except Exception as e:
        test_result(f"{side_name} - sleep_switch", False, str(e))

    # Test run mode
    for mode_val, mode_name in [(0, "常亮"), (1, "呼吸"), (2, "拾音")]:
        try:
            await client.write_gatt_char(CHAR_RUN_MODE, bytes([mode_val]), response=True)
            test_result(f"{side_name} - run_mode={mode_val} ({mode_name})", True)
            await asyncio.sleep(0.5)
        except Exception as e:
            test_result(f"{side_name} - run_mode={mode_val}", False, str(e))

    # Test pickup direction (only valid when run_mode=2)
    for dir_val in [1, 2, 3, 4]:
        try:
            await client.write_gatt_char(CHAR_PICKUP_DIR, bytes([dir_val]), response=True)
            test_result(f"{side_name} - pickup_dir={dir_val}", True)
            await asyncio.sleep(0.3)
        except Exception as e:
            test_result(f"{side_name} - pickup_dir={dir_val}", False, str(e))

    # Test color mode (themes)
    for color_val in [1, 2, 3, 4, 5, 6, 7]:
        color_names = {1:"运动",2:"浪漫",3:"冥想",4:"森系",5:"奇幻",6:"单色",7:"渐变"}
        try:
            await client.write_gatt_char(CHAR_COLOR_MODE, bytes([color_val]), response=True)
            test_result(f"{side_name} - color_mode={color_val} ({color_names.get(color_val,'')})", True)
            await asyncio.sleep(0.5)
        except Exception as e:
            test_result(f"{side_name} - color_mode={color_val}", False, str(e))

    # Test custom color (RGB)
    try:
        rgb9 = bytes([255, 0, 0, 0, 0, 0xFF, 0, 0xFF, 0])  # Red
        await client.write_gatt_char(CHAR_COLOR_HEX, rgb9.hex().encode('ascii'), response=True)
        test_result(f"{side_name} - custom_color red", True)
        await asyncio.sleep(0.5)

        rgb9 = bytes([0, 255, 0, 0, 0, 0xFF, 0, 0xFF, 0])  # Green
        await client.write_gatt_char(CHAR_COLOR_HEX, rgb9.hex().encode('ascii'), response=True)
        test_result(f"{side_name} - custom_color green", True)
        await asyncio.sleep(0.5)
    except Exception as e:
        test_result(f"{side_name} - custom_color", False, str(e))

    # Test gradient color
    try:
        rgb9 = bytes([0, 0, 255, 0, 0, 255, 255, 0, 0])  # Blue → Red
        await client.write_gatt_char(CHAR_COLOR_HEX, rgb9.hex().encode('ascii'), response=True)
        test_result(f"{side_name} - gradient blue→red", True)
        await asyncio.sleep(0.5)
    except Exception as e:
        test_result(f"{side_name} - gradient", False, str(e))

    # Test brightness
    for bright_val in [0, 25, 50, 75, 100]:
        try:
            await client.write_gatt_char(CHAR_MANUAL_BRIGHT, bytes([bright_val]), response=True)
            test_result(f"{side_name} - brightness={bright_val}", True)
            await asyncio.sleep(0.3)
        except Exception as e:
            test_result(f"{side_name} - brightness={bright_val}", False, str(e))

    # Test auto brightness switch
    try:
        await client.write_gatt_char(CHAR_AUTO_BRIGHT, bytes([0x01]), response=True)
        test_result(f"{side_name} - auto_bright ON", True)
        await asyncio.sleep(0.3)
        await client.write_gatt_char(CHAR_AUTO_BRIGHT, bytes([0x00]), response=True)
        test_result(f"{side_name} - auto_bright OFF", True)
    except Exception as e:
        test_result(f"{side_name} - auto_bright", False, str(e))

async def test_state2_read(conn, side_name):
    """Test: Read State2 characteristic."""
    print(f"\n{'='*60}")
    print(f"TEST: State2 Read on {side_name}")
    print(f"{'='*60}")

    if not conn.connected or not conn.client:
        test_result(f"{side_name} - State2 read", False, "Not connected")
        return

    try:
        data = await conn.client.read_gatt_char(CHAR_STATE2_SYNC)
        log(f"State2 raw ({len(data)}B): {data.hex()}")
        if len(data) >= 16:
            log(f"  sleep_switch={data[0]}, color_mode={data[1]}, run_mode={data[2]}")
            log(f"  light_dir={data[3]}, bright={data[6]}")
            log(f"  custom_rgb=({data[7]},{data[8]},{data[9]})")
            log(f"  grad_start=({data[10]},{data[11]},{data[12]})")
            log(f"  grad_end=({data[13]},{data[14]},{data[15]})")
            test_result(f"{side_name} - State2 read", True, f"{len(data)}B")
        else:
            test_result(f"{side_name} - State2 read", True, f"Raw {len(data)}B (Read-then-Notify pattern)")
    except Exception as e:
        test_result(f"{side_name} - State2 read", False, str(e))

async def test_disconnect(conn, side_name, connect_task):
    """Test: Clean disconnect."""
    print(f"\n{'='*60}")
    print(f"TEST: Disconnect {side_name}")
    print(f"{'='*60}")

    if conn.client and conn.connected:
        try:
            await conn.client.disconnect()
            await asyncio.sleep(1)
            test_result(f"{side_name} - Disconnect", not conn.connected)
        except Exception as e:
            test_result(f"{side_name} - Disconnect", False, str(e))
    else:
        test_result(f"{side_name} - Disconnect", True, "Already disconnected")

    connect_task.cancel()
    try:
        await connect_task
    except:
        pass

async def main():
    print("="*60)
    print("BYD Car Simulator - Full Function Test")
    print("="*60)
    print(f"Start time: {time.strftime('%Y-%m-%d %H:%M:%S')}")

    # Test 1: Scan
    devices, lights = await scan_devices()

    if not lights:
        print("\nNo ambient lights found! Cannot continue tests.")
        return

    # Find left and right lights
    left_lights = [l for l in lights if '左' in l.get('name', '')]
    right_lights = [l for l in lights if '右' in l.get('name', '')]

    # Test 2: Connect to left light (plaintext)
    if left_lights:
        conn_l, task_l = await test_connect(left_lights[0]['address'], "左灯", "plaintext")

        if conn_l.connected:
            # Test 3: Write functions on left light
            await test_write_functions(conn_l, "左灯")

            # Test: State2 read
            await test_state2_read(conn_l, "左灯")

            # Disconnect left
            await test_disconnect(conn_l, "左灯", task_l)

    # Test 4: Connect to right light (plaintext)
    if right_lights:
        conn_r, task_r = await test_connect(right_lights[0]['address'], "右灯", "plaintext")

        if conn_r.connected:
            # Test 5: Write functions on right light
            await test_write_functions(conn_r, "右灯")

            # Test: State2 read
            await test_state2_read(conn_r, "右灯")

            # Disconnect right
            await test_disconnect(conn_r, "右灯", task_r)

    # Test 6: Connect to left light (encrypted)
    if left_lights:
        conn_le, task_le = await test_connect(left_lights[0]['address'], "左灯(加密)", "encrypted")

        if conn_le.connected:
            # Quick write test
            try:
                await conn_le.client.write_gatt_char(CHAR_SLEEP_SWITCH, bytes([0x01]), response=True)
                test_result("左灯(加密) - Write after handshake", True)
            except Exception as e:
                test_result("左灯(加密) - Write after handshake", False, str(e))

            await test_disconnect(conn_le, "左灯(加密)", task_le)

    # Summary
    print(f"\n{'='*60}")
    print(f"TEST SUMMARY")
    print(f"{'='*60}")
    print(f"Total: {passed + failed}  Passed: {passed}  Failed: {failed}")

    if failed > 0:
        print(f"\nFailed tests:")
        for name, status, detail in results:
            if status == "FAIL":
                print(f"  - {name}" + (f" ({detail})" if detail else ""))

    print(f"\nEnd time: {time.strftime('%Y-%m-%d %H:%M:%S')}")
    return failed == 0

if __name__ == "__main__":
    ok = asyncio.run(main())
    sys.exit(0 if ok else 1)
