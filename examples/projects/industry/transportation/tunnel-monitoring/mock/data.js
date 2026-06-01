/**
 * TT-01 隧道监控 — Mock 数据服务
 *
 * 数据来源: tunnel-monitoring.hy tag 定义 + README.md 传感器量程
 * 生成策略: 每次调用返回当前时间戳 + 8 个核心 tag 的仿真值
 *
 * 传感器量程参考:
 *   CO 浓度:    0–300 ppm (红外吸收式, 典型 12.5)
 *   VI 能见度:  0–15×10⁻³/m (透射式, 典型 8.2)
 *   NO₂ 浓度:   0–5 ppm (电化学, 典型 0.35)
 *   风速:       0–25 m/s (超声波, 典型 6.5)
 *   照明亮度:   0–100% (DALI 调光, 典型 85)
 *   火灾报警:   正常/报警 (DTS/UV-IR/手报)
 *   交通信号:   正常/告警 (车道指示器)
 *   集水坑水位: 0–5 m (超声波/静压式, 典型 1.2)
 */

function randomBetween(min, max, decimals) {
  const val = min + Math.random() * (max - min);
  const factor = Math.pow(10, decimals || 0);
  return Math.round(val * factor) / factor;
}

function pickRandom(arr) {
  return arr[Math.floor(Math.random() * arr.length)];
}

function generateData() {
  return {
    timestamp: new Date().toISOString(),
    tags: {
      // CO 浓度 (ppm) — 正常 < 70, 预警 70–150
      co_concentration: {
        value: randomBetween(8, 45, 1),
        unit: 'ppm',
        quality: 'good'
      },
      // VI 能见度 (×10⁻³/m) — 正常 < 6.0, 预警 6.0–9.0
      vi_visibility: {
        value: randomBetween(5.0, 10.0, 1),
        unit: 'm⁻¹',
        quality: 'good'
      },
      // NO₂ 浓度 (ppm) — 正常 < 1.0
      no2_concentration: {
        value: randomBetween(0.20, 0.60, 2),
        unit: 'ppm',
        quality: 'good'
      },
      // 风速 (m/s) — 正常 0–15
      wind_speed: {
        value: randomBetween(3.0, 8.0, 1),
        unit: 'm/s',
        quality: 'good'
      },
      // 照明亮度 (%) — 正常 40–100
      lighting_level: {
        value: randomBetween(70, 95, 0),
        unit: '%',
        quality: 'good'
      },
      // 火灾报警状态 — 正常/报警
      fire_sensor_1: {
        value: pickRandom(['正常', '正常', '正常', '正常']),
        unit: '',
        quality: 'good'
      },
      // 交通信号状态 — 正常/告警
      traffic_signal_status: {
        value: pickRandom(['正常', '正常', '正常', '正常']),
        unit: '',
        quality: 'good'
      },
      // 排水泵站水位 (m) — 正常 < 1.5, 预警 1.5–2.5
      water_drain_level: {
        value: randomBetween(0.5, 1.8, 1),
        unit: 'm',
        quality: 'good'
      }
    }
  };
}

module.exports = { generateData };
