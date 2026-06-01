/**
 * Gas Monitoring Mock Data
 * 煤矿瓦斯安全监控 - GJC4 低浓度甲烷传感器
 * Covers: CH4 concentration (4 sensors), CO, wind speed, temperature,
 *         negative pressure, feed status, threshold alarms, interlock status
 *
 * Tag names aligned with: gas-monitoring.hy bindingModels
 * Sensor ranges from: coal-mining/README.md (AQ 1029-2019)
 *
 * Normal operating + alarm-condition values provided.
 */
module.exports = {
  data: {
    timestamp: Date.now(),
    tags: {
      /* ---- CH4 concentration sensors (GJC4, 0-1% LEL) ---- */
      gas_concentration_1: 0.35,        // 采煤工作面 - normal
      gas_concentration_2: 0.28,        // 掘进工作面 - normal
      gas_concentration_3: 0.52,        // 回风巷 - warning (>=0.5%)
      gas_concentration_4: 0.18,        // 采空区 - normal

      /* ---- Thresholds (AQ 1029-2019) ---- */
      gas_threshold_alarm: 0.75,        // 报警阈值: >=0.75% 自动断电闭锁
      gas_threshold_warning: 0.50,      // 警告阈值: >=0.5% 声光预警

      /* ---- CO sensor (0-24 ppm) ---- */
      co_concentration_1: 8.0,          // 采煤工作面 CO
      co_concentration_2: 15.0,         // 回风巷 CO - approaching warning
      co_threshold_alarm: 24.0,         // CO 报警阈值

      /* ---- Wind speed (0-8 m/s) ---- */
      wind_speed_entry: 2.5,            // 进风巷风速
      wind_speed_return: 4.2,           // 回风巷风速
      wind_speed_working: 1.8,          // 工作面风速

      /* ---- Temperature ---- */
      temperature_working: 26.3,        // 工作面温度 (°C)
      temperature_return: 24.1,         // 回风巷温度 (°C)

      /* ---- Negative pressure ---- */
      negative_pressure: 180.0,         // 矿井负压 (Pa)

      /* ---- Feed / power status ---- */
      feed_status_1: 1,                 // 馈电状态 1: 正常供电 (1=on, 0=off)
      feed_status_2: 1,
      feed_status_3: 1,

      /* ---- Interlock status ---- */
      gas_power_interlock: 1,           // 瓦斯电闭锁状态 (1=就绪, 0=故障)
      wind_gas_interlock: 1,            // 风电瓦斯闭锁状态
      breaker_status: 1,                // 断电器状态 (1=正常, 0=跳闸)

      /* ---- Alert/status strings ---- */
      gas_alert_active: "正常",         // 瓦斯预警状态 (正常/预警中/闭锁)
      mine_status: "正常生产",          // 矿井运行状态

      /* ---- Alarm condition values (for alarm simulation) ---- */
      gas_concentration_alarm_1: 0.82,  // ALARM: 采煤工作面超限 (>0.75%)
      gas_concentration_alarm_2: 0.91,  // ALARM: 掘进工作面严重超限
      feed_status_alarm_1: 0,           // ALARM: 馈电断电
      gas_alert_alarm: "预警中",        // ALARM: 预警状态
      breaker_status_alarm: 0,          // ALARM: 断电器跳闸

      /* ---- Extended: sensor diagnostics ---- */
      sensor_online_1: 1,               // 传感器在线状态 (1=在线)
      sensor_online_2: 1,
      sensor_online_3: 1,
      sensor_online_4: 1,
      sensor_fault: 0,                  // 传感器故障 (0=正常)

      /* ---- Extended: device status (KJ series) ---- */
      kj_monitoring_station: 1,         // KJ 安全监控分站状态
      communication_status: 1,          // 通信状态 (1=正常)
      ups_status: 1                     // 备用电源状态
    }
  }
};
