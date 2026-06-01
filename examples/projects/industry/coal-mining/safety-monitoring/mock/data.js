/**
 * Safety Monitoring Mock Data
 * 煤矿安全综合监控 - AQ 6201-2019 安全监控系统
 * Covers: personnel positioning, dust concentration, gas/CO monitoring,
 *         temperature/humidity, water inrush, rockburst micro-seismic,
 *         KJ series equipment status, sensor diagnostics
 *
 * Tag names aligned with: safety-monitoring.hy bindingModels
 * Sensor ranges from: coal-mining/README.md (AQ 6201-2019, AQ 1048-2007)
 *
 * Normal operating + alarm-condition values provided.
 */
module.exports = {
  data: {
    timestamp: Date.now(),
    tags: {
      /* ---- Personnel positioning (AQ 1048-2007) ---- */
      personnel_underground: 42,        // 井下人员总数 (人)
      personnel_working_face: 18,       // 采煤工作面人数
      personnel_driving_face: 8,        // 掘进工作面人数

      personnel_alarm: 0,               // 人员超时/超区域报警 (0=正常)

      /* ---- Dust concentration ---- */
      dust_conc_entry: 2.8,             // 粉尘浓度 进风巷 (mg/m³, threshold 4.0)
      dust_conc_working: 4.2,           // 粉尘浓度 工作面 (mg/m³, threshold 6.0)
      dust_conc_return: 3.5,            // 粉尘浓度 回风巷 (mg/m³)

      dust_threshold_alarm: 10.0,       // 粉尘报警阈值 (mg/m³)

      /* ---- CH4 concentration ---- */
      gas_conc_entry: 0.15,             // CH₄ 进风巷 (%)
      gas_conc_return: 0.48,            // CH₄ 回风巷 (%)
      gas_conc_working: 0.32,           // CH₄ 工作面 (%)


      /* ---- CO concentration ---- */
      co_conc_entry: 8.0,               // CO 进风巷 (ppm)
      co_conc_return: 15.0,             // CO 回风巷 (ppm)
      co_conc_working: 12.0,            // CO 工作面 (ppm)
      co_threshold_alarm: 24.0,         // CO 报警阈值 (ppm)

      /* ---- Temperature & humidity ---- */
      temp_dry: 24.5,                   // 干球温度 (°C)
      temp_wet: 22.1,                   // 湿球温度 (°C)
      temp_working: 28.3,               // 工作面温度 (°C)

      humidity_working: 82.0,           // 工作面湿度 (%RH)

      /* ---- Water inrush monitoring ---- */
      water_inrush_rate: 0.5,           // 突水涌出量 (m³/min, threshold 1.0)
      water_pressure: 0.8,              // 水压 (MPa)
      water_inrush_threshold: 1.0,      // 突水报警阈值 (m³/min)


      /* ---- Rockburst / micro-seismic ---- */
      rockburst_events: 12,             // 微震事件频次 (事件/h)
      rockburst_max_energy: 3.5,        // 最大微震能量 (10³ J)

      rockburst_threshold: 15.0,        // 微震频次报警阈值 (事件/h)

      /* ---- Overall status ---- */
      safety_status: "正常",            // 综合安全状态

      /* ---- KJ series equipment status ---- */
      kj_station_main: 1,               // KJ70X/KJ95X 监控分站 (1=在线)
      kj_station_backup: 1,             // 备用分站 (1=在线)
      kj_sensor_count: 128,             // 接入传感器总数
      kj_sensor_online: 126,            // 在线传感器数

      kj_communication: 1,              // 通信状态 (1=正常)
      kj_ups_status: "正常",            // UPS 电源状态
      kj_battery_level: 85.0,           // 备用电池电量 (%)

/* ---- Alarm states ---- */
      dust_alarm_state: "正常",         // 粉尘报警状态
      gas_alarm_state: "正常",          // 瓦斯报警状态
      co_alarm_state: "正常",           // CO 报警状态

      water_alarm_state: "正常",        // 突水报警状态
      rockburst_alarm_state: "正常",    // 冲击地压报警状态
      personnel_alarm_state: "正常",    // 人员报警状态

      /* ---- Alarm condition values (for alarm simulation) ---- */
      dust_conc_working_alarm: 12.5,        // ALARM: 工作面粉尘超限
      gas_conc_return_alarm: 0.65,          // ALARM: 回风巷瓦斯超警告
      co_conc_return_alarm: 28.0,           // ALARM: 回风巷 CO 超限
      water_inrush_alarm: 1.8,              // ALARM: 突水涌出量超限
      rockburst_events_alarm: 22,           // ALARM: 微震频次超限
      safety_status_alarm: "告警",           // ALARM: 综合安全状态
      dust_alarm_triggered: "报警",          // ALARM: 粉尘报警
      gas_alarm_triggered: "报警",           // ALARM: 瓦斯报警
      co_alarm_triggered: "报警",            // ALARM: CO 报警
      water_alarm_triggered: "报警",         // ALARM: 突水报警
      rockburst_alarm_triggered: "报警",     // ALARM: 冲击地压报警
      kj_communication_alarm: 0,             // ALARM: 通信中断

      personnel_alarm_triggered: 1           // ALARM: 人员报警
    }
  }
};
