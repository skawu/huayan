/**
 * Drainage Monitoring Mock Data
 * 煤矿排水监控 - MD 型多级离心泵排水系统
 * Covers: sump water level, pump1/pump2 flow/pressure/current/vibration,
 *         pump status, valve positions, cumulative discharge, efficiency,
 *         bearing temperature, alarm states
 *
 * Tag names aligned with: drainage-monitoring.hy bindingModels
 * Sensor ranges from: coal-mining/README.md (MT/T 1003.1-2006)
 *
 * Normal operating + alarm-condition values provided.
 */
module.exports = {
  data: {
    timestamp: Date.now(),
    tags: {
      /* ---- Sump water level ---- */
      sump_water_level: 5.2,            // 水仓水位 (m, threshold 9.0)
      sump_water_level_low: 2.8,        // 水仓低水位 (m, 备用泵启泵水位)
      sump_water_level_high: 8.5,       // 水仓高水位 (m, 报警水位)

      /* ---- Pump 1 (running) ---- */
      pump1_flow: 280.0,                // 1号泵流量 (m³/h)
      pump1_pressure: 4.8,              // 1号泵出水压力 (MPa)
      pump1_current: 185.0,             // 1号泵电机电流 (A, threshold 250.0)
      pump1_status: "运行",             // 1号泵状态 (运行/停止/故障)
      pump1_vibration: 2.5,             // 1号泵振动 (mm/s, threshold 7.0)
      pump1_bearing_temp: 62.3,         // 1号泵轴承温度 (°C, threshold 85.0)
      pump1_motor_temp: 68.5,           // 1号泵电机温度 (°C)

      /* ---- Pump 2 (standby) ---- */
      pump2_flow: 0.0,                  // 2号泵流量 (m³/h, standby)
      pump2_pressure: 0.0,              // 2号泵出水压力 (MPa)
      pump2_current: 0.0,               // 2号泵电机电流 (A)
      pump2_status: "备用",             // 2号泵状态 (备用/运行/停止/故障)
      pump2_vibration: 0.0,             // 2号泵振动 (mm/s)
      pump2_bearing_temp: 28.5,         // 2号泵轴承温度 (°C, 常温待投)
      pump2_motor_temp: 26.0,           // 2号泵电机温度 (°C)

      /* ---- Valve status ---- */
      valve_pump1_discharge: 100.0,     // 1号泵出口电动闸阀开度 (%)
      valve_pump1_suction: 100.0,       // 1号泵进口闸阀开度 (%)
      valve_pump2_discharge: 0.0,       // 2号泵出口电动闸阀开度 (%)
      valve_pump2_suction: 0.0,         // 2号泵进口闸阀开度 (%)
      valve_check_pump1: 1,             // 1号泵逆止阀 (1=正常)
      valve_check_pump2: 1,             // 2号泵逆止阀 (1=正常)

      /* ---- System metrics ---- */
      cumulative_discharge: 12500.0,    // 累计排水量 (m³, 本班次)
      pump_efficiency: 82.3,            // 泵组运行效率 (%)
      total_flow_rate: 280.0,           // 总排水流量 (m³/h)
      pump_schedule_mode: "自动轮值",   // 泵组调度模式 (自动轮值/手动)

      /* ---- Alarm states ---- */
      sump_level_high_alarm: "正常",    // 水位高报警
      pump1_overcurrent_alarm: "正常",  // 1号泵过流报警
      pump1_vibration_alarm: "正常",    // 1号泵振动报警
      pump1_bearing_temp_alarm: "正常", // 1号泵轴承温度报警
      pump2_overcurrent_alarm: "正常",
      pump2_vibration_alarm: "正常",

      /* ---- Alarm condition values (for alarm simulation) ---- */
      sump_water_level_alarm: 9.5,           // ALARM: 水位超限
      pump1_current_alarm: 265.0,            // ALARM: 1号泵过流
      pump1_vibration_alarm_val: 8.2,        // ALARM: 1号泵振动超限
      pump1_bearing_temp_alarm_val: 92.0,    // ALARM: 1号泵轴承温度超限
      pump1_status_alarm: "故障",            // ALARM: 1号泵故障
      pump2_current_alarm: 275.0,            // ALARM: 2号泵过流
      pump2_vibration_alarm_val: 7.8,        // ALARM: 2号泵振动超限
      pump2_status_alarm: "故障",            // ALARM: 2号泵故障
      sump_level_alarm_state: "报警",        // ALARM: 水位报警状态
      valve_pump1_discharge_alarm: 45.0,     // ALARM: 阀位异常 (开度不足)

      /* ---- Extended: cumulative runtime ---- */
      pump1_runtime_hours: 8750.0,      // 1号泵累计运行 (h)
      pump2_runtime_hours: 6230.0,      // 2号泵累计运行 (h)
      pump1_start_count: 1256,          // 1号泵启动次数
      pump2_start_count: 892            // 2号泵启动次数
    }
  }
};
