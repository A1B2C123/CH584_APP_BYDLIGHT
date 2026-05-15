"""
RGB LED时序计算器 - 基于WS2812B(5050)实测基准

原理:
  1. 5050(WS2812B)的nop数是已验证可工作的 ✓
  2. 不同LED的时序差异是相对比例关系
  3. 按 [4020标准时间 / 5050标准时间] × 5050 nop数 = 4020 nop数

使用方法:
  python led_timing_calculator.py
"""

import math

# ============================================================
# ★★★ 第一部分：5050 (WS2812B) 实测基准参数 ★★★
# ============================================================

# 当前代码中实际使用的nop数量（已验证可点亮5050）
BASE_5050 = {
    'T1H_nop': 28,   # 数据1高电平: 28个__nop()
    'T1L_nop': 16,   # 数据1低电平: 16个__nop__()
    'T0H_nop': 10,   # 数据0高电平: 10个__nop__()
    'T0L_nop': 18,   # 数据0低电平: 18个__nop__()
    'reset_us': 80,  # 复位时间: 80μs (mDelayuS)
}

# WS2812B标准时序（来自官方datasheet）
WS2812B_STANDARD = {
    'T1H_us': 0.80,   # 高电平: 0.8μs (典型值)
    'T1L_us': 0.45,   # 低电平: 0.45μs
    'T0H_us': 0.40,   # 高电平: 0.4μs
    'T0L_us': 0.85,   # 低电平: 0.85μs
    'reset_min_us': 50,  # 复位最小值: >50μs
}

# 计算每个nop的实际时间（反推系统时钟）
def calculate_nop_time():
    """
    根据5050实测nop数和WS2812B标准时序，计算单个nop的时间
    
    方法：用 T1H 的标准时间和实测nop数反推
    """
    t1h_time_per_nop = WS2812B_STANDARD['T1H_us'] / BASE_5050['T1H_nop']
    t1l_time_per_nop = WS2812B_STANDARD['T1L_us'] / BASE_5050['T1L_nop']
    t0h_time_per_nop = WS2812B_STANDARD['T0H_us'] / BASE_5050['T0H_nop']
    t0l_time_per_nop = WS2812B_STANDARD['T0L_us'] / BASE_5050['T0L_nop']
    
    avg_nop_time = (t1h_time_per_nop + t1l_time_per_nop + 
                   t0h_time_per_nop + t0l_time_per_nop) / 4
    
    print("=" * 70)
    print("📊 第一步：根据5050实测数据反推系统时钟")
    print("=" * 70)
    print(f"\n  WS2812B 标准时序:")
    print(f"    T1H = {WS2812B_STANDARD['T1H_us']}μs (对应 {BASE_5050['T1H_nop']} nop)")
    print(f"    T1L = {WS2812B_STANDARD['T1L_us']}μs (对应 {BASE_5050['T1L_nop']} nop)")
    print(f"    T0H = {WS2812B_STANDARD['T0H_us']}μs (对应 {BASE_5050['T0H_nop']} nop)")
    print(f"    T0L = {WS2812B_STANDARD['T0L_us']}μs (对应 {BASE_5050['T0L_nop']} nop)")
    
    print(f"\n  反推每个 __nop() 的执行时间:")
    print(f"    T1H: {t1h_time_per_nop*1000:.2f} ns/nop")
    print(f"    T1L: {t1l_time_per_nop*1000:.2f} ns/nop")
    print(f"    T0H: {t0h_time_per_nop*1000:.2f} ns/nop")
    print(f"    T0L: {t0l_time_per_nop*1000:.2f} ns/nop")
    print(f"    平均: {avg_nop_time*1000:.2f} ns/nop")
    
    estimated_clock_mhz = 1000 / avg_nop_time  # MHz
    print(f"\n  ⏱️  估算的系统时钟频率: ~{estimated_clock_mhz:.1f} MHz")
    
    return avg_nop_time


# ============================================================
# ★★★ 第二部分：4020RGB 常见芯片类型 ★★★
# ============================================================

# 4020封装常用的单线LED芯片及标准时序
LED_TYPES_4020 = {
    'SK6812-mini': {
        'description': '4020最常用的芯片，时序与WS2812略有不同',
        'T1H_us': 0.60,    # 比WS2812短!
        'T1L_us': 0.60,    # 对称
        'T0H_us': 0.30,
        'T0L_us': 0.90,    # 比WS2812长!
        'reset_min_us': 80,
        'note': '★ 最推荐尝试这个！'
    },
    'WS2812-mini': {
        'description': '完全兼容WS2812B，无需修改时序',
        'T1H_us': 0.80,
        'T1L_us': 0.45,
        'T0H_us': 0.40,
        'T0L_us': 0.85,
        'reset_min_us': 50,
        'note': '如果用这个，直接用5050的参数即可'
    },
    'TM1814': {
        'description': '高亮版本，时序微调',
        'T1H_us': 0.70,
        'T1L_us': 0.55,
        'T0H_us': 0.35,
        'T0L_us': 0.90,
        'reset_min_us': 100,
        'note': '适合需要更高亮度场景'
    },
    'UCS1903': {
        'description': '长距离传输版本，Reset时间很长',
        'T1H_us': 0.60,
        'T1L_us': 0.60,
        'T0H_us': 0.30,
        'T0L_us': 0.90,
        'reset_min_us': 300,  # 关键差异！
        'note': '⚠️ Reset需要300μs以上'
    }
}


def calculate_4020_timing(nop_time_us):
    """
    基于5050基准和4020标准时序，计算4020需要的nop数
    
    公式: 4020_nop = (4020标准时间 / nop时间)
    """
    print("\n" + "=" * 70)
    print("🔧 第二步：基于5050基准计算4020所需nop数")
    print("=" * 70)
    
    results = {}
    
    for chip_name, params in LED_TYPES_4020.items():
        print(f"\n{'='*70}")
        print(f"📌 芯片型号: {chip_name}")
        print(f"   说明: {params['description']}")
        print(f"{'='*70}")
        
        # 计算各时段所需的nop数
        t1h_nop = params['T1H_us'] / nop_time_us
        t1l_nop = params['T1L_us'] / nop_time_us
        t0h_nop = params['T0H_us'] / nop_time_us
        t0l_nop = params['T0L_us'] / nop_time_us
        
        # 四舍五入到整数
        t1h_nop_int = round(t1h_nop)
        t1l_nop_int = round(t1l_nop)
        t0h_nop_int = round(t0h_nop)
        t0l_nop_int = round(t0l_nop)
        
        # Reset时间直接使用标准值（单位μs）
        reset_us = max(params['reset_min_us'], 80)  # 至少80μs保险
        
        results[chip_name] = {
            'T1H_nop': t1h_nop_int,
            'T1L_nop': t1l_nop_int,
            'T0H_nop': t0h_nop_int,
            'T0L_nop': t0l_nop_int,
            'reset_us': reset_us
        }
        
        print(f"\n  📐 标准时序 vs 5050基准对比:")
        print(f"  {'参数':<8} {'标准时间(μs)':<14} {'5050 nop':<10} {'4020 nop(计算)':<16} {'变化'}")
        print(f"  {'-'*56}")
        
        for param, std_time, base_nop, calc_nop in [
            ('T1H', params['T1H_us'], BASE_5050['T1H_nop'], t1h_nop_int),
            ('T1L', params['T1L_us'], BASE_5050['T1L_nop'], t1l_nop_int),
            ('T0H', params['T0H_us'], BASE_5050['T0H_nop'], t0h_nop_int),
            ('T0L', params['T0L_us'], BASE_5050['T0L_nop'], t0l_nop_int),
        ]:
            change_pct = ((calc_nop - base_nop) / base_nop * 100) if base_nop != 0 else 0
            change_str = f"{change_pct:+.1f}%" if abs(change_pct) > 5 else "≈"
            print(f"  {param:<8} {std_time:<14.2f} {base_nop:<10} {calc_nop:<16} {change_str}")
        
        print(f"\n  ⚡ Reset时间: {params['reset_min_us']}μs → 推荐{reset_us}μs")
        print(f"  💡 备注: {params['note']}")
    
    return results


def generate_code_config(results):
    """生成可以直接复制到CONFIG.h的代码"""
    print("\n\n" + "=" * 70)
    print("📝 第三步：生成可直接使用的配置代码")
    print("=" * 70)
    
    for chip_name, timing in results.items():
        print(f"\n/* ========================================")
        print(f" * 配置方案: {chip_name}")
        print(f" * 使用方法: 将以下代码复制到 CONFIG.h")
        print(f " ======================================== */")
        print(f"#define BYD_RGB_LED_TYPE    X    /* 根据下表选择 */")
        print(f"\n#if (BYD_RGB_LED_TYPE == X)  /* {chip_name} */")
        print(f" #define RGB_T1H_NOPS     {timing['T1H_nop']:>3}u   /* 高电平1 ~{timing['T1H_nop']*21:.0f}ns */")
        print(f" #define RGB_T1L_NOPS     {timing['T1L_nop']:>3}u   /* 低电平1 ~{timing['T1L_nop']*21:.0f}ns */")
        print(f" #define RGB_T0H_NOPS     {timing['T0H_nop']:>3}u   /* 高电平0 ~{timing['T0H_nop']*21:.0f}ns */")
        print(f" #define RGB_T0L_NOPS     {timing['T0L_nop']:>3}u   /* 低电平0 ~{timing['T0L_nop']*21:.0f}ns */")
        print(f" #define RGB_RESET_US     {timing['reset_us']:>3}u  /* 复位时间 */")
        print(f"#endif\n")


def generate_comparison_table(results):
    """生成对比表格"""
    print("\n\n" + "=" * 70)
    print("📊 第四步：快速对比表（选择最适合你的）")
    print("=" * 70)
    
    print(f"\n{'芯片型号':<15} {'T1H':<6} {'T1L':<6} {'T0H':<6} {'T0L':<6} {'Reset':<7} {'推荐度'}")
    print("-" * 70)
    
    recommendations = {
        'SK6812-mini': '⭐⭐⭐⭐⭐ 首选!',
        'WS2812-mini': '⭐⭐⭐⭐ 无需改代码',
        'TM1814': '⭐⭐⭐⭐ 高亮',
        'UCS1903': '⭐⭐⭐ 特殊场景'
    }
    
    for chip_name, timing in results.items():
        rec = recommendations.get(chip_name, '')
        print(f"{chip_name:<15} {timing['T1H_nop']:>4}  {timing['T1L_nop']:>4}  "
              f"{timing['T0H_nop']:>4}  {timing['T0L_nop']:>4}  {timing['reset_us']:>5}μs  {rec}")
    
    print(f"\n{'5050(当前)':<13} {BASE_5050['T1H_nop']:>4}  {BASE_5050['T1L_nop']:>4}  "
          f"{BASE_5050['T0H_nop']:>4}  {BASE_5050['T0L_nop']:>4}  {BASE_5050['reset_us']:>5}μs  ← 基准")


def main():
    print("""
╔══════════════════════════════════════════════════════════════════╗
║          RGB LED 时序参数计算器 v1.0                              ║
║                                                                  ║
║  基准: WS2812B (5050幻彩) 已验证可工作                           ║
║  目标: 计算4020RGB所需的精确nop数                                ║
╚══════════════════════════════════════════════════════════════════╝
""")
    
    # 步骤1：反推nop时间
    nop_time_us = calculate_nop_time()
    
    # 步骤2：计算4020时序
    results = calculate_4020_timing(nop_time_us)
    
    # 步骤3：生成配置代码
    generate_code_config(results)
    
    # 步骤4：对比表格
    generate_comparison_table(results)
    
    print("\n" + "=" * 70)
    print("✅ 使用建议")
    print("=" * 70)
    print("""
  🎯 快速测试步骤:

  1️⃣  首先尝试 SK6812-mini 参数（最可能匹配）
      → 修改 CONFIG.h: #define BYD_RGB_LED_TYPE 1
      → 编译烧录测试

  2️⃣  如果颜色错乱或闪烁，试 WS2812-mini（完全兼容）
      → 修改 CONFIG.h: #define BYD_RGB_LED_TYPE 0
      → 或直接用原始5050参数

  3️⃣  如果完全不亮或只有第一个灯亮
      → 检查Reset时间是否够长（尝试UCS1903参数）
      → 用示波器测量实际波形

  🔍 调试技巧:
     - 观察串口输出确认配置生效
     - 用示波器测量DI引脚波形
     - 单独测试一个LED排除级联问题
""")


if __name__ == '__main__':
    main()
