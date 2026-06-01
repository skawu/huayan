/**
 * CH-01 反应釜监控 — Mock 数据服务
 *
 * 数据来源: reactor-monitoring.hy tag 定义 + README.md 传感器量程
 * 生成策略: 每次调用返回当前时间戳 + 8 个核心 tag 的仿真值
 *
 * 传感器量程参考:
 *   反应温度:   0–400 ℃ (RTD Pt100, 典型 85.3℃)
 *   釜内压力:   -0.1–10 MPa (智能压力变送器, 典型 0.45 MPa)
 *   搅拌转速:   0–500 rpm (磁电式转速传感器, 典型 180 rpm)
 *   pH 值:      0–14 pH (玻璃电极, 典型 6.82)
 *   釜内液位:   0–5 m → 0–100% (雷达液位计 80GHz, 典型 62.5%)
 *   夹套出口温度: -20–350 ℃ (RTD Pt100, 典型 218℃)
 *   SIS 状态:   正常/故障 (SIF-01/02 安全仪表功能)
 *   阀门开度:   0–100% (调节阀/切断阀, 典型 75%)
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
      // 反应温度 (℃) — 正常范围 80–90, 高限 95
      reactor_temp: {
        value: randomBetween(82.0, 88.0, 1),
        unit: '℃',
        quality: 'good'
      },
      // 釜内压力 (MPa) — 正常范围 0.35–0.55, 高限 0.8
      reactor_pressure: {
        value: randomBetween(0.38, 0.52, 2),
        unit: 'MPa',
        quality: 'good'
      },
      // 搅拌转速 (RPM) — 正常范围 160–200
      stirrer_speed: {
        value: randomBetween(165, 195, 0),
        unit: 'rpm',
        quality: 'good'
      },
      // pH 值 — 正常范围 6.5–7.5
      ph_value: {
        value: randomBetween(6.70, 7.00, 2),
        unit: '',
        quality: 'good'
      },
      // 釜内液位 (%) — 正常范围 50–80
      reactor_level: {
        value: randomBetween(55.0, 70.0, 1),
        unit: '%',
        quality: 'good'
      },
      // 夹套温度 (℃) — 夹套出口 210–225
      jacket_outlet_temp: {
        value: randomBetween(212, 222, 0),
        unit: '℃',
        quality: 'good'
      },
      // SIS 状态 — SIF-01 超温保护 / SIF-02 超压保护
      sif_01_status: {
        value: pickRandom(['正常', '正常', '正常', '正常']),
        unit: '',
        quality: 'good'
      },
      // 阀门开度 (%)
      valve_position: {
        value: randomBetween(65, 85, 0),
        unit: '%',
        quality: 'good'
      }
    }
  };
}

module.exports = { generateData };
