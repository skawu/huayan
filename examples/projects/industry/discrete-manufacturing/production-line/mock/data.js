/**
 * DM-01 离散制造产线监控 — Mock 数据服务
 *
 * 数据来源: production-line.hy tag 定义 + README.md 传感器量程
 * 生成策略: 每次调用返回当前时间戳 + 8 个核心 tag 的仿真值
 *
 * 传感器量程参考:
 *   OEE 综合效率: 0–100% (ISO 22400, 典型 78.5)
 *   产出率:       0–50 件/h (节拍 15s 基准, 典型 28.5)
 *   缺陷率:       0–3% (FPY 基准, 典型 1.2)
 *   装配节拍:     20–54 s (瓶颈 ST02=14s, 典型 45)
 *   产线状态:     运行/停止/待料
 *   CNC 状态:     加工中/待机/故障
 *   AGV 位置:     任务区/充电站/工位编号
 *   能耗:         0–500 kWh (多功能电力仪表)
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
      // OEE 综合效率 (%) — 正常 > 65
      oee: {
        value: randomBetween(72.0, 85.0, 1),
        unit: '%',
        quality: 'good'
      },
      // 产出率 (件/h) — 正常 15–40
      throughput_rate: {
        value: randomBetween(22, 36, 1),
        unit: '件/h',
        quality: 'good'
      },
      // 缺陷率 (%) — 正常 < 3
      defect_rate: {
        value: randomBetween(0.5, 2.5, 1),
        unit: '%',
        quality: 'good'
      },
      // 装配节拍 (s) — 设定节拍 15s, 各工位 CT
      assembly_1_cycle_time: {
        value: randomBetween(38, 50, 1),
        unit: 's',
        quality: 'good'
      },
      // 产线 L-01 状态 — 运行/停止
      line_1_status: {
        value: pickRandom(['运行', '运行', '运行', '运行', '待料']),
        unit: '',
        quality: 'good'
      },
      // CNC-01 状态 — 加工中/待机
      cnc_1_status: {
        value: pickRandom(['加工中', '加工中', '加工中', '待机']),
        unit: '',
        quality: 'good'
      },
      // AGV 位置 — 模拟 AGV-01 当前位置
      agv_01_position: {
        value: pickRandom(['料仓A', 'ST01', 'ST02', 'ST03', '成品区', '充电站']),
        unit: '',
        quality: 'good'
      },
      // 能耗 (kWh) — 多功能电力仪表累计
      energy_consumption: {
        value: randomBetween(120, 280, 1),
        unit: 'kWh',
        quality: 'good'
      }
    }
  };
}

module.exports = { generateData };
