# 机制：为什么官方那两个开关在 A1 上无效

结论先说：**「发送打印」对话框里的「自动热床调平 / 动态流量校准」改的是任务参数，不是 G-code。A1 固件执行的是机器预设里的 `machine_start_gcode` 文本，所以那几个勾选对实际动作无效，对预估时间也无效。**

下面是逐层证据。

## 1. 对话框的开关写到哪里

`SelectMachine.cpp` 里这几个 `PrintOption`（`timelapse` / `auto_bed_level` / `flow_dynamics_cali`）在切换时只做两件事：

- 写应用配置：`BambuStudio.conf` 的 `print.bed_leveling` / `print.flow_cali` / `print.timelapse`
- 生成任务时把对应 flag 塞进任务参数（`M1002 judge_flag` 系列）

它们**从不**触碰 `machine_start_gcode`。所以机器上那份预设文本一个字节都没变。

## 2. A1 起始 G-code 的结构

A1 的起始 G-code 不在 machine preset 本体里，而在它 `include` 的模板文件：

```
%APPDATA%\BambuStudio\system\BBL\machine\Bambu Lab A1 0.4 nozzle template machine_start_gcode.json
```

里面用 `M622 J<flag>` / `M623` 把「按需执行」的动作包起来，形如：

```gcode
M622 J1                       ; 条件块开始
    M1002 gcode_claim_action : 8
    M109 S{nozzle_temperature[initial_extruder]}
    M983 F{...}               ; 流量校准：扫频
    M984                      ;          取结果
M623                          ; 条件块结束
```

三段与开关的对应关系（本项目用标记定位，不靠行号）：

| 开关 | 命中标记 | A1 上的行号 |
|---|---|---|
| 流量校准 | `M983 F` + `M984` | 190 - 238 |
| 热床调平 | `G29 A1 X` + `M500 ; save cali data` | 495 - 503 |
| 校准线 | `G1 X108.000 Y1.000` | 565 - 587 |

全文件 613 行，其余 532 行是预热、归零、换料、擦嘴、结束 G-code 等，本补丁永不触碰。

关掉调平后，机器里已存的网格仍会由后面的 `G29.2 S1` 加载 —— 也就是说关调平不等于盲打，只是不再重新测一遍。

正因为只是「不重新测」而不是「盲打」，风险集中在网格与当前板面不匹配：换了板型/板厚、板面有残料或胶不均、板子没卡到位、动过 Z 轴或热床螺丝，首层都可能失败甚至刮板。所以本补丁在**关闭热床调平时会弹风险确认框**（侧栏与发送打印对话框两条路径都会拦），确认后才写入，点「否」开关自动拨回。其余两项（流量校准、校准线）最多影响打印质量，不做拦截。

## 3. 为什么条件块挡不住

`M622 J1` 的语义是「若 J1 这个 flag 置位则执行」。我们的实测结果是：**在对话框里取消勾选后，A1 仍然完整执行了扫频与调平**（耗时不变、动作可观察），说明这条链路上 flag 没有真正生效，或者 A1 固件并不把该 flag 用于这两个块。

我们无法进一步验证固件内部（闭源、且不在逆向范围内），但结论足以支撑做法：想让机器跳过，只能从文本层面把块注释掉。

## 4. 预估时间为什么不动

打印时间显示的是 `Metadata/slice_info.config` 里的 `prediction` 字段 —— 切片时写死的秒数。它不是 G-code 运行时统计，也不会因为任务参数变化而重算。只有重新切片才会变。

## 5. 本项目的改写方式

### 关

在段首插入 `;@@CAP-OFF <key>`，段内每行前加一个 `;`，段尾插入 `;@@CAP-END <key>`：

```gcode
;@@CAP-OFF gcode_flow_cali
;M622 J1
;    M1002 gcode_claim_action : 8
;    M983 F{...}
;    M984
;M623
;@@CAP-END gcode_flow_cali
```

### 开

删掉两行标记，段内每行去掉开头一个 `;`。原本就是注释的行会经历 `;` → `;;` → `;`，所以是**无损可逆**的：三关三开之后，与原文件逐字节相同（已用真实预设 round-trip 验证）。

### 落盘（踩过的坑）

**不能**用 `Preset::save(nullptr)`。那条路走 `ConfigBase::save_to_json()`，会把内存里的 config 整份拍平重写：丢掉 `include`（G-code 模板引用）、`instantiation`、`setting_id`，并把 `inherits` 写成空串。下次启动就读到：

```
Failed loading configuration file .../machine/Bambu Lab A1 0.4 nozzle.json: Can not find inherits:
```

于是整个预设库加载失败，界面只剩空壳。这个坑本项目踩过两次，修法见下面。

正确做法（`StartGcodeTuner.hpp`）：

1. 先解析预设的 `include` 列表，找到真正存放 `machine_start_gcode` 的那个文件（通常是 `... template machine_start_gcode.json`）
2. 只替换该 JSON 里 `"machine_start_gcode": "…"` 这一处字符串值，其余字节、键序、缩进全部原样
3. 写前自检：必须仍是合法 JSON、读回的 G-code 与预期一致、原有键一个不少，任一不满足就拒绝写入
4. 首次改写留 `<文件>.capbak`

### 让切片失效

改写完成后，`DynamicPrintConfig` 只装 `machine_start_gcode` 一项：

```cpp
DynamicPrintConfig changed_cfg;
changed_cfg.set_key_value("machine_start_gcode", new ConfigOptionString(new_gcode));
preset.config.apply(changed_cfg);
plater->on_config_change(changed_cfg);      // → schedule_background_process → Print::apply
```

`Print::apply` 里 `machine_start_gcode` 本来就在「改动即整体失效」的选项列表中，所以盘会立刻变回未切片，和其它设置项的行为一致。

## 6. 中文化为什么不改语言包

官方词条是从 `resources/i18n/*/*.mo` 编译出来的，新增词条要重编语言包并替换官方文件，容易冲突。`StartGcodeTunerUi.hpp` 改为运行时判断：

```cpp
wxGetApp().app_config->get("language") == "zh_CN" ? 中文 : _L("English")
```

顺带说明：`Start G-code`、`On`/`Off`、折叠/展开面板这几条官方 `.mo` 里本来就有中文（起始G-code / 打开 / 关闭），所以直接沿用 `_L()`，不另造词。
