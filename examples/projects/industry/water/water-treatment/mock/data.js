/**
 * WT-01 水处理监控 — Mock 数据服务
 *
 * 数据来源: water-treatment.hy tag 定义 + README.md 传感器量程
 * 生成策略: 每次调用返回当前时间戳 + 8 个核心 tag 的仿真值
 *
 * 传感器量程参考:
 *   进水流量:    0–50000 m³/h (电磁流量计, 典型 3500)
 *   浊度(原水):  0–100 NTU (光散射, 典型 25.8)
 *   pH:          0–14 (玻璃电极, 典型 7.35)
 *   余氯:        0–5 mg/L (膜式安培, 典型 0.85)
 *   清水池液位:  0–15 m (超声波/雷达, 典型 4.2)
 *   水泵状态:    运行/停止/备用
 *   滤池反冲洗:  进行中/停止 (压差＞0.15MPa 触发)
 *   出水浊度:    0–10 NTU (沉淀出水, 典型 3.5)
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
      // 进水流量 (m³/h) — 正常范围 2500–4000
      raw_water_flow: {
        value: randomBetween(2800, 3800, 0),
        unit: 'm³/h',
        quality: 'good'
      },
      // 原水浊度 (NTU) — 正常范围 10–40
      raw_water_turbidity: {
        value: randomBetween(18, 35, 1),
        unit: 'NTU',
        quality: 'good'
      },
      // pH(原水) — 正常范围 6.5–8.5
      ph_raw: {
        value: randomBetween(7.0, 7.8, 2),
        unit: '',
        quality: 'good'
      },
      // 余氯 (mg/L) — 正常范围 0.3–1.5
      chlorine_residual: {
        value: randomBetween(0.60, 1.20, 2),
        unit: 'mg/L',
        quality: 'good'
      },
      // 清水池液位 (m) — 正常范围 2.0–6.0
      clear_well_level: {
        value: randomBetween(3.5, 5.5, 1),
        unit: 'm',
        quality: 'good'
      },
      // 取水泵状态 — 运行/备用
      pump_1_status: {
        value: pickRandom(['运行', '运行', '运行', '备用']),
        unit: '',
        quality: 'good'
      },
      // 滤池反冲洗状态
      filter_backwash_status: {
        value: pickRandom(['停止', '停止', '停止', '进行中']),
        unit: '',
        quality: 'good'
      },
      // 出水浊度 (NTU) — 沉淀出水 0–10
      sedimentation_effluent_turbidity: {
        value: randomBetween(2.0, 5.0, 1),
        unit: 'NTU',
        quality: 'good'
      }
    }
  };
}

module.exports = { generateData };
