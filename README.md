# SKY20 · nice!nano v2 的 ZMK 配置

依据 `Schematic_蓝牙键盘_2026-12-26.pdf`（立创 EDA，日期 2026-11-29）整理。
这是 ZMK 官方 **unified-zmk-config-template** 的目录结构（配置仓库 + shield 模块合一），
锁定 ZMK `v0.3`。

## 1. 从原理图读出的硬件

### 1.1 按键矩阵（20 键，4 行 × 5 列，带二极管）

| 行 \ 列 | COL0 | COL1 | COL2 | COL3 | COL4 |
|---|---|---|---|---|---|
| ROW0 | K1 | K2 | K3 | K4 | K5 |
| ROW1 | K6 | K7 | K8 | K9 | K10 |
| ROW2 | K11 | K12 | K13 | K14 | K15 |
| ROW3 | K16 | K17 | K18 | K19 | K20 |

（每颗按键 K 的符号内含一个 WS2812：脚 1=VDD、2=DOUT、3=GND、4=DIN、5=COL、6=ROW；
 二极管 Dn 阳极接按键 ROW 脚、阴极接 ROWx 总线。）

### 1.2 引脚映射（nice_nano v2 模块符号 U1）

| 功能 | nRF 引脚 | nice!nano 脚号 | 备注 |
|---|---|---|---|
| ROW0 | P0.22 | 19 | 输入，内部下拉 |
| ROW1 | P0.29 | 7 | 输入，内部下拉 |
| ROW2 | P1.15 | 9 | 输入，内部下拉 |
| ROW3 | P0.02 | 8 | 输入，内部下拉（低频 I/O） |
| COL0 | P1.00 | 17 | 输出 |
| COL1 | P0.10 | 12 | 输出（默认 NFC2，已在 overlay 里用 UICR 关闭 NFC） |
| COL2 | P1.11 | 11 | 输出 |
| COL3 | P0.09 | 13 | 输出（默认 NFC1，已在 overlay 里用 UICR 关闭 NFC） |
| COL4 | P0.31 | 6 | 输出（低频 I/O） |
| RGB 数据 | P1.06 | 14 | 网络名 `RGB` → K1 DIN |

二极管方向：COL → 开关 → 二极管（阳极→阴极）→ ROW，故 `diode-direction = "col2row"`。

### 1.3 WS2812 灯链

- 20 颗串联：`RGB(P1.06)` → K1 → K2 → … → K20 → 悬空。
- 每颗旁边有 100 nF（C1–C20），VDD 接网络 `VDD`。
- 灯具供电：电池 `VBAT` → 开关 SW1 控制 Q1(AO3401A) → `VIN` → MT3608 升压 → `VDD`。
  反馈 R1=91 kΩ / R2=15 kΩ，MT3608 基准 0.6 V，输出约 **4.24 V**。
- 数据电平：MCU 3.3 V 输出 vs 灯珠 4.24 V 供电，高电平阈值 0.7×4.24 ≈ 2.97 V < 3.3 V，**可直驱，无需电平转换**。

### 1.4 nice!nano 的供电连接

- U1 脚 1 `B+` ← 网络 `VIN`（电池经开关后的电压），由 nice!nano 板载充电/稳压电路给 nRF52840 供电；
- U1 脚 10 `VBUS`（符号未画出，板内部已接 USB-C）、脚 12/13 D± 由板载 USB-C 直接处理；
- U1 脚 2 `RAW`、4 `RST`、5 `VCC` 在原理图上悬空，属正常（`B+` 已供电；VCC 是输出脚）。
- 电池接在 nice!nano 的 B+ 上，充电由 nice!nano 板载充电芯片完成。**使用时 SW1 必须拨到导通位**（Q1 栅极经 R3 上拉到 VBAT 截止，SW1 把栅极拉低才导通）。

## 2. 文件放哪

整个 `sky20-zmk/` 就是一个可以直接推到 GitHub 的仓库根目录：

```
sky20-zmk/
├── .github/workflows/build.yml          # 调用 ZMK 官方 build-user-config.yml@v0.3
├── build.yaml                           # board: nice_nano_v2, shield: sky20
├── config/west.yml                      # 固定 ZMK v0.3
├── zephyr/module.yml                    # board_root: . （让 ZMK 找到 boards/shields）
└── boards/shields/sky20/
    ├── Kconfig.shield                   # 注册 SHIELD_SKY20
    ├── Kconfig.defconfig                # 键盘名 "SKY20"
    ├── sky20.overlay                    # 矩阵 kscan + 矩阵变换 + physical layout
    ├── sky20.keymap                     # 键位（3 层）
    ├── sky20.conf                       # USB / RGB underglow
    ├── sky20.zmk.yml                    # 硬件元数据
    └── boards/nice_nano_v2.overlay      # 仅 nice_nano_v2：SPIM3 + WS2812（20 颗）
```

## 3. 使用步骤

1. 打开 <https://github.com/zmkfirmware/unified-zmk-config-template>，点 **Use this template** 新建自己的仓库。
2. 把本目录里的 `.github/`、`build.yaml`、`config/`、`zephyr/`、`boards/` 全部上传/覆盖到新仓库。
3. 进仓库的 **Actions** 标签，等 `Build ZMK firmware` 跑完（第一次会自动拉 ZMK 源码并编译）。
4. 下载 artifact `sky20-nice-nano-v2` 里的 `firmware.zip`，解压得到 `sky20-nice-nano-v2.uf2`（或 `zmk.uf2`）。
5. 连按两次 nice!nano 的复位键，电脑出现名为 `NICENANO` 的 U 盘，把 `.uf2` 拖进去，板子自动重启。
6. 第一次使用若之前刷过别的固件/配对混乱：按住左下角 ESC 键（进 SYS 层）按 W 位置（`BT_CLR_ALL`）清蓝牙；或在刷机前先刷官方 `settings_reset` 固件。

## 4. 键位速查

键位来自你提供的 QMK keymap，已逐项翻译为 ZMK v0.3 写法（20 键，行优先）：

| 行 | L0（默认） | L1 | L2（灯光控制） |
|---|---|---|---|
| 1 | TO(1), RM_PREV, RM_VALU, RM_VALD, 1 | TO(2), 1, 2, 3, 4 | TO(0), RM_PREV, RM_NEXT, RM_VALU, RM_VALD |
| 2 | Y U I O P | 5 6 7 8 T | RM_SPDU, RM_HUEU, RM_HUED, RM_SATU, RM_SATD |
| 3 | H J K L ; | 滚轮上, W, 滚轮下, Q, Enter | RM_SPDD, 无, 无, 无, 无 |
| 4 | N M , . / | A S D Tab Space | RGB_RESET×5（ZMK 无对应，占位 `&none`） |

组合键（ZMK `combos`）：

- 顶部五个键同时按（位置 0–4）→ `RGB_TOG`（三层通用）
- 仅 L1：位置 9（T）+ 位置 14（Enter），80 ms → `F`
- 仅 L1：位置 8（8）+ 位置 13（Q），80 ms → 左 Shift

### QMK → ZMK 能力对照

| QMK 写法 / 功能 | ZMK v0.3 | 说明 |
|---|---|---|
| `TO(n)` | `&to n` | 支持 |
| `RM_TOGG` `RM_PREV` `RM_NEXT` `RM_VALU/D` `RM_HUEU/D` `RM_SATU/D` `RM_SPDU/D` | `&rgb_ug RGB_TOG/EFR/EFF/BRI/BRD/HUI/HUD/SAI/SAD/SPI/SPD` | 支持，但只在内置 4 种灯效间循环 |
| `MS_WHLU` / `MS_WHLD` | `&msc SCRL_UP` / `SCRL_DOWN` | 支持，`CONFIG_ZMK_POINTING=y` 已开；方向反了就对调 |
| RGB 开关 combo、L1 的 T+Enter→F、8+Q→Shift | `combos` 节点 | 支持；但 ZMK 没有“必须按顺序按下”的选项（`get_combo_must_press_in_order` 无法复现） |
| `RGB_RESET` / `RGB_RESET_CORNER_L/R` | 无 | ZMK 没有“恢复默认灯光设置”行为；`&none` 占位 |
| `layout_rotated` 运行时整体旋转 | 无 | ZMK 不支持运行期改矩阵映射；只能用多套层/自定义 C 变通 |
| `get_combo_term()` | `timeout-ms = <...>`（逐 combo） | 支持 |
| `g_led_config` 灯珠位置 | 不需要 | 灯链顺序天然就是 K1–K20 行优先，与矩阵行优先一致 |

### QMK RGB Matrix 灯效 vs ZMK 内置灯效

ZMK v0.3 的 RGB underglow 只有 **4 种**效果（`app/src/rgb_underglow.c` 的枚举）：
`SOLID`（纯色，可调 H/S/B）、`BREATHE`（呼吸）、`SPECTRUM`（光谱）、`SWIRL`（旋涡）。
它没有按键事件驱动的逐键效果，也没有物理坐标概念。

**本配置已把这四种全部作为可用灯效**：键位里的 `RM_PREV` / `RM_NEXT` 映射为
`&rgb_ug RGB_EFR` / `RGB_EFF`，用它们即可在 0→1→2→3 之间循环切换；
`RM_VALU/D`、`RM_HUEU/D`、`RM_SATU/D`、`RM_SPDU/D`、`RM_TOGG` 以及顶部五键的
RGB 开关 combo 全部保留，分别对应 `RGB_BRI/BRD`、`RGB_HUI/HUD`、`RGB_SAI/SAD`、
`RGB_SPI/SPD`、`RGB_TOG`。

`sky20.conf` 中的初始状态：`EFF_START=1`（Breathe 呼吸）、`BRT_START=15`（15% 亮度）、
`SPD_START=3`、`AUTO_OFF_IDLE=y`（空闲约 30 s 自动熄灭灯效）。改 `EFF_START` 可选：
`0=Solid`、`1=Breathe`、`2=Spectrum`、`3=Swirl`。

| 你要的 QMK 效果 | ZMK 内置 |
|---|---|
| BREATHING 呼吸灯 | ✅ `BREATHE` |
| CYCLE_ALL 整体循环换色 | △ 只有类似的 `SPECTRUM` / `SWIRL`，不是同一效果 |
| SOLID_REACTIVE_SIMPLE、CYCLE_UP_DOWN、STARLIGHT_SMOOTH、DIGITAL_RAIN、CYCLE_LEFT_RIGHT、TYPING_HEATMAP、STARLIGHT、RAINDROPS | ❌ 没有内置，纯配置无法开启 |

要实现那 8 个灯效，只能修改 ZMK 源码 / 写自定义 ZMK module（C 语言，自己接收按键事件并用 `led_strip_update_rgb()` 逐帧刷 20 颗灯），不属于改 keymap 的范畴。

## 5. 关于有线和无线

- ZMK 默认**同时连接 USB 与 BLE 时优先走 USB**；按键 `&out OUT_USB` / `&out OUT_BLE` / `&out OUT_TOG` 可手动切，选择会保存到 flash。
- 插着充电宝/充电头只想充电时，记得按 `OUT_BLE` 或 `OUT_TOG` 切回蓝牙。
- nice!nano v2 在 ZMK v0.3 里的板名是 `nice_nano_v2`（因此灯覆盖文件叫 `boards/nice_nano_v2.overlay`）。如果以后把 west.yml 改到更新（Zephyr 4.1+）的 ZMK main，板名和灯覆盖文件名会变成新命名（如 `nice_nano/nrf52840/zmk`、`nice_nano_nrf52840_zmk.overlay`），需要跟着改。

## 6. 注意事项

- **`boards/nice_nano_v2.overlay` 必须存在且放对位置**：ZMK 规定 RGB underglow 的 SPI/led_strip 配置属于板级，不会从普通 shield overlay 里生效。若漏放，会出现 `zmk,underglow` 未定义或灯不亮。
- **P0.09/P0.10 必须关 NFC**：`boards/nice_nano_v2.overlay` 里已加 `&uicr { nfct-pins-as-gpios; };`，否则 COL1/COL3 两列会异常。ZMK v0.3 用的 Zephyr 3.5 已弃用旧的 `CONFIG_NFCT_PINS_AS_GPIOS`，不要再用那个 Kconfig。
- **不要启用 spi1**：nice!nano v2 板级默认把 SPI1 映射到 P1.13/P0.10/P1.11，正好和 COL1/COL2 冲突；本配置用的是 `spi3`，只把 MOSI 路由到 P1.06。
- **LED 常电**：原理图上 MT3608 的 EN 直接接 VIN，LED 供电不受 MCU 控制，`RGB_OFF` 只是让灯珠输出黑色，每颗仍有约 0.6 mA 静态电流（20 颗约 12 mA，经升压折算到电池侧更大）。要真正省电需要硬件上给升压芯片加 EN 控制或负载开关。
- **原文档的引脚表已过时**：工作目录里另一份早期的 nRF52833-QDAA 自制板说明中的 ROW/COL/GPIO 分配与本板无关，本配置只依据新原理图。
