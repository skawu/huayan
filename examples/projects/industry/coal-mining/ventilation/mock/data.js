/**
 * Ventilation Monitoring Mock Data
 * 煤矿通风监控 - FBCDZ 防爆对旋主通风机
 * Covers: main fan speed/vibration/bearing temp/motor current,
 *         air flow, wind pressure, local fan status, air door position,
 *         return gas concentration, alarm states, interlock status
 *
 * Tag names aligned with: ventilation-monitoring.hy bindingModels
 * Sensor ranges from: coal-mining/README.md (MT/T 817-2007, AQ 1029-2019)
 *
 * Normal operating + alarm-condition values provided.
 */
module.exports = {
  data: {
    timestamp: Date.now(),
    tags: {
      /* ---- Main fan (FBCDZ explosion-proof contra-rotating) ---- */
      main_fan_speed: 1480.0,           // 主通风机转速 (RPM, rated ~1500)
      main_fan_vibration: 3.2,          // 主通风机振动 (mm/s, threshold 7.0)
      main_fan_bearing_temp: 68.5,      // 轴承温度 (°C, threshold 85.0)
      main_fan_motor_current: 185.0,    // 主通风机电机电流 (A)
      main_fan_motor_voltage: 6600.0,   // 主通风机电机电压 (V, 6kV)
      main_fan_motor_power: 520.0,      // 主通风机功率 (kW)

      /* ---- Air flow & pressure ---- */
      air_flow: 4500.0,                 // 巷道风量 (m³/min)
      wind_pressure: 3200.0,            // 风压 (Pa)
      air_flow_supply: 4200.0,          // 进风量 (m³/min)
      air_flow_return: 4500.0,          // 回风量 (m³/min)
      air_flow_working_face: 1850.0,    // 工作面风量 (m³/min)
      air_flow_driving_face: 650.0,     // 掘进面风量 (m³/min)

      /* ---- Return gas concentration ---- */
      return_gas_conc: 0.28,            // 回风巷 CH₄ 浓度 (%)
      return_co_conc: 12.0,             // 回风巷 CO 浓度 (ppm)

      /* ---- Local fan ---- */
      local_fan_status: "运行",         // 局部通风机状态 (运行/停止/故障)
      local_fan_speed: 2950.0,          // 局扇转速 (RPM)
      local_fan_vibration: 2.8,         // 局扇振动 (mm/s)

      /* ---- Air door ---- */
      air_door_position: "全开",        // 风门位置 (全开/半开/全关)
      air_door_opening: 100.0,          // 风门开度 (%)
      air_door_position_2: "全开",      // 2号风门位置
      air_door_opening_2: 100.0,        // 2号风门开度 (%)

      /* ---- Alarm states ---- */
      fan_bearing_temp_high_alarm: "正常",  // 轴承温度高报警
      air_flow_low_alarm: "正常",           // 风量低报警
      wind_pressure_drop_alarm: "正常",     // 风压下降报警
      fan_vibration_high_alarm: "正常",     // 振动高报警
      local_fan_stop_alarm: "正常",         // 局扇停机报警

      /* ---- Interlock status ---- */
      wind_gas_interlock: "正常",       // 风电瓦斯闭锁状态 (正常/动作/故障)
      breaker_status: "正常",           // 断电器状态

      /* ---- Alarm condition values (for alarm simulation) ---- */
      main_fan_bearing_temp_alarm: 92.0,    // ALARM: 轴承温度超限
      main_fan_vibration_alarm: 8.5,        // ALARM: 振动超限
      air_flow_alarm: 2800.0,               // ALARM: 风量过低
      wind_pressure_alarm: 1800.0,          // ALARM: 风压骤降
      local_fan_status_alarm: "停止",       // ALARM: 局扇停机
      air_door_position_alarm: "全关",      // ALARM: 风门异常关闭
      fan_bearing_temp_alarm_state: "报警", // ALARM: 轴承温度报警
      air_flow_alarm_state: "报警",         // ALARM: 风量报警
      wind_pressure_alarm_state: "报警",    // ALARM: 风压报警
      interlock_status_alarm: "动作",       // ALARM: 闭锁动作

      /* ---- Extended: environmental ---- */
      fan_inlet_temp: 18.5,             // 风机进风口温度 (°C)
      fan_outlet_temp: 22.3,            // 风机出风口温度 (°C)
      ambient_humidity: 75.0,           // 环境湿度 (%RH)

      /* ---- Extended: system status ---- */
      fan_runtime_hours: 12560.0,       // 风机累计运行时间 (h)
      fan_start_count: 342,             // 风机启动次数
      communication_status: 1           // 通信状态 (1=正常)
    }
  }
};
