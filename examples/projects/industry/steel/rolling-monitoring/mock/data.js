/**
 * SM-01 轧线监控 — Mock Data Service
 *
 * 提供两套模拟数据：
 * - normal: 正常工况（所有参数在安全范围内）
 * - alarm:  告警工况（部分参数超出阈值，用于演示告警联动）
 *
 * 数据范围参考：
 *   README — 传感器量程 & 告警阈值
 *   rolling-monitoring.hy — tag 定义
 */

module.exports = {
  normal: {
    timestamp: Date.now(),
    tags: {
      // ── 轧制力 (kN) [量程 0–70000, 预警 >63000, 告警 >70000] ──
      rolling_force_F1: 28500,
      rolling_force_F3: 36800,
      rolling_force_F5: 44500,
      rolling_force_F7: 39800,

      // ── 温度 (℃) [量程 800–1300, 精轧出口预警 <830/>1150] ──
      temp_reheat: 1180,       // 加热炉温度
      temp_F1_entry: 1050,     // F1 入口
      temp_F7_exit: 880,       // F7 出口（精轧终轧温度）

      // ── 厚度/宽度 ──
      strip_thickness: 3.2,    // 成品厚度 (mm) [量程 1–50]
      thickness_deviation: 0.03,  // 厚度偏差 (mm) [预警 ±0.05, 告警 ±0.10]
      strip_width: 1520,       // 成品宽度 (mm) [量程 800–2200]

      // ── 速度 (m/s) [量程 0–25] ──
      roll_speed: 12.5,

      // ── AGC 自动厚度控制 ──
      agc_status: "正常",       // 正常 / 预警 / 故障
      agc_position: 3.15,      // AGC 辊缝位置 (mm)

      // ── 张力 (kN) [量程 0–50] ──
      tension_F1_F2: 28,

      // ── 电机电流 (A) [量程 0–3000] ──
      current_F1: 1850,
      current_F3: 2010,
      current_F5: 2150,
      current_F7: 2200,

      // ── 轧辊状态 ──
      roll_vibration: 4.2,      // (mm/s) [预警 >5, 告警 >10]
      roll_bearing_temp: 72.5,  // 轴承温度 (℃)

      // ── 层流冷却 ──
      cooling_flow: 3800,       // (m³/h) [量程 0–5000]

      // ── 成品统计 ──
      finished_length: 520,     // (m)
      finished_weight: 12.8,    // (t)
      yield_rate: 98.2,         // (%)

      // ── 产线状态 ──
      line_status: "运行中",
      ack_status: "待确认"
    }
  },

  alarm: {
    timestamp: Date.now(),
    tags: {
      // ── 轧制力偏高（F7 接近告警） ──
      rolling_force_F1: 31200,
      rolling_force_F3: 40100,
      rolling_force_F5: 48900,
      rolling_force_F7: 65200,   // >63000 预警阈值

      // ── 精轧出口温度偏低 ──
      temp_reheat: 1165,
      temp_F1_entry: 1020,
      temp_F7_exit: 795,         // <830℃ 预警阈值

      // ── 厚度偏差超限 ──
      strip_thickness: 3.12,
      thickness_deviation: -0.12, // < -0.10 告警阈值
      strip_width: 1515,

      // ── 速度偏高 ──
      roll_speed: 14.8,

      // ── AGC 异常 ──
      agc_status: "故障",
      agc_position: 3.45,

      // ── 张力波动 ──
      tension_F1_F2: 38,

      // ── 电流偏高 ──
      current_F1: 2210,
      current_F3: 2480,
      current_F5: 2590,
      current_F7: 2720,

      // ── 振动/温度告警 ──
      roll_vibration: 12.8,      // >10 mm/s 告警
      roll_bearing_temp: 108.3,  // 接近告警阈值

      // ── 冷却流量偏低 ──
      cooling_flow: 2200,        // < 70% 设定值

      // ── 成品统计 ──
      finished_length: 530,
      finished_weight: 13.1,
      yield_rate: 97.5,

      // ── 产线状态 ──
      line_status: "运行中",
      ack_status: "待确认"
    }
  }
};
