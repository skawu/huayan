# PG-01 配电监控

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-30

## 场景说明

Power distribution monitoring for 10kV/35kV distribution networks. Covers the medium-voltage distribution system from substation to end users.

## 最小工程结构

```text
distribution-monitoring/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 主要设备

| 设备类别 | 型号/系列 | 参数 | 说明 |
|----------|-----------|------|------|
| 10kV 开关柜 | KYN系列 (铠装移开式) | 12kV, 630-3150A | 中置式, 手车可移开 |
| 10kV 开关柜 | XGN系列 (固定式) | 12kV, 630-3150A | 箱型固定式 |
| 35kV 开关柜 | KYN61系列 | 40.5kV, 630-3150A | 铠装移开式 |
| 真空断路器 | VS1系列 | 12kV, 630-3150A, 25/31.5/40kA | 手车式 |
| 负荷开关 | FN系列 | 12kV, 630A | SF6/真空 |
| 变压器 (配电) | SCB10/SCB13 | 干式, 315-2500kVA | 环氧浇注/敞开式 |
| 电流互感器 | LZZBJ9-10/12 | 0-3000A, 0.2S/0.5/5P20 | 浇注式 |
| 电压互感器 | JDZ(J)-10/12 | 10kV/√3 / 100V/√3 | 浇注式 |
| 微机保护装置 | SPD系列/NSP系列 | 三段过流/零序/重合闸 | 综合保护测控 |
| 低压配电柜 | MNS/GGD/GCS | 400V, 630-4000A | 抽屉式/固定式 |
| 电容器柜 | 自动无功补偿 | 补偿容量 100-1200kvar | 分组自动投切 |
| 环网柜 (RMU) | 户外 SF6全绝缘 | 12kV, 630A | 共箱式, 充气柜 |

## 传感器与数据采集

| 参数 | 传感器 | 量程 | 输出 |
|------|--------|------|------|
| 母线电压 (三相) | PT (电压互感器) | 0-12kV/√3×3 | 4-20mA (经变送器) |
| 馈线电流 (三相) | CT (电流互感器) | 0-3000A×3 | 4-20mA |
| 有功功率 | 功率变送器/智能仪表 | 0-10MW | 4-20mA / RS485 |
| 无功功率 | 功率变送器 | 0-5Mvar | 4-20mA / RS485 |
| 功率因数 | 功率因数变送器 | -1.0~1.0 | 4-20mA |
| 电度 | 智能电表 | — | RS485 Modbus / DL/T645 |
| 频率 | 频率变送器 | 45-55Hz | 4-20mA |
| 变压器温度 | PT100 + 温控器 | -20~200℃ | 4-20mA / RS485 |
| 变压器档位 | 有载调压控制器 | 1-17档 | RS485 |
| 开关状态 | 辅助触点 + 位置传感器 | ON/OFF | DI (干接点) |
| 剩余电流 | 剩余电流互感器 | 0-3000mA | 4-20mA |
| 谐波含量 | 谐波分析仪 | 0-100% THD | RS485 |

## 控制逻辑

| 功能 | 逻辑描述 | 触发条件 |
|------|----------|----------|
| 三段过流保护 | 电流 > 整定值分段延时跳闸 | I > Iset (I/II/III段) |
| 速断保护 | 短路电流瞬时跳闸 | I >> Iset |
| 零序保护 | 接地故障检测跳闸 | 3I0 > 整定值 |
| 过压保护 | 母线电压持续偏高跳闸 | U > Uset |
| 欠压保护 | 母线电压持续偏低跳闸 | U < Uset |
| 重合闸 | 瞬时故障后自动恢复供电 | 跳闸后延时 N 秒 |
| 备自投 (BZT) | 主供失压→自动切换至备供 | 主供电压 < 70%Un |
| 电容器自动投切 | 功率因数自动调节 | cosφ < 0.95 投入, cosφ > 0.98 切除 |
| 变压器经济运行 | 根据负荷自动投切变压器 | 负载率 < 阈值 切换 |
| 开关遥控 | 远程分合闸 (须确认无人作业) | 人工指令 |
| 五防闭锁 | 防止误分合断路器/带负荷拉刀闸/带地线合闸等 | 联锁条件不满足 |

## 通信协议

| 设备 | 协议 | 接口 |
|------|------|------|
| 微机保护装置 | RS485 Modbus RTU / IEC 60870-5-103 | RS485 / 以太网 |
| 智能电表 | RS485 DL/T645 / Modbus | RS485 |
| 开关柜综合测控 | RS485 Modbus | RS485 |
| 变压器温控器 | RS485 Modbus | RS485 |
| 有载调压控制器 | RS485 Modbus | RS485 |
| 谐波分析仪 | RS485 Modbus | RS485 |
| 数据集中器 → 调度 | IEC 60870-5-104 / Modbus TCP | 以太网 |
| 智能变电站 | IEC 61850 (GOOSE/SV) | 以太网 |

## 告警阈值

| 参数 | 预警 | 告警 | 动作 |
|------|------|------|------|
| 母线过压 | >110% Un | >120% Un | 告警 / 跳闸 |
| 母线欠压 | <85% Un | <70% Un | 跳闸 |
| 过流 | >80% 整定 | >100% 整定 | 告警 / 跳闸 |
| 变压器温度 | >85℃ | >130℃ | 告警 / 跳闸 |
| 功率因数 | <0.85 | <0.75 | 投电容器 |
| 谐波 THD | >5% | >8% | 滤波装置投入 |
| 频率偏差 | ±0.2Hz | ±0.5Hz | 告警 / 低频减载 |

## 视频监控

| 区域 | 监测内容 |
|------|----------|
| 开关柜室 | 柜面指示灯 / 仪表远程确认 |
| 变压器室 | 温度 / 漏油 / 放电声 |
| 电缆沟 | 积水 / 火灾 |

## 页面边界定义

| 页面 | 说明 |
|------|------|
| 配电一次接线图 | KYN型开关柜一次接线图，显示所有馈线、母线分段、进出线开关 |
| 馈线监控 | 各馈线电压(Ua/Ub/Uc)、电流(Ia/Ib/Ic)、有功/无功功率、功率因数、断路器状态 (分/合/故障)、手车位置 (工作/试验/退出) |
| 变压器监控 | 变压器三相温度、铁芯温度、档位、负载率、风扇状态 |
| 告警汇总 | 过流/速断/零序/过压/欠压/温度/功率因数/谐波/频率偏差告警列表，含发生时间与确认状态 |

Layout: distribution one-line diagram
- Main: KYN-type switchgear one-line with all feeders shown
- Each feeder: voltage, current, power, breaker status
- Bottom: alarm summary

## 点位清单

### 母线 (Bus)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| bus_I_Ua | double | I段母线 A相电压 (kV) |
| bus_I_Ub | double | I段母线 B相电压 (kV) |
| bus_I_Uc | double | I段母线 C相电压 (kV) |
| bus_I_freq | double | I段母线频率 (Hz) |
| bus_II_Ua | double | II段母线 A相电压 (kV) |
| bus_II_Ub | double | II段母线 B相电压 (kV) |
| bus_II_Uc | double | II段母线 C相电压 (kV) |
| bus_II_freq | double | II段母线频率 (Hz) |
| bus_tie_breaker | string | 母线分段断路器状态 |
| bus_tie_handle | string | 母线分段手车位置 |

### 馈线 (Feeder)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| feeder_N_Ia | double | 馈线N A相电流 (A) |
| feeder_N_Ib | double | 馈线N B相电流 (A) |
| feeder_N_Ic | double | 馈线N C相电流 (A) |
| feeder_N_P | double | 馈线N 有功功率 (kW) |
| feeder_N_Q | double | 馈线N 无功功率 (kvar) |
| feeder_N_cosPhi | double | 馈线N 功率因数 |
| feeder_N_breaker | string | 馈线N 断路器状态 (合/分/故障) |
| feeder_N_handle | string | 馈线N 手车位置 (工作/试验/退出) |
| feeder_N_earthSwitch | string | 馈线N 接地刀闸 (合/分) |
| feeder_N_energy | double | 馈线N 有功电度 (kWh) |

### 进线 (Incoming)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| incoming_N_Ia | double | 进线N A相电流 (A) |
| incoming_N_Ib | double | 进线N B相电流 (A) |
| incoming_N_Ic | double | 进线N C相电流 (A) |
| incoming_N_P | double | 进线N 有功功率 (kW) |
| incoming_N_Q | double | 进线N 无功功率 (kvar) |
| incoming_N_cosPhi | double | 进线N 功率因数 |
| incoming_N_breaker | string | 进线N 断路器状态 |
| incoming_N_handle | string | 进线N 手车位置 |
| incoming_N_bztReady | bool | 进线N 备自投就绪 |
| incoming_N_bztActive | bool | 进线N 备自投动作中 |

### 变压器 (Transformer)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| tx_N_tempA | double | 变压器N A相绕组温度 (℃) |
| tx_N_tempB | double | 变压器N B相绕组温度 (℃) |
| tx_N_tempC | double | 变压器N C相绕组温度 (℃) |
| tx_N_tempCore | double | 变压器N 铁芯温度 (℃) |
| tx_N_tap | int | 变压器N 分接开关档位 (1-17) |
| tx_N_loadRate | double | 变压器N 负载率 (%) |
| tx_N_fanRunning | bool | 变压器N 风机运行 |
| tx_N_alarmTemp | bool | 变压器N 超温告警 |
| tx_N_tripTemp | bool | 变压器N 超温跳闸 |

### 电容器 (Capacitor Bank)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| cap_N_breaker | string | 电容器组N 断路器状态 |
| cap_N_Q | double | 电容器组N 无功出力 (kvar) |
| cap_N_autoMode | bool | 电容器组N 自动投切模式 |

### 保护与告警 (Protection & Alarm)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| prot_overCurrent_I | bool | 过流 I段动作 |
| prot_overCurrent_II | bool | 过流 II段动作 |
| prot_overCurrent_III | bool | 过流 III段动作 |
| prot_instantTrip | bool | 速断动作 |
| prot_zeroSeq | bool | 零序保护动作 |
| prot_overVoltage | bool | 过压动作 |
| prot_underVoltage | bool | 欠压动作 |
| prot_reclose | bool | 重合闸动作 |
| prot_recloseLockout | bool | 重合闸闭锁 |
| alarm_busOverVoltage | bool | 母线过压告警 |
| alarm_busUnderVoltage | bool | 母线欠压告警 |
| alarm_earthFault | bool | 接地故障告警 |
| alarm_controlLoopBreak | bool | 控制回路断线 |
| alarm_energyPulseFailure | bool | 电度脉冲异常 |
| alarm_bztAction | bool | 备自投动作告警 |

### 电能质量 (Power Quality)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| pq_thd_U | double | 电压总谐波畸变率 (%) |
| pq_thd_I | double | 电流总谐波畸变率 (%) |
| pq_harm_U3 | double | 3次谐波电压含有率 (%) |
| pq_harm_U5 | double | 5次谐波电压含有率 (%) |
| pq_harm_U7 | double | 7次谐波电压含有率 (%) |
| pq_unbalance_U | double | 三相电压不平衡度 (%) |
| pq_unbalance_I | double | 三相电流不平衡度 (%) |

### 环境 (Environment)

| tag 名 | 类型 | 说明 |
|--------|------|------|
| env_switchRoomTemp | double | 开关柜室温度 (℃) |
| env_switchRoomHumidity | double | 开关柜室湿度 (%) |
| env_txRoomTemp | double | 变压器室温度 (℃) |
| env_cableTrenchWaterLevel | double | 电缆沟水位 (m) |
| env_cableTrenchFire | bool | 电缆沟火警 |
| env_sf6Density | double | SF6 气体密度 (仅环网柜) |

## 标准引用

| 标准 | 说明 |
|------|------|
| GB/T 14285-2006 | 继电保护和安全自动装置技术规程 |
| DL/T 860 (IEC 61850) | 变电站通信网络和系统 |
| DL/T 634.5104 (IEC 60870-5-104) | 远动设备及系统 第5-104部分：传输规约 |
| DL/T 645 | 多功能电能表通信协议 |
| Q/GDW | 国家电网公司企业标准 |
