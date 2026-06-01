/**
 * OG-01 油气管道监控 — Mock 数据服务
 *
 * 数据来源: pipeline-monitoring.hy tag 定义 + README.md 传感器量程
 * 生成策略: 每次调用返回当前时间戳 + 8 个核心 tag 的仿真值
 *
 * 传感器量程参考:
 *   管道压力:    0–15 MPa (本安压力变送器, 典型 4.8/3.2)
 *   瞬时流量:   0–5000 m³/h (超声流量计, 典型 1250)
 *   累计流量:   0–∞ m³ (流量计算机累计, 典型 185500)
 *   温度:       -40–100 ℃ (RTD PT100, 典型 45.5)
 *   泄漏检测:   正常/报警 (RTTM+负压波+流量平衡)
 *   清管器位置: 0–120 km (通过指示器, 典型 48.5)
 *   ESD 状态:   正常/触发 (紧急停车系统)
 *   阀门状态:   全开/全关/中间 (干线截断阀)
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
      // 入口压力 (MPa) — 正常 1.0–6.0
      pipeline_pressure_inlet: {
        value: randomBetween(4.0, 5.5, 2),
        unit: 'MPa',
        quality: 'good'
      },
      // 瞬时流量 (m³/h) — 正常 200–2000
      pipeline_flow_rate: {
        value: randomBetween(1000, 1500, 0),
        unit: 'm³/h',
        quality: 'good'
      },
      // 累计流量 (m³) — 递增累计值
      cumulative_volume: {
        value: randomBetween(184000, 187000, 0),
        unit: 'm³',
        quality: 'good'
      },
      // 入口温度 (℃) — 正常 10–60
      temperature_inlet: {
        value: randomBetween(40, 52, 1),
        unit: '℃',
        quality: 'good'
      },
      // 泄漏检测状态 — 正常/报警
      leak_detection_status: {
        value: pickRandom(['正常', '正常', '正常', '正常']),
        unit: '',
        quality: 'good'
      },
      // 清管器位置 (km) — DN500 管道 120km
      scraper_position: {
        value: randomBetween(42, 55, 1),
        unit: 'km',
        quality: 'good'
      },
      // ESD 紧急停车状态 — 正常/触发
      esd_status: {
        value: pickRandom(['正常', '正常', '正常', '正常']),
        unit: '',
        quality: 'good'
      },
      // 截断阀 BV-01 状态 — 全开/全关/中间
      block_valve_1_position: {
        value: pickRandom(['全开', '全开', '全开', '全开']),
        unit: '',
        quality: 'good'
      }
    }
  };
}

module.exports = { generateData };
