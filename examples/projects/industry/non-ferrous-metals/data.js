/**
 * 有色金属冶炼行业 (Non-Ferrous Metals) Mock Data Service
 * 场景: NF-01 预焙阳极电解槽监控 (铝冶炼) + NF-02 铜冶炼
 * 标签对齐: non-ferrous-metals-monitoring.hy
 * 值域对齐: README §8 告警阈值体系 / §5 传感器与检测
 *
 * 数据策略:
 * - 铝电解: 槽电压 4.0-4.5V, 系列电流 200-600kA, 电解质温度 950-970℃
 * - 阳极效应检测: 电压突升 >8V → 效应状态翻转
 * - 铜冶炼: 闪速熔炼 1200-1300℃, 转炉吹炼温度联动
 * - 氟化物排放 GB 25465 ≤0.5 mg/Nm³ 对标
 * - 支持 injectAnomaly() 注入效应/漏槽/排放超标/整流故障工况
 */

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
  // type: 'anode_effect' | 'pot_leak' | 'fluoride_超标' | 'rectifier_fault' | 'copper_temp_high' | null(clear)
  anomalyOverride = type;
}

// ---- 阳极效应状态机 ----
let inAnodeEffect = false;
let effectDuration = 0;
let effectCount = 0;

// ---- 主数据生成 ----
function generateSnapshot() {
  const now = new Date().toISOString();

  // =============================================
  //  铝电解 (Aluminum Electrolysis)
  // =============================================

  // ---- 槽电压 (正常 4.0-4.5V) ----
  let cellVoltage = rand(4.15, 0.08);        // V, 量程 0-5V DC
  let cellCurrent = rand(320, 3);            // kA, 系列电流 200-600 kA

  // ---- 电解质参数 ----
  let bathTemp = rand(960, 5);               // ℃, 950-970℃
  let bathLevel = rand(18, 1.5);             // cm, 电解质水平
  let aluminumLevel = rand(22, 1.5);         // cm, 铝液水平
  let molecularRatio = rand(2.5, 0.08);     // NaF/AlF₃ 分子比 2.2-2.8
  let aluminaConc = rand(2.5, 0.4);          // %, 氧化铝浓度 1.5-3.5%

  // ---- 下料器 ----
  let feederRate = rand(2.5, 0.2);           // kg/min, 下料速率
  let feederStatus = '运行';

  // ---- 阳极效应 ----
  let aeVoltage = 0;
  // 随机触发效应 (约 2% 概率每次快照)
  if (!inAnodeEffect && Math.random() < 0.02 && !anomalyOverride) {
    inAnodeEffect = true;
    effectDuration = 0;
    effectCount++;
  }
  if (inAnodeEffect) {
    effectDuration += 5; // 每次快照间隔约 5s
    aeVoltage = rand(35, 8);               // 效应电压 >8V
    cellVoltage = rand(4.8, 0.15);         // 槽电压上漂
    // 效应持续 >60s 自动熄灭
    if (effectDuration > 60) {
      inAnodeEffect = false;
      aeVoltage = 0;
    }
  }

  // ---- 母线温度 ----
  let busbarTemp = rand(85, 5);              // ℃, 阳极母线温度

  // ---- 冷却水 ----
  let coolingWaterTemp = rand(45, 3);        // ℃, 冷却水温

  // ---- KPI ----
  let currentEfficiency = rand(93.5, 0.8);   // %, 电流效率 93-96%
  let dcPowerConsumption = rand(13200, 200); // kWh/t, 直流电耗 12500-13500

  // ---- 产量 ----
  let cumProduction = rand(1250, 10);        // t, 累计产量

  // =============================================
  //  铜冶炼 (Copper Smelting)
  // =============================================
  let flashFurnaceTemp = rand(1250, 20);     // ℃, 闪速熔炼 1200-1300℃
  let converterTemp = rand(1200, 15);        // ℃, 转炉吹炼 1150-1250℃
  let anodeFurnaceTemp = rand(1200, 10);     // ℃, 阳极炉精炼
  let copperMattGrade = rand(55, 3);         // %, 冰铜品位 Cu 45-70%
  let so2Conc = rand(12, 1.5);              // %, 制酸入口 SO₂ 8-15%

  // =============================================
  //  环保排放
  // =============================================
  let fluorideEmission = rand(0.35, 0.1);   // mg/Nm³, GB 25465 ≤0.5 mg/Nm³
  let hfWorkshop = rand(0.5, 0.15);          // mg/Nm³, 车间 HF ≤1.0 mg/Nm³
  let stackDust = rand(6, 2);                // mg/Nm³, 颗粒物 ≤10 mg/Nm³

  // ---- 异常注入 ----
  if (anomalyOverride === 'anode_effect') {
    inAnodeEffect = true;
    effectDuration += 10;
    aeVoltage = rand(45, 5);
    cellVoltage = rand(5.2, 0.2);
    aluminaConc = rand(1.0, 0.2);           // 氧化铝浓度过低引发效应
  } else if (anomalyOverride === 'pot_leak') {
    busbarTemp = rand(120, 5);              // 母线超温 → 漏槽前兆
    bathTemp = rand(990, 5);                // 电解质超温
    coolingWaterTemp = rand(65, 3);         // 冷却水温异常升高
  } else if (anomalyOverride === 'fluoride_超标') {
    fluorideEmission = rand(0.8, 0.15);     // 超过 0.5 mg/Nm³ 限值
    hfWorkshop = rand(1.5, 0.2);            // 车间 HF 超职业卫生限值
  } else if (anomalyOverride === 'rectifier_fault') {
    cellCurrent = rand(280, 8);             // 系列电流下降 ~12%
    dcPowerConsumption = rand(14000, 300);
  } else if (anomalyOverride === 'copper_temp_high') {
    flashFurnaceTemp = rand(1350, 15);      // 超过 1350℃ HH 限值
    converterTemp = rand(1300, 10);
    so2Conc = rand(16, 1);
  }

  // ---- 电解槽状态 ----
  const potStatus = inAnodeEffect ? '效应' : (anomalyOverride === 'pot_leak' ? '漏槽预警' : '正常');
  const anodeEffectActive = inAnodeEffect || anomalyOverride === 'anode_effect';

  // ---- 下料策略阶段 ----
  const feederPhases = ['正常下料', '欠量下料', '过量下料'];
  const feederPhase = feederPhases[Math.floor(Math.random() * 3)];

  return {
    timestamp: now,
    tags: {
      // ======== 铝电解 ========
      // ---- 电参数 ----
      cell_voltage: { value: cellVoltage, unit: 'V', status: cellVoltage > 4.8 ? 'alarm' : cellVoltage > 4.5 ? 'warning' : 'normal' },
      cell_current: { value: cellCurrent, unit: 'kA', status: cellCurrent < 300 ? 'alarm' : 'normal' },
      ae_voltage: { value: aeVoltage, unit: 'V', status: aeVoltage > 8 ? 'critical' : 'normal' },
      anode_effect_active: { value: anodeEffectActive ? '是' : '否', unit: '', status: anodeEffectActive ? 'critical' : 'normal' },
      anode_effect_count: { value: effectCount, unit: '次/槽·日', status: effectCount > 0.3 ? 'warning' : 'normal' },
      anode_effect_duration: { value: Math.round(effectDuration), unit: 's', status: effectDuration > 10 ? 'critical' : 'normal' },

      // ---- 电解质参数 ----
      bath_temp: { value: bathTemp, unit: '℃', status: bathTemp > 980 ? 'alarm' : bathTemp > 970 ? 'warning' : 'normal' },
      bath_level: { value: bathLevel, unit: 'cm', status: 'normal' },
      aluminum_level: { value: aluminumLevel, unit: 'cm', status: 'normal' },
      molecular_ratio: { value: molecularRatio, unit: '', status: molecularRatio > 2.9 ? 'warning' : molecularRatio < 2.2 ? 'warning' : 'normal' },
      alumina_concentration: { value: aluminaConc, unit: '%', status: aluminaConc < 1.5 ? 'alarm' : aluminaConc > 3.5 ? 'warning' : 'normal' },

      // ---- 下料器 ----
      alumina_feeder_status: { value: feederStatus, unit: '', status: 'normal' },
      alumina_feeder_rate: { value: feederRate, unit: 'kg/min', status: 'normal' },
      feeder_phase: { value: feederPhase, unit: '', status: 'normal' },

      // ---- 设备温度 ----
      busbar_temp: { value: busbarTemp, unit: '℃', status: busbarTemp > 100 ? 'alarm' : 'normal' },
      cooling_water_temp: { value: coolingWaterTemp, unit: '℃', status: coolingWaterTemp > 55 ? 'alarm' : 'normal' },

      // ---- KPI ----
      current_efficiency: { value: currentEfficiency, unit: '%', status: currentEfficiency < 92 ? 'warning' : 'normal' },
      specific_energy: { value: dcPowerConsumption, unit: 'kWh/t', status: dcPowerConsumption > 13500 ? 'warning' : 'normal' },
      cum_production: { value: cumProduction, unit: 't', status: 'normal' },
      pot_status: { value: potStatus, unit: '', status: potStatus !== '正常' ? 'alarm' : 'normal' },

      // ======== 铜冶炼 ========
      flash_furnace_temp: { value: flashFurnaceTemp, unit: '℃', status: flashFurnaceTemp > 1350 ? 'critical' : flashFurnaceTemp > 1300 ? 'warning' : 'normal' },
      converter_temp: { value: converterTemp, unit: '℃', status: converterTemp > 1300 ? 'alarm' : 'normal' },
      anode_furnace_temp: { value: anodeFurnaceTemp, unit: '℃', status: anodeFurnaceTemp > 1250 ? 'warning' : 'normal' },
      copper_matt_grade: { value: copperMattGrade, unit: '%', status: 'normal' },
      so2_conc_klin: { value: so2Conc, unit: '%', status: so2Conc > 15 ? 'warning' : 'normal' },

      // ======== 环保排放 ========
      fluoride_emission: { value: fluorideEmission, unit: 'mg/Nm³', status: fluorideEmission > 0.5 ? 'alarm' : 'normal' },
      hf_workshop: { value: hfWorkshop, unit: 'mg/Nm³', status: hfWorkshop > 1.0 ? 'alarm' : 'normal' },
      stack_dust: { value: stackDust, unit: 'mg/Nm³', status: stackDust > 10 ? 'alarm' : 'normal' },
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
};
