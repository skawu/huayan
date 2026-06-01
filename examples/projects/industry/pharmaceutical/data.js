/**
 * 制药行业 (Pharmaceutical) Mock Data Service
 * 场景: PH-01 原料药合成监控
 * 标签对齐: pharmaceutical-monitoring.hy
 * 值域对齐: README §4 传感器与仪表 / §16 告警阈值体系
 *
 * 数据策略:
 * - 正常模式下参数在工艺范围内随机波动
 * - 支持 injectAnomaly() 注入超限/偏差工况用于测试
 * - 批次状态按 ISA-88 阶段自动推进
 */

// ---- 批次阶段序列 ----
const BATCH_STAGES = [
  { step: '投料确认', progressMin: 0, progressMax: 5 },
  { step: '升温溶解', progressMin: 5, progressMax: 15 },
  { step: '滴加反应', progressMin: 15, progressMax: 50 },
  { step: '反应保温', progressMin: 50, progressMax: 70 },
  { step: '冷却结晶', progressMin: 70, progressMax: 85 },
  { step: '离心分离', progressMin: 85, progressMax: 95 },
  { step: '干燥包装', progressMin: 95, progressMax: 100 },
];

function pickStage(progress) {
  for (let i = BATCH_STAGES.length - 1; i >= 0; i--) {
    if (progress >= BATCH_STAGES[i].progressMin) return BATCH_STAGES[i];
  }
  return BATCH_STAGES[0];
}

// ---- 随机工具 ----
function rand(base, range, decimals = 2) {
  const v = base + (Math.random() - 0.5) * range;
  const factor = Math.pow(10, decimals);
  return Math.round(v * factor) / factor;
}

function randInt(base, range) {
  return Math.round(base + (Math.random() - 0.5) * range);
}

// ---- 异常注入状态 ----
let anomalyOverride = null;

function injectAnomaly(type) {
  // type: 'temp_high' | 'pressure_high' | 'ph_off' | 'cip_fail' | 'batch_stall' | null(clear)
  anomalyOverride = type;
}

// ---- 批次状态 ----
let batchProgress = 55;
let batchCycle = 0;

// ---- 主数据生成 ----
function generateSnapshot() {
  const now = new Date().toISOString();

  // 批次进度推进（模拟时间流动）
  batchProgress += rand(0.3, 0.5);
  if (batchProgress >= 100) {
    batchProgress = 0;
    batchCycle++;
  }
  const currentStage = pickStage(batchProgress);

  // ---- 反应参数（正常范围） ----
  let reactorTemp = rand(82.5, 2.0);        // ℃, 正常 SP±2℃, 量程 -50~300℃
  let reactorPressure = rand(0.38, 0.06);   // MPa, 正常 0~0.8 MPa
  let stirrerSpeed = rand(150, 10);         // rpm, 量程 0~300 rpm
  let jacketTemp = rand(125, 5);            // ℃, 量程 -20~200℃
  let pH = rand(6.85, 0.1);                // pH, 量程 0-14
  let cipStatus = '待机';
  let cipTemp = rand(25, 3);
  let cleanroomPressDiff = rand(15, 3);     // Pa, D级≥+10Pa
  let cleanroomTemp = rand(22, 2);          // ℃, 18-26℃
  let cleanroomHumidity = rand(50, 5);      // %RH, 45-65%

  // ---- 异常注入 ----
  if (anomalyOverride === 'temp_high') {
    reactorTemp = rand(87, 1.5);            // 超行动限 (>85℃), 触发偏差
    reactorPressure = rand(0.65, 0.05);
  } else if (anomalyOverride === 'pressure_high') {
    reactorPressure = rand(0.85, 0.05);     // 超警戒 (>0.8 MPa)
    reactorTemp = rand(84, 1);
  } else if (anomalyOverride === 'ph_off') {
    pH = rand(7.8, 0.2);                    // pH 偏离正常范围
  } else if (anomalyOverride === 'cip_fail') {
    cipStatus = '报警-温度不足';
    cipTemp = rand(62, 3);                  // CIP 温度低于 75℃ 阈值
  } else if (anomalyOverride === 'batch_stall') {
    batchProgress = Math.max(batchProgress - 0.1, currentStage.progressMin);
  }

  // ---- CIP 阶段轮转 ----
  const cipPhases = ['待机', '预冲洗', '碱洗', '中间冲洗', '酸洗', '最终冲洗', '完成'];
  const cipPhaseIdx = Math.floor(Math.random() * 7);
  if (cipPhaseIdx > 0 && cipPhaseIdx < 6) {
    cipStatus = cipPhases[cipPhaseIdx];
    cipTemp = cipPhaseIdx === 2 ? rand(80, 4) : cipPhaseIdx === 4 ? rand(70, 3) : rand(45, 10);
  }

  return {
    timestamp: now,
    tags: {
      // ---- 反应参数 ----
      api_reactor_temp: { value: reactorTemp, unit: '℃', status: reactorTemp > 85 ? 'alarm' : 'normal' },
      api_reactor_pressure: { value: reactorPressure, unit: 'MPa', status: reactorPressure > 0.8 ? 'alarm' : 'normal' },
      api_stirrer_speed: { value: stirrerSpeed, unit: 'rpm', status: 'normal' },
      api_jacket_temp: { value: jacketTemp, unit: '℃', status: 'normal' },
      api_ph: { value: pH, unit: 'pH', status: pH > 7.5 || pH < 6.2 ? 'warning' : 'normal' },
      api_reactor_level: { value: rand(55, 8), unit: '%', status: 'normal' },
      api_reflux_temp: { value: rand(65, 4), unit: '℃', status: 'normal' },
      api_feed_rate: { value: rand(250, 20), unit: 'kg/h', status: 'normal' },
      api_feed_cumulative: { value: rand(1850, 50), unit: 'kg', status: 'normal' },

      // ---- 离心机 ----
      centrifuge_speed: { value: rand(1200, 50), unit: 'rpm', status: 'normal' },
      centrifuge_vibration: { value: rand(3.2, 0.4), unit: 'mm/s', status: 'normal' },

      // ---- 批次信息 ----
      batch_name: { value: `API-B2026-${String(52 + batchCycle).padStart(4, '0')}`, unit: '', status: 'normal' },
      batch_step: { value: currentStage.step, unit: '', status: 'normal' },
      batch_progress: { value: Math.round(batchProgress * 10) / 10, unit: '%', status: 'normal' },
      batch_status: { value: '运行中', unit: '', status: 'normal' },

      // ---- CPP 合规 ----
      cpp_temp_status: { value: reactorTemp > 85 ? '超限' : '正常', unit: '', status: reactorTemp > 85 ? 'alarm' : 'normal' },
      cpp_pressure_status: { value: reactorPressure > 0.8 ? '超限' : '正常', unit: '', status: reactorPressure > 0.8 ? 'alarm' : 'normal' },

      // ---- CIP 清洗 ----
      cip_status: { value: cipStatus, unit: '', status: cipStatus.includes('报警') ? 'alarm' : 'normal' },
      cip_temp: { value: cipTemp, unit: '℃', status: cipTemp < 75 && cipStatus.includes('碱洗') ? 'warning' : 'normal' },

      // ---- 洁净环境 ----
      cleanroom_press_diff: { value: cleanroomPressDiff, unit: 'Pa', status: cleanroomPressDiff < 10 ? 'alarm' : 'normal' },
      cleanroom_temp: { value: cleanroomTemp, unit: '℃', status: cleanroomTemp > 26 || cleanroomTemp < 18 ? 'warning' : 'normal' },
      cleanroom_humidity: { value: cleanroomHumidity, unit: '%RH', status: cleanroomHumidity > 65 || cleanroomHumidity < 45 ? 'warning' : 'normal' },
    }
  };
}

// ---- 生成历史数据序列 ----
function generateHistory(pointCount = 120, intervalSec = 5) {
  const history = [];
  const now = Date.now();
  // 保存并重置进度
  const savedProgress = batchProgress;
  batchProgress = 55;

  for (let i = 0; i < pointCount; i++) {
    const ts = new Date(now - (pointCount - 1 - i) * intervalSec * 1000).toISOString();
    const snap = generateSnapshot();
    snap.timestamp = ts;
    // 只保留数值，便于趋势渲染
    history.push({
      timestamp: ts,
      values: Object.fromEntries(
        Object.entries(snap.tags).map(([k, v]) => [k, typeof v.value === 'number' ? v.value : v.value])
      )
    });
  }

  batchProgress = savedProgress;
  return history;
}

module.exports = {
  generateSnapshot,
  generateHistory,
  injectAnomaly,
  BATCH_STAGES,
};
