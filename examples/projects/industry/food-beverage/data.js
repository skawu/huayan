/**
 * 食品饮料行业 (Food & Beverage) Mock Data Service
 * 场景: FB-01 食品饮料生产线监控 (UHT 无菌灌装)
 * 标签对齐: food-beverage-monitoring.hy
 * 值域对齐: README §4 传感器与仪表 / §6 告警体系
 *
 * 数据策略:
 * - UHT 杀菌温度严格控制在 SP ±0.5℃（HACCP CCP 关键控制点）
 * - F₀ 值实时积分，低于目标触发回流
 * - CIP 清洗按程序步进自动推进
 * - 支持 injectAnomaly() 注入 HACCP 偏离/设备故障工况
 */

// ---- CIP 程序步骤 ----
const CIP_STAGES = [
  { name: '预冲洗', temp: 45, duration: 8, cond: 500 },
  { name: '碱洗', temp: 80, duration: 20, cond: 15000 },
  { name: '中间冲洗', temp: 65, duration: 7, cond: 200 },
  { name: '酸洗', temp: 70, duration: 15, cond: 12000 },
  { name: '最终冲洗', temp: 35, duration: 10, cond: 30 },
  { name: '吹扫排空', temp: 25, duration: 3, cond: 5 },
];

// ---- 随机工具 ----
function rand(base, range, decimals = 2) {
  const v = base + (Math.random() - 0.5) * range;
  const factor = Math.pow(10, decimals);
  return Math.round(v * factor) / factor;
}

// ---- 异常注入状态 ----
let anomalyOverride = null;

function injectAnomaly(type) {
  // type: 'uht_low' | 'uht_high' | 'cip_temp_low' | 'filling_leak' | 'homogenizer_drop' | null(clear)
  anomalyOverride = type;
}

// ---- CIP 状态 ----
let cipStageIdx = 0;
let cipStageProgress = 0; // 0-100%
let cipCycleCount = 0;

// ---- HACCP F₀ 累积 ----
let f0Cumulative = 12.5;

// ---- 主数据生成 ----
function generateSnapshot() {
  const now = new Date().toISOString();

  // ---- UHT 杀菌（核心 CCP）- 严格控制在 137-142℃ ----
  let uhtTemp = rand(139.5, 0.8);          // ℃, CCP 关键限值 ≥137℃
  let holdingTubeTemp = rand(138.8, 0.6);  // ℃, 保温管出口
  let pasteurizationTime = rand(15, 1);    // s, 保温时间 ≥4s

  // F₀ 积分模拟 (正常 12-15)
  f0Cumulative += rand(0.08, 0.04);
  if (f0Cumulative > 18) f0Cumulative = 12 + rand(0, 0.5);
  const f0Value = Math.round(f0Cumulative * 10) / 10;

  // ---- 均质参数 ----
  let homogenizerPressure = rand(18.5, 1.0);   // MPa, 一级均质 20-30 MPa
  let homogenizerTemp = rand(65, 3);            // ℃, 均质温度 60-75℃

  // ---- 灌装参数 ----
  let fillingSpeed = rand(180, 8);             // 瓶/min, 产能 6000-60000 瓶/h
  let fillingLevel = rand(195, 2);             // mm, 灌装液位高度
  let cappingTorque = rand(2.2, 0.2);          // N·m, 封盖扭矩 1.5-3.0 N·m
  let netWeight = rand(502, 2);                // g, 净含量 (500mL 标称)

  // ---- 产品参数 ----
  let productTemp = rand(6.2, 0.5);            // ℃, 冷链成品温度 ≤7℃
  let phRaw = rand(6.75, 0.06);                // pH, 原料乳 pH 6.6-6.8
  let phProduct = rand(6.52, 0.05);            // pH, 成品 pH

  // ---- CIP 参数 ----
  const cipStage = CIP_STAGES[cipStageIdx % CIP_STAGES.length];
  cipStageProgress += rand(3, 1);
  if (cipStageProgress >= 100) {
    cipStageProgress = 0;
    cipStageIdx++;
    if (cipStageIdx >= CIP_STAGES.length) {
      cipStageIdx = 0;
      cipCycleCount++;
    }
  }
  const cipTemp = cipStageIdx < CIP_STAGES.length
    ? rand(CIP_STAGES[cipStageIdx % CIP_STAGES.length].temp, 3)
    : rand(25, 2);
  const cipConductivity = cipStageIdx < CIP_STAGES.length
    ? rand(CIP_STAGES[cipStageIdx % CIP_STAGES.length].cond * (0.8 + Math.random() * 0.4), 100)
    : rand(5, 2);

  // ---- 异常注入 ----
  if (anomalyOverride === 'uht_low') {
    uhtTemp = rand(136.2, 0.5);              // 低于 CCP 限值 137℃ → 回流阀切换
    holdingTubeTemp = rand(135.5, 0.5);
    f0Cumulative -= 0.2;
  } else if (anomalyOverride === 'uht_high') {
    uhtTemp = rand(143, 1);                  // 超 SP +1.5℃ → Major 报警
    holdingTubeTemp = rand(142, 0.8);
  } else if (anomalyOverride === 'cip_temp_low') {
    cipTemp = rand(58, 3);                   // 碱洗温度 < 75℃ → 清洗失败风险
  } else if (anomalyOverride === 'filling_leak') {
    cappingTorque = rand(1.0, 0.2);          // 扭矩 < 1.2 N·m → 封盖泄漏
    fillingLevel = rand(188, 2);
  } else if (anomalyOverride === 'homogenizer_drop') {
    homogenizerPressure = rand(8, 1.5);      // 压力骤降 → 均质失效
  }

  // ---- 生产线状态 ----
  const lineStatus = anomalyOverride === 'uht_low' ? '回流中' : '运行';
  const cipPhaseName = CIP_STAGES[cipStageIdx % CIP_STAGES.length]?.name || '待机';
  const cipStatus = cipTemp < 70 && cipPhaseName === '碱洗' ? '温度不足' : cipPhaseName;

  // ---- 剔除率统计 ----
  const rejectionRate = anomalyOverride === 'filling_leak' ? rand(3.5, 0.5) : rand(0.5, 0.3);

  return {
    timestamp: now,
    tags: {
      // ---- HACCP CCP: UHT 杀菌 ----
      uht_temp: { value: uhtTemp, unit: '℃', status: uhtTemp < 137 ? 'critical' : uhtTemp > 141 ? 'alarm' : 'normal' },
      pasteurization_temp: { value: uhtTemp, unit: '℃', status: 'normal' },
      pasteurization_time: { value: pasteurizationTime, unit: 's', status: pasteurizationTime < 4 ? 'critical' : 'normal' },
      holding_tube_temp: { value: holdingTubeTemp, unit: '℃', status: holdingTubeTemp < 137 ? 'critical' : 'normal' },
      f0_value: { value: f0Value, unit: 'F₀', status: f0Value < 6 ? 'critical' : f0Value < 10 ? 'warning' : 'normal' },

      // ---- 均质 ----
      homogenizer_pressure: { value: homogenizerPressure, unit: 'MPa', status: homogenizerPressure < 12 ? 'alarm' : 'normal' },
      homogenizer_temp: { value: homogenizerTemp, unit: '℃', status: homogenizerTemp < 60 || homogenizerTemp > 75 ? 'warning' : 'normal' },

      // ---- 灌装 ----
      filling_line_speed: { value: Math.round(fillingSpeed), unit: '瓶/min', status: 'normal' },
      filling_level: { value: fillingLevel, unit: 'mm', status: Math.abs(fillingLevel - 195) > 5 ? 'alarm' : 'normal' },
      filling_line_status: { value: lineStatus, unit: '', status: lineStatus === '回流中' ? 'alarm' : 'normal' },
      capping_torque: { value: cappingTorque, unit: 'N·m', status: cappingTorque < 1.2 || cappingTorque > 3.5 ? 'alarm' : 'normal' },
      net_weight: { value: Math.round(netWeight), unit: 'g', status: netWeight < 498 ? 'alarm' : 'normal' },
      rejection_rate: { value: Math.round(rejectionRate * 10) / 10, unit: '%', status: rejectionRate > 2 ? 'warning' : 'normal' },

      // ---- 温度链 ----
      raw_milk_temp: { value: rand(4.5, 0.5), unit: '℃', status: 'normal' },
      raw_milk_flow: { value: rand(25, 2), unit: 'm³/h', status: 'normal' },
      buffer_tank_level: { value: rand(68.5, 4), unit: '%', status: 'normal' },
      product_temp: { value: productTemp, unit: '℃', status: productTemp > 7 ? 'alarm' : 'normal' },

      // ---- pH 监控 ----
      ph_raw: { value: phRaw, unit: 'pH', status: phRaw < 6.5 || phRaw > 6.9 ? 'warning' : 'normal' },
      ph_product: { value: phProduct, unit: 'pH', status: phProduct < 6.3 || phProduct > 6.7 ? 'warning' : 'normal' },

      // ---- CIP 清洗 ----
      cip_phase: { value: cipStatus, unit: '', status: cipStatus === '温度不足' ? 'alarm' : 'normal' },
      cip_temp: { value: cipTemp, unit: '℃', status: cipTemp < 70 && cipPhaseName === '碱洗' ? 'alarm' : 'normal' },
      cip_conductivity: { value: Math.round(cipConductivity), unit: 'μS/cm', status: cipConductivity > 80 && cipPhaseName === '最终冲洗' ? 'alarm' : 'normal' },
      cip_caustic_conc: { value: rand(1.5, 0.2), unit: '%', status: 'normal' },
      cip_progress: { value: Math.round(cipStageProgress), unit: '%', status: 'normal' },
    }
  };
}

// ---- 生成历史数据序列 ----
function generateHistory(pointCount = 120, intervalSec = 5) {
  const history = [];
  const now = Date.now();

  for (let i = 0; i < pointCount; i++) {
    const ts = new Date(now - (pointCount - 1 - i) * intervalSec * 1000).toISOString();
    const snap = generateSnapshot();
    snap.timestamp = ts;
    history.push({
      timestamp: ts,
      values: Object.fromEntries(
        Object.entries(snap.tags).map(([k, v]) => [k, typeof v.value === 'number' ? v.value : v.value])
      )
    });
  }

  return history;
}

module.exports = {
  generateSnapshot,
  generateHistory,
  injectAnomaly,
  CIP_STAGES,
};
