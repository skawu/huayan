/**
 * 建材水泥行业 (Cement) Mock Data Service
 * 场景: BM-01 新型干法回转窑监控
 * 标签对齐: cement-production-monitoring.hy
 * 值域对齐: README 告警阈值体系 / 传感器与仪表
 *
 * 数据策略:
 * - 预热器/分解炉/回转窑/篦冷机/水泥磨全链路参数
 * - 多变量耦合：窑温↔窑速↔喂煤量↔NOx 联动
 * - 环保排放（NOx/SO₂/粉尘）GB 4915 对标
 * - 支持 injectAnomaly() 注入超温/结皮/CO超标/排放超标工况
 */

// ---- 随机工具 ----
function rand(base, range, decimals = 1) {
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
  // type: 'kiln_overheat' | 'preheater_plug' | 'co_high' | 'nox_超标' | 'cooler_redriver' | null(clear)
  anomalyOverride = type;
}

// ---- 燃料/原料基准 ----
let coalFeed = 12.5;       // t/h 喂煤量
let rawFeed = 185;         // t/h 生料喂料量

// ---- 主数据生成 ----
function generateSnapshot() {
  const now = new Date().toISOString();

  // ---- 预热器 (C1-C5) ----
  let c1Temp = rand(310, 15);               // ℃, C1出口 280-330℃
  let c5Temp = rand(860, 12);               // ℃, C5出口 850-880℃
  let preheaterDp = rand(4.8, 0.3);         // kPa, 压损 4.5-5.5 kPa

  // ---- 分解炉 ----
  let calcinerTemp = rand(870, 12);          // ℃, 850-900℃
  let calcinerO2 = rand(3.5, 0.8);          // %, O₂ 2-6%

  // ---- 回转窑 ----
  let kilnTempBurning = rand(1450, 20);     // ℃, 烧成带 1450℃
  let kilnInletTemp = rand(1050, 25);       // ℃, 窑尾 950-1150℃
  let kilnMotorCurrent = rand(425, 15);     // A, 主电机电流
  let kilnSpeed = rand(3.8, 0.15);          // r/min, 0.4-5.0 r/min
  let kilnO2 = rand(3.0, 0.6);              // %, 窑尾 O₂ 2-6%
  let kilnCO = rand(0.08, 0.04);           // %, 窑尾 CO <0.5%

  // ---- 篦冷机 ----
  let grateSpeed = rand(12.5, 1.0);         // str/min, 0-50 str/min
  let clinkerTemp = rand(135, 10);           // ℃, 出料温度 <65℃ (标尺)
  let underGratePressure = rand(4.5, 0.5);  // kPa, 篦下压力
  let secondaryAirTemp = rand(1050, 30);    // ℃, 二次风温
  let tertiaryAirTemp = rand(880, 25);      // ℃, 三次风温

  // ---- 水泥磨 ----
  let millPower = rand(2800, 100);           // kW, 2800 kW
  let millOutletTemp = rand(95, 5);          // ℃, 75-120℃
  let millDp = rand(6.5, 0.5);              // kPa, 差压
  let blaine = rand(3800, 50);              // cm²/g, 比表面积

  // ---- 环保排放 ----
  let noxConc = rand(320, 30);              // mg/Nm³, GB 4915 ≤100 mg/Nm³ (超低排放)
  let so2Conc = rand(25, 8);                // mg/Nm³, ≤50 mg/Nm³
  let dustConc = rand(5, 2);                // mg/Nm³, ≤10 mg/Nm³
  let nh3Slip = rand(3, 1);                 // mg/Nm³, ≤8 mg/Nm³
  let baghouseDp = rand(850, 50);           // Pa, 袋收尘器差压 1.5 kPa 报警

  // ---- 产量 ----
  let productionRate = rand(185, 5);        // t/h, 台时产量
  let shiftProduction = randInt(1480, 30);  // t, 本班累计

  // ---- 多变量耦合模拟（窑况联动） ----
  // 窑温偏高 → NOx 升高 → 窑电流增大
  if (kilnTempBurning > 1470) {
    noxConc += 30;
    kilnMotorCurrent += 8;
  }
  // 窑速偏高 → 产量偏高 → 篦冷机热负荷增大
  if (kilnSpeed > 4.0) {
    clinkerTemp += 10;
    grateSpeed += 1;
  }
  // O₂ 偏低 → CO 偏高 (还原气氛)
  if (kilnO2 < 2.0) {
    kilnCO += 0.15;
  }

  // ---- 异常注入 ----
  if (anomalyOverride === 'kiln_overheat') {
    kilnTempBurning = rand(1520, 15);       // 超过 1500℃ HH 限值
    kilnInletTemp = rand(1180, 10);
    noxConc = rand(450, 30);
    calcinerTemp = rand(920, 8);
  } else if (anomalyOverride === 'preheater_plug') {
    c1Temp = rand(350, 10);                // C1 超温 → 预热器堵料前兆
    preheaterDp = rand(5.8, 0.3);          // 压损偏高
    calcinerO2 = rand(1.8, 0.3);           // 通风受阻
  } else if (anomalyOverride === 'co_high') {
    kilnCO = rand(0.7, 0.15);              // CO > 0.5% → 安全联锁触发阈值
    kilnO2 = rand(1.5, 0.3);
  } else if (anomalyOverride === 'nox_超标') {
    noxConc = rand(180, 20);               // 超过 100 mg/Nm³ 超低排放限值
    so2Conc = rand(60, 8);
  } else if (anomalyOverride === 'cooler_redriver') {
    clinkerTemp = rand(160, 8);            // 出料温度过高 → 红河风险
    underGratePressure = rand(7.0, 0.5);
    secondaryAirTemp = rand(1150, 20);
  }

  // ---- 环保状态判定 ----
  const emissionStatus = noxConc > 100 || so2Conc > 50 || dustConc > 10 ? 'alarm' : 'normal';

  // ---- 窑况状态 ----
  const kilnAbnormal = kilnCO > 0.5 || kilnTempBurning > 1500 || kilnO2 < 1.5;
  const kilnStatus = kilnAbnormal ? '异常' : '运行';

  return {
    timestamp: now,
    tags: {
      // ---- 预热器 ----
      preheater_outlet_temp: { value: c1Temp, unit: '℃', status: c1Temp > 330 ? 'warning' : 'normal' },
      preheater_c5_temp: { value: c5Temp, unit: '℃', status: c5Temp > 880 ? 'warning' : 'normal' },
      preheater_dp: { value: preheaterDp, unit: 'kPa', status: preheaterDp > 5.5 ? 'alarm' : 'normal' },

      // ---- 分解炉 ----
      calciner_temp: { value: calcinerTemp, unit: '℃', status: calcinerTemp > 900 ? 'warning' : 'normal' },
      calciner_o2: { value: calcinerO2, unit: '%', status: calcinerO2 < 2 ? 'warning' : calcinerO2 > 6 ? 'warning' : 'normal' },

      // ---- 回转窑 ----
      kiln_temp_burning_zone: { value: kilnTempBurning, unit: '℃', status: kilnTempBurning > 1500 ? 'critical' : kilnTempBurning > 1470 ? 'warning' : 'normal' },
      kiln_inlet_temp: { value: kilnInletTemp, unit: '℃', status: kilnInletTemp > 1150 ? 'warning' : kilnInletTemp < 1000 ? 'warning' : 'normal' },
      kiln_motor_current: { value: kilnMotorCurrent, unit: 'A', status: kilnMotorCurrent > 470 ? 'alarm' : 'normal' },
      kiln_speed: { value: kilnSpeed, unit: 'r/min', status: 'normal' },
      kiln_o2: { value: kilnO2, unit: '%', status: kilnO2 < 2 ? 'warning' : 'normal' },
      kiln_co: { value: kilnCO, unit: '%', status: kilnCO > 0.5 ? 'critical' : kilnCO > 0.3 ? 'warning' : 'normal' },
      kiln_status: { value: kilnStatus, unit: '', status: kilnAbnormal ? 'alarm' : 'normal' },

      // ---- 篦冷机 ----
      cooler_grate_speed: { value: grateSpeed, unit: 'str/min', status: 'normal' },
      clinker_temp: { value: clinkerTemp, unit: '℃', status: clinkerTemp > 150 ? 'alarm' : 'normal' },
      under_grate_pressure: { value: underGratePressure, unit: 'kPa', status: underGratePressure > 6 ? 'warning' : 'normal' },
      secondary_air_temp: { value: secondaryAirTemp, unit: '℃', status: 'normal' },
      tertiary_air_temp: { value: tertiaryAirTemp, unit: '℃', status: 'normal' },

      // ---- 水泥磨 ----
      cement_mill_power: { value: millPower, unit: 'kW', status: 'normal' },
      mill_outlet_temp: { value: millOutletTemp, unit: '℃', status: millOutletTemp > 120 ? 'warning' : 'normal' },
      mill_dp: { value: millDp, unit: 'kPa', status: millDp > 8 ? 'warning' : 'normal' },
      cement_fineness: { value: blaine, unit: 'cm²/g', status: 'normal' },

      // ---- 环保 CEMS ----
      nox_conc: { value: noxConc, unit: 'mg/Nm³', status: noxConc > 100 ? 'alarm' : noxConc > 80 ? 'warning' : 'normal' },
      so2_conc: { value: so2Conc, unit: 'mg/Nm³', status: so2Conc > 50 ? 'alarm' : 'normal' },
      dust_conc: { value: dustConc, unit: 'mg/Nm³', status: dustConc > 10 ? 'alarm' : 'normal' },
      nh3_slip: { value: nh3Slip, unit: 'mg/Nm³', status: nh3Slip > 8 ? 'alarm' : 'normal' },
      baghouse_pressure_drop: { value: baghouseDp, unit: 'Pa', status: baghouseDp > 1500 ? 'alarm' : baghouseDp > 1200 ? 'warning' : 'normal' },
      emission_status: { value: emissionStatus === 'alarm' ? '超标' : '达标', unit: '', status: emissionStatus },

      // ---- 产量 ----
      production_rate: { value: productionRate, unit: 't/h', status: 'normal' },
      shift_production: { value: shiftProduction, unit: 't', status: 'normal' },

      // ---- 燃料 ----
      coal_feed_rate: { value: rand(coalFeed, 0.5), unit: 't/h', status: 'normal' },
      raw_feed_rate: { value: rand(rawFeed, 3), unit: 't/h', status: 'normal' },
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
