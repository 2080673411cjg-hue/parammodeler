# Deep Learning Pipeline 完整日志

> 最后更新 2026-12-01

### v2.6.2（2026-12-01） 局部结构几何对齐损失（v16_align）五类接入、顶栏五菜单重构与使用说明更新

- 更新插件版本至 `Version 2.6.2`（[parammodeler.cpp](parammodeler.cpp)），完成可微局部几何对齐损失（`v16_align`）五类新模型训练结果接入、路径弹窗精简、顶栏五菜单重组及「插件使用说明」重写。
- **可微局部构件 GIoU 与焦点点到表面残差损失（`v16_align`）**：
  - 新增 [scripts/geometry_align_loss.py](scripts/geometry_align_loss.py)，并接入 [scripts/main_reg.py](scripts/main_reg.py) 与 [scripts/train_ptv3_reg.py](scripts/train_ptv3_reg.py)（参数 `--part_align_loss_weight`、`--surface_align_loss_weight`，均同步至 `E:/pointnet/ptv3_simple/`），新增 7 项单元测试 [tests/test_geometry_align_loss.py](tests/test_geometry_align_loss.py) 全部通过（含数值梯度校验、反置边界框稳健性及 CPU 端到端训练回归）。
  - 五类基于 `--spatial_pyramid --coupled_geom_loss_weight 0.2 --part_align_loss_weight 0.4 --surface_align_loss_weight 0.5`（含各自的 `v14`/`v15` 分尺度、机载下墙退化或物理分位数包围盒配方）在单卡 RTX 3080 上完成各 100 轮训练（累计约 `4 小时 54 分 06 秒`，日志 `E:/pointnet/ptv3_simple/logs/ptv3_reg_v16_align_train.log`）：
    - `RecessedRoofHouse`（`ptv3_reg_recessedroof_v16_align_normals`，`01:01:01.6`）：测试集（200 份，已知朝向）`Mean MAE = 0.1009 m`，局部构件 GIoU 损失 `0.1961`（对齐分 `0.8039`）；四向凹陷边距比例 MAE 降至 `0.0129 / 0.0122 / 0.0149 / 0.0155`（较 `v15` 降幅 `21.7%~31.0%`，`R² = 0.9670~0.9799`）；几何朝向（200 份）`Mean MAE = 0.1010 m`、GIoU 损失 `0.1986`（`0.8014`）。
    - `LShapedHouse`（`ptv3_reg_lshaped_v16_align_normals`，`00:59:04.0`）：已知朝向 `outerLength / outerWidth / cutoutLengthRatio / cutoutWidthRatio / height` MAE 为 `0.2051 / 0.1783 / 0.0107 / 0.0115 / 0.1549`（`Mean MAE = 0.1121`），GIoU 损失 `0.0806`（`0.9194`）；几何朝向（197 份）`Mean MAE = 0.1116`、GIoU 损失 `0.0799`（`0.9201`）。
    - `FlatTopHipRoofHouse`（`ptv3_reg_flattophip_v16_align_normals`，`01:00:16.7`）：已知朝向 `val_selection_score = 0.0134`，`Mean MAE = 0.0663`，GIoU 损失 `0.1381`（`0.8619`）；几何朝向（200 份）`Mean MAE = 0.0721`、GIoU 损失 `0.1474`（`0.8526`）。
    - `GableRoofHouse`（`ptv3_reg_gableroof_v16_align_normals`，`00:58:34.2`）：`length / width / totalHeight / wallRatio / ridgeRatio` MAE 为 `0.6767 / 0.3435 / 0.1543 / 0.0125 / 0.0187`（`Mean MAE = 0.2411`），GIoU 损失 `0.1915`（`0.8085`）。
    - `ShortRidgeHipRoofHouse`（`ptv3_reg_shortridgehip_v16_align_normals`，`00:55:09.6`）：`length / width / totalHeight / wallRatio / ridgeLength / ridgeRatio` MAE 为 `0.4767 / 0.3276 / 0.1811 / 0.0135 / 0.5418 / 0.0181`（`Mean MAE = 0.2598`），GIoU 损失 `0.2557`（`0.7443`）。
- **插件与服务端三档路由及路径设置弹窗精简**：
  - 在 [parammodeler_config.cpp](parammodeler_config.cpp) 与 [scripts/ptv3_server.py](scripts/ptv3_server.py)（同步至 `E:/pointnet/ptv3_simple/ptv3_server.py`）中新增 `ALIGN_V16_CLASSES` / `isPtv3AlignV16Class()`：通用后缀为默认 `_v14_normals` 时，`LShapedHouse`、`GableRoofHouse`、`FlatTopHipRoofHouse`、`RecessedRoofHouse`、`ShortRidgeHipRoofHouse` 自动路由至 `_v16_align_normals`，`FlatRoofHouse`、`PyramidalRoofHouse` 自动路由至 `_v15_normals`，其余 6 类（含 `CurvedRoofRoundHouse`）使用 `_v14_normals`。
  - 从 `ParamModelerConfig::showSettingsDialog()` 中移除独立的「PTv3 曲面顶圆屋后缀」输入行，使 `CurvedRoofRoundHouse` 直接跟随通用后缀，并将三档路由说明统一写入通用后缀下方的提示文本；同步更新 [tests/test_ptv3_model_config.cpp](tests/test_ptv3_model_config.cpp) 与 [tests/test_tower_training.py](tests/test_tower_training.py)。
- **顶栏五菜单重构与使用说明更新**：
  - 修改 [parammodeler_dock.ui](parammodeler_dock.ui) 与 [parammodeler_dock.cpp](parammodeler_dock.cpp)：顶栏整理为 **场景 | 对齐与微调 | 导出 | 数据集 | 帮助** 五个一级菜单；「对齐与微调」下分设 **3D 对齐 ▸**（3D 点选对齐、三面拟合角点...、锚点 ▸，并继续关联主面板按钮右键菜单）与 **微调 ▸**（二维微调、三维微调、自动微调（模拟退火）...）；「场景」将「线框」「拟合统计与容差...」置于清理动作之前；「导出」与「数据集」条目按主次顺序重排。
  - 更新「帮助 → 插件使用说明...」中英文文案（[parammodeler_dock.cpp](parammodeler_dock.cpp) 与 [i18n/parammodeler_zh_CN.ts](i18n/parammodeler_zh_CN.ts) / `.qm`），补充五菜单结构、四类微调方式及 8 档渐变误差着色说明。
- **两端交替模拟退火（含模型适用性保护）**：
  - 在 [parammodeler_fit_metrics.h](parammodeler_fit_metrics.h) 中新增 `AnnealingFixedMode::AlternateBothEnds`、`computeAxialQuantiles()`（`0.5% ~ 99.5%` 轴向分位投影）与 `axialOverhangPenalty()`（防止遮挡缺墙时向空处过度外延）。
  - 在 [parammodeler_dock_alignment.cpp](parammodeler_dock_alignment.cpp) 中按基元几何语义区分参数适用性：8 类正交角锚定建筑的水平长度/宽度及 `RecessedRoofHouse` 内槽长宽启用「两端交替退火」（3 阶段：`[1/3]` 固定首端退火另一端 → `[2/3]` 反转固定端并提交基准退火首端 → `[3/3]` 双向精细抛光，同时同步更新内槽偏移比例与恢复基准）；`AngledGableHouse` `length1` 与各竖向高度保留单侧/中心固定选项；圆柱半径、圆塔各段高度/隆起与角度/比例参数自动锁定为「对称 / 局部参数（保持中心或基准不变）」；补充跨参数合法边界保护与持久化多步撤销栈 `m_autoFineTuneHistory`（关闭弹窗后再打开仍可逐次恢复微调前）；在 [tests/test_fit_metrics.cpp](tests/test_fit_metrics.cpp) 补充轴向悬空惩罚与两端错位立方体双端收敛单测。
  - 在 [parammodeler_dock.cpp](parammodeler_dock.cpp) 析构前主动销毁非模态微调弹窗；在 [scripts/model_ptv3.py](scripts/model_ptv3.py) 增加 `torch.quantile` FP32 转换兼容 AMP，在 [scripts/ptv3_server.py](scripts/ptv3_server.py) 为回归模型缓存增加 `OrderedDict` LRU 上限（默认 6 个）。
- **验证**：`parammodeler.cpp`、`parammodeler_config.cpp`、`parammodeler_dock.cpp`、`parammodeler_dock_alignment.cpp` 通过 `scripts/check_plugin_syntax.ps1`；`scripts/test_cornerfit.ps1 -WithModelConfig -WithFit`（含 `test_fit_metrics`、`test_fit_solids`、`test_fit_overlay`、`test_ptv3_model_config`）通过；`tests.test_tower_training`、`tests.test_primitive_names`、`tests.test_aux_units`、`tests.test_geometry_align_loss`、`tests.test_canonical_pipeline`（99 项）及 `tests.test_translations`（6 项）通过；本地编译 `lrelease` 生成完整 `.qm` 翻译。

### v2.6.1（2026-11-29） 阶段二 v15 接入、渐变色点云着色、模拟退火自动微调与主面板整理

- 发布插件源码版本 `v2.6.1`（`parammodeler.cpp` 同步更新为 `Version 2.6.1`），汇总自 `v2.6.0` 以来的全部改动（含 2026-11-26 阶段二 `v15` 四类接入与移除 PCT）。
- **8 档距离渐变色点云着色（绿 → 黄 → 橙 → 红）**：
  - 在 `parammodeler_fit_metrics.h`、`parammodeler_scene3d.h/.cpp`、`parammodeler_dock.h`、`parammodeler_dock_alignment.cpp` 中将微调期间的二值红/绿着色升级为按点到模型表面距离比例分档的 8 档渐变色谱（误差越小越偏亮绿，接近及超出容差平滑过渡至黄、橙、深红），并同步更新 `tests/test_fit_metrics.cpp` 与中英文翻译 `i18n/parammodeler_zh_CN.ts/.qm`。
- **单参数模拟退火自动微调（「自动微调」）**：
  - 在 `parammodeler_fit_metrics.h`、`parammodeler_dock.h/.cpp`、`parammodeler_dock_alignment.cpp` 中新增 `showAutoFineTuneDialog()`，支持拟合完成后在保持其余参数不变的前提下选定单个形状参数执行三阶段模拟退火（全局粗扫描 + 柯西-洛伦兹扰动与停滞重退火 + 局部精细抛光），并在存在方向控制时自动比较并选用最优固定端/中心伸缩方式；弹窗内嵌实时 RMSE 收敛曲线控件（`AnnealingCurveWidget`），执行过程中同步刷新三维梯度误差着色。
- **修复直接关闭 QGIS 时的访问冲突崩溃（`0xC0000005`）**：
  - 在 `parammodeler.h/.cpp` 中将 `mDock` 改为 `QPointer<ParamModelerDock>` 并在 `unload()` 中主动移除销毁；在 `parammodeler_dock.cpp` 的 `~ParamModelerDock()` 中停止计时器并调用 `ParamModelerScene3D::clearRealtimePreviewMesh( nullptr )` 避免析构阶段访问已销毁的画布；在 `parammodeler_scene3d.cpp` 中使用 `QPointer` 保护 `sRealtimePreviewMeshes` 与 `setFitMetricText()` 状态栏文字引用，消除退出 QGIS 时读取无效指针导致的崩溃。
- **主面板点云工具栏与「场景」菜单整理**：
  - 在 `parammodeler_dock.cpp` 的 `initPointNet()` 中将「3D 对齐」「二维微调」「三维微调」「自动微调」统一为高度 `24 px`、等比例伸缩（`1:1:1:1`）的四个并排按钮，并将原下拉菜单收拢至「3D 对齐」右键菜单及「场景」菜单（同时把上述 4 项功能与「线框」开关一并接入 `ui->menuLoad3D`）；将「线框」复选框移至「点云工具」标题栏右侧。
- **参数区与位姿区控件对齐及移除分组分隔标题**：
  - 在 `parammodeler_dock.h/.cpp` 中新增 `alignParameterAndTransformRows()` 与 `syncParameterLabelWidths()`：统一全部参数页与「位置与旋转」行的外边距与 `6 px` 行内间距、按字体度量统一全部 `QDoubleSpinBox` 固定宽度（下限 `96 px`）、为可见 `QSlider` 设置一致的 `Expanding` 伸缩（隐藏滑条的 `BarrelRoofHouse` 只读半径行插入左侧拉伸保持对齐）、在最右侧保留独立的 `24 px` 方向按钮列（无方向按钮行补透明 `24×24` 占位控件），并在切换基元时动态同步两侧标签列宽。
  - 按用户要求移除 `parammodeler_dock.cpp` 中各基元参数页的虚线分组分隔标题（删除 `SectionDivider` 类、`insertSectionHeader()`、`applyParameterGroups()` 及其调用）。
- **验证**：`parammodeler_dock.cpp` 等修改文件通过 `scripts/check_plugin_syntax.ps1` MSVC 语法检查，`tests/test_translations.py`（6/6）通过；需重新编译插件 DLL 后在 QGIS 中运行验收。

### 2026-11-26（已纳入 v2.6.1） 阶段二 `v15` 四类训练完成与插件接入、物理辅助单位统一及移除 PCT

- **阶段二（`v15` 重训级）：`bbox_residual` 四类物理辅助特征统一 + 机载下墙稀疏退化增强**：
  - `scripts/main_reg.py`（已同步至 `E:/pointnet/ptv3_simple/main_reg.py`）：
    - 新增 `BBOX_RESIDUAL_ROBUST_BBOX_MODE = "xy_quantile_005_995_v1"` 与 `--robust_physical_bbox`，使 `FlatRoofHouse`、`PyramidalRoofHouse`、`FlatTopHipRoofHouse`、`RecessedRoofHouse` 在 `--canonical_aux_units physical` 下采用 `0.5%~99.5%` XY 分位数包围盒计算物理米制辅助跨度，并在训练/测试/推理期保持单位一致。
    - 新增在线机载下墙稀疏退化增强 `apply_airborne_wall_dropout()` 与 `--wall_dropout_prob`（默认 `0.0`，`v15` 训练取 `0.18`）：仅在 `train=True` 时随机对中下段立面墙体（`0.04 < rel_z < 0.58` 且 `|nz| < 0.45`）抽稀至保留 `10%~30%`，完整保留底部接地带（`<= 0.04`）与屋顶/檐口上簇（`>= 0.58`），直接复用现有 PCL 法向缓存，无需重算数据或法向。
  - `scripts/augment_dataset.py`：同步增加可选离线增强 `thin_lower_walls()` 与 `--wall_dropout` / `--wall_dropout_prob`。
  - `scripts/train_ptv3_reg.py`（已同步至 `E:/pointnet/ptv3_simple/train_ptv3_reg.py`）：新增 `--bbox_residual_physical_aux` 与 `--wall_dropout_prob`，并在开启后为上述四类自动附加 `--test_orientation geometry` 评测；明确 `v15` 对比训练保留 `v14` 基线的 `--spatial_pyramid --coupled_geom_loss_weight 0.2 --truncated_scale_balanced`。
- **阶段二 `v15` 四类完整训练与测试集结果（每类 1600/200/200，100 轮，对比 `v14`）**：
  - 四类累计训练耗时约 `3 小时 32 分 25 秒`（`FlatRoofHouse` `00:51:43.8`、`PyramidalRoofHouse` `00:53:09.1`、`FlatTopHipRoofHouse` `00:53:56.7`、`RecessedRoofHouse` `00:53:35.5`），四类几何朝向（`geometry`）测试均 `200/200` 接受、`0` 失败：
    - `FlatRoofHouse`（`ptv3_reg_flatroof_v15_normals`，best epoch 97）：
      - 已知朝向（`metadata`）：`geom_footprint_long` MAE `0.4252 → 0.0436 m`（**-89.7%**，`R²=0.9999`），`geom_footprint_short` MAE `0.3332 → 0.0412 m`（**-87.6%**，`R²=0.9999`），`geom_total_height` MAE `0.1595 → 0.1741 m`，Mean MAE `0.3059 → 0.0863 m`（**-71.8%**）。
      - 几何未知朝向（`geometry`）：长/宽/高 MAE 为 `0.0461 / 0.0475 / 0.1731 m`，Mean MAE `0.0889 m`。
    - `PyramidalRoofHouse`（`ptv3_reg_pyramidalroof_v15_normals`，best epoch 88）：
      - 已知朝向（`metadata`）：`geom_footprint_long` MAE `0.4294 → 0.0491 m`（**-88.6%**，`R²=0.9999`），`geom_footprint_short` MAE `0.3522 → 0.0476 m`（**-86.5%**，`R²=0.9999`），`geom_total_height` MAE `0.1656 → 0.1782 m`，`wallRatio` MAE `0.0103 → 0.0149`，Mean MAE `0.2394 → 0.0725 m`（**-69.7%**）。
      - 几何未知朝向（`geometry`）：长/宽/高/墙高比 MAE 为 `0.0573 / 0.0540 / 0.1790 m / 0.0152`，Mean MAE `0.0764 m`。
    - `FlatTopHipRoofHouse`（`ptv3_reg_flattophip_v15_normals`，best epoch 92，`val_selection_score` 从 `v14` 的 `0.0234` 降至 `0.0141`）：
      - 已知朝向（`metadata`）：`geom_footprint_long` MAE `0.4859 → 0.0688 m`（**-85.8%**，`R²=0.9998`），`geom_footprint_short` MAE `0.4311 → 0.0717 m`（**-83.4%**，`R²=0.9998`），`geom_top_long_ratio` MAE `0.0163 → 0.0176`，`geom_top_short_ratio` MAE `0.0165 → 0.0196`，`geom_total_height` MAE `0.1988 → 0.2102 m`，`wallRatio` MAE `0.0128 → 0.0159`，Mean MAE `0.1936 → 0.0673 m`（**-65.2%**）。
      - 几何未知朝向（`geometry`）：`geom_footprint_long` `0.5024 → 0.0783 m`（**-84.4%**），`geom_footprint_short` `0.4247 → 0.0839 m`（**-80.2%**），Mean MAE `0.1970 → 0.0723 m`（**-63.3%**）。
    - `RecessedRoofHouse`（`ptv3_reg_recessedroof_v15_normals`，best epoch 87）：
      - 已知朝向（`metadata`）：`geom_footprint_long` MAE `0.5235 → 0.0832 m`（**-84.1%**，`R²=0.9999`），`geom_footprint_short` MAE `0.4439 → 0.0646 m`（**-85.4%**，`R²=0.9999`），`geom_total_height` MAE `0.2210 → 0.2104 m`（**-4.8%**），`innerHeight` MAE `0.3879 → 0.4012 m`，四项边距比例 MAE `0.0104~0.0150 → 0.0177~0.0199`，Mean MAE `0.2033 → 0.1042 m`（**-48.7%**）。
      - 几何未知朝向（`geometry`）：长/宽/总高/内高 MAE 为 `0.0878 / 0.0798 / 0.2070 / 0.3938 m`，Mean MAE `0.1053 m`。
- **插件与服务端接入 `v15`**：
  - `parammodeler_config.cpp` 与 `scripts/ptv3_server.py`（已同步至 `E:/pointnet/ptv3_simple/ptv3_server.py`）：当通用回归后缀处于默认 `_v14_normals` 时，`FlatRoofHouse`、`PyramidalRoofHouse`、`FlatTopHipRoofHouse`、`RecessedRoofHouse` 四类自动路由至 `_v15_normals`，其余 9 类保持 `_v14_normals`；若用户显式指定其他通用后缀（如 `_v10_normals`），所有类别仍按显式后缀选择。同步更新 `tests/test_ptv3_model_config.cpp` 与 `tests/test_tower_training.py`。
- **插件移除 PCT，仅保留 PTv3**：
  - `parammodeler_dock_estimation.cpp`：移除模型下拉框中的 `PCT` 选项，固定显示并路由 `PTv3`。
  - `parammodeler_config.h/.cpp`：移除 `pctClassifyLogDir()`、`pctRegressionSuffix()` 及路径设置弹窗中的「PCT 分类模型目录 / PCT 回归默认后缀」配置项。
  - `parammodeler_pointnet.h/.cpp`：移除 `PointNetBackend::PCT` 枚举、`pctBestSuffix` 与相关分支，并将悬空屋顶高度重建 `reconstructSuspendedRoofHeights()` 统一改为传入规范化后的 `result.className`。
- **验证**：`tests/test_aux_units.py`（25/25）、`tests/test_canonical_pipeline.py`（20/20）、`tests/test_tower_training.py`（42/42）、`tests/test_translations.py`（6/6）及修改后的 C++ 源文件 MSVC 语法检查全部通过。

### v2.6.0（2026-11-26） 真实物理点云稳健尺度、悬空屋顶重建、三维微调与 PTv3 v16/v14 接入

- 发布插件源码版本 `v2.6.0`（`parammodeler.cpp` 同步更新为 `Version 2.6.0`），汇总自 `v2.5.0` 以来的全部工作，包括此前已提交的三维微调/PTv3 v16 分类及本次新增的机载悬空屋顶重建、v14 回归与服务常驻推理、真实点云稳健包围盒与稳健尺度改造（阶段一）。
- **真实物理点云稳健包围盒与稳健尺度改造（阶段一，免重训推理增强）**：
  - 问题背景：真实物理坐标点云（`input_coordinates == "physical"`）边缘存在零星散射离群点时，`main_reg.py` 中旋转对齐后的 `np.ptp(points, axis=0)` 硬极值与 `normalize_points()` / C++ `pointCloudNormalizationScale()` 的硬最大半径会被单个飞点拉偏或整体缩水。
  - Python 推理侧（`scripts/main_reg.py` 已同步至 `E:/pointnet/ptv3_simple/main_reg.py`）：新增 `robust_physical_xy_bounds()`、`robust_physical_bbox_span()`、`robust_physical_core_mask()`；当 `coordinates == "physical"` 且点数 $\ge 100$ 时，旋转对齐后的 `bbox` 改用 `0.5% ~ 99.5%` 分位数稳健 XY 跨度，`normalize_points(..., robust_physical=True)` 将 XY 裁剪至 `0.5% ~ 99.5%` 包络内后再计算质心与归一化半径，防止边缘飞点导致核心建筑点云缩水；合成归一化测试集及训练逻辑保持原样。
  - C++ 插件侧（`parammodeler_pointnet.cpp`）：`preparePointCloudInput()` 记录 `isNormalized`，对真实物理点云在可选悬空过滤后通过 `robustBBoxFromPoints()` 计算传给后端的 `bboxSize`；`pointCloudNormalizationScale()` 在 `robustPhysical && size >= 100` 时采用 `0.5% ~ 99.5%` XY 裁剪核心点集计算稳健 `scale`。
  - 验证：`tests/test_aux_units.py`（22 项，含新增离群飞点回归测试 `test_physical_input_with_outlier_uses_robust_bbox_and_scale`）、`tests/test_canonical_pipeline.py`（20 项）、`tests/test_ptv3_evaluation.py`（5 项）及 `scripts/check_plugin_syntax.ps1 parammodeler_pointnet.cpp` 全部通过。
- **机载 LiDAR 悬空屋顶 Z-gap 检测与高度重建**：
  - 新增 `parammodeler_suspended_roof.h` 及单元测试 `tests/test_suspended_roof.cpp`，识别 `DetachedBottomStrip`（剥离底部离散噪点）、`SuspendedRoofOnly`（保留屋顶上簇并基于地面提示或预测比例重建 `totalHeight` / `wallRatio` / `cylinderRatio` / `wallHeight`）与 `FlatKeepGround`（平顶保留地面参照）；接入 `parammodeler_pointnet.cpp` 与 `parammodeler_dlutils.cpp` 语义檐口对齐回退（`suspended-eave`）。
- **PTv3 v16 分类与 v14 回归全类别接入及服务端常驻 GPU 推理**：
  - `parammodeler_config.cpp`（同步更新 `tests/test_ptv3_model_config.cpp`）与 `scripts/ptv3_server.py` 将默认分类目录切换至 `ptv3_cls_v16`，全部十三类（含曲面顶圆屋）默认回归后缀统一切换至 `_v14_normals`，新增一次性迁移 `ptv3ClassifyDefaultsV16` 与 `ptv3ModelDefaultsV14`。
  - `scripts/ptv3_server.py` 新增进程内常驻 GPU 模型缓存（`_CLS_CACHE` / `_REG_CACHE` + `_GPU_LOCK`），避免每次请求重复拉起 Python 子进程及加载权重，保留断连取消与 `/health` 版本核对；`scripts/model_ptv3.py` 与 `scripts/train_ptv3_reg.py` 接入 `spatial_pyramid`、`coupled_geom_loss_weight` 与 `net_canonical_align`。
  - `parammodeler_dock_estimation.cpp` 默认关闭并隐藏实验性几何校正开关。

### 2026-11-24（已纳入 v2.6.0） 三维视图直接微调、拖动防闪烁优化与 PTv3 v16 空间金字塔分类（Top-1 99.58%）

- 三维视图直接操作模型（「三维微调」阶段 1 + 阶段 2）：
  - 在 `parammodeler_face_fit_profiles.h` 中为全部十三类建筑基元定义三维控制点（`Handle3D`，共 91 个控制柄）、橙色活动边（`movingEdges`）、紫色固定锚定边（`fixedEdges`）、屏幕切向投影（`projectToScreen`）、屏幕拖拽反解（`changeForScreenDrag`）与屏幕最近邻拾取（`nearestHandle3D`），并通过独立测试 `tests/test_fit_solids.cpp` 全部校验。
  - 在 `parammodeler_pick3d_overlay.h` 中新增 `verticesHandles3D` 与 `updateHandles3D`，在 QGIS 三维视图的置顶渲染通道上实时绘制空心橙色白边控制点圆环、橙色实线活动边和紫色虚线固定锚定边，并通过离屏 OpenGL 渲染测试 `tests/test_pick3d_overlay.cpp`。
  - 在主面板「二维微调」旁新增可勾选的「三维微调」按钮（`m_fineTune3DBtn`）与 `ParamModelerFineTune3DTool`（`parammodeler_dock_alignment.cpp`）：支持左键拖动单侧伸缩（自动补偿 `tx, ty` 保持对侧紫色锚定边不动）、悬停滚轮微调、空白区域原生三维相机旋转/平移/缩放无缝切换，以及 `Ctrl+Z` 多步撤销与 `Esc` 退出；同步更新中英文翻译 `i18n/parammodeler_zh_CN.ts/.qm`。
- 三维微调与预览刷新防闪烁优化：
  - `parammodeler_scene3d.cpp` 中的 `ensureRealtimeAnchorLayer` 改为仅在 `ParamModeler_3D_Anchor` 图层不存在时创建一次，避免每次参数微调或拖拽刷新预览时反复删除重建图层及调用 `mapCanvas()->setLayers()` 导致 QGIS 三维场景卸载重挂点云图层。
  - `ParamModelerFineTune3DTool` 在按住左键拖拽控制点期间暂停 `m_fitTimer` 触发的 `trigger3DUpdate()` 点云属性重建，在松开鼠标左键或滚动滚轮时立即更新拟合度指标与点云红绿着色，彻底消除拖动过程中的点云闪烁。
- PTv3 v15 / v16 分类对比实验与空间金字塔池化升级：
  - 对比实验（2,600 份合成测试点云，十三类各 200 份）：
    - `ptv3_cls_v14_actual_points`（基线）：Top-1 为 `2547 / 2600`（`97.96%`，53 错分），Top-2 为 `2599 / 2600`（`99.96%`）；其中 `FlatRoofHouse <-> LShapedHouse` 互混 24 份，`GableRoofHouse <-> AngledGableHouse` 互混 23 份。
    - `ptv3_cls_v15_control`（自 v14 以 `lr=5e-5` 续训 15 轮，`pair_loss_weight=0.0`）：Top-1 为 `2552 / 2600`（`98.15%`，48 错分），Top-2 为 `2597 / 2600`（`99.88%`）；`Flat <-> LShaped` 互混降至 19 份，`Gable <-> AngledGable` 互混 24 份。
    - `ptv3_cls_v15_pair`（`pair_loss_weight=0.25`）：Top-1 为 `2548 / 2600`（`98.00%`，52 错分），Top-2 为 `2592 / 2600`（`99.69%`）；配对排斥损失虽压低竞争类 logit，但在边界样本上将正确类别挤出 Top-2。
  - **PTv3 v16 端到端架构升级（`ptv3_cls_v16`）**：在 `model_ptv3.py` 的 `PTv3Classifier` 中内置水平最小面积外接框主轴摆正（`align_batch_xy`，同步旋转点坐标与法向量 `nx, ny`）及 2×2 象限空间金字塔残差池化（`pool_spatial_pyramid_features` + `pyramid_proj`），保持 6 通道输入不变，从头训练 100 轮（`--spatial_pyramid`）。
  - **`ptv3_cls_v16` 测试集结果**：纯神经网络端到端直出 **Top-1 达 `2589 / 2600`（`99.58%`，仅 11 错分，较 v14 减少 79% 错误）**，**Top-2 达 `2598 / 2600`（`99.92%`）**；其中 `FlatRoofHouse <-> LShapedHouse` 互混从 24 份降至 **5 份**（`FlatRoofHouse` 达 `200 / 200 = 100%`），`GableRoofHouse <-> AngledGableHouse` 互混从 24 份降至 **2 份**（两类各自达 `199 / 200 = 99.50%`），十三类中共有 7 类达到 `100%` 零错分。`ptv3_server.py` 默认分类权重切换为 `logs/ptv3_cls_v16`。

### 未发布（2026-11-23） 双坡宽度侧面屋脊微调、旋转/转折剖面控制与圆屋净高接入

- 双坡屋顶「宽度侧面（Y / Z）」融合屋面横剖面切片与屋脊顶点控制柄：
  - 移除独立第四视图与点选模式下拉框，全部十三类建筑统一保持三视图（顶面、长度侧面、宽度侧面）及「直接拖拽控制点/边线 + 悬停滚轮」交互。
  - 在双坡「宽度侧面（Y / Z）」中，檐口以下保留山墙面点云，檐口及以上提取房屋中段垂直于屋脊的横剖面点云，使左右两片屋面坡点在同一视图呈倒 V 字分布（即使缺失山墙点云仍可直观对准坡面）。
  - 在人字屋脊顶点处增加橙色圆形控制柄：直接拖拽可同时调整屋脊横向偏移（`ridgeRatio`）与总高，两侧檐口保持固定；悬停滚轮可按步长微调屋脊高度；原有檐口橙色控制柄继续在总高固定时调整檐口/墙高。
- 圆形、锥顶、穹顶、筒拱、带檐圆屋（含顶面半径分层）与转折双坡房屋接入二维剖面投影与控制柄（`parammodeler_face_fit_profiles.h`）。
- 带檐曲面顶圆屋（`CurvedRoofRoundHouse`）改为单条外轮廓旋转剖面生成网格（去除内部多余檐口环），界面与回归目标改为直接预测「圆柱净高」（`cylinderHeight`），底座半径与檐口外半径解耦，默认后缀更新为 `_v14_clear_height_normals`。
- 分类与参数拟合窗口在展示前两名分类候选后，增加 3 秒倒计时自动选用第一名并继续参数拟合。

### v2.5.0（2026-11-19） 二维微调、斜拍遮挡与 PTv3 v14 分类

- 用「二维微调」替换原「2D 对齐」入口。窗口提供顶视和两个正交侧视，顶视从三维相机获取方向，侧视优先选点云支持较多的一面。侧视线框包含对应屋顶剖面，点云按面附近的切片范围投影到二维。可直接拖边或透明角点，悬停时用滚轮微调，空白处滚轮缩放。工具栏支持撤销上一步。
- 侧视支持在总高固定时调整适用基元的墙高。短脊四坡顶支持固定屋脊一端移动另一端，平顶四坡房屋支持固定平台对边调整长宽。L 形缺口和凹陷屋顶增加对应线框控制。
- 单视图 RMSE 和贴合率用固定的初始切片样本对比，按样本到当前模型面的三维距离计算。二维投影落在轮廓内的点仍可能由于深度偏差超出容差。三维背景恢复白色，普通点云统一为青色，进入微调立即按容差显示亮绿和深红，调整后同步刷新三维与二维点色。
- 十三类建筑的遮挡导出从随机斜拍视角判断网格可见性。L 形内凹墙能否保留取决于拍摄方向。约 5% 的样本尝试模拟屋顶局部缺失。离线增强可继续加入小孔、噪声和离群点，删点后保留实际点数，样本最多 2,048 点。
- PTv3 v14 分类按实际点数组织训练、评估和推理批次，沿用已有 PCL 法向缓存。插件直接展示前两名及分数，并用选中的类别路由参数估计。2,600 份合成测试点云中，Top-1 为 2,547 份（97.96%），Top-2 为 2,599 份（99.96%）。v13 在同批测试样本上采用原采样方式得到 Top-1 2,497 份（96.04%）。权重和采样方式同时变化，两次结果用于版本对比。
- 参数估计部署使用十三类 v13 回归权重。训练和权重核查见 [v13 训练分析](evaluations/v13_training_review_20261118.md)。v14 分类服务前台启动和 `/health` 核对方法见 [部署说明](scripts/README.md#v14-服务切换2026-11-19)。真实点云试筛与保守清理脚本用于验证数据准备，真实点云上的分类和拟合效果仍需评估。
- 带檐圆塔统一旋转剖面列入后续计划。先比较檐口直段、曲面和顶锥的剖面表达，再确定参数与网格实现。

### 未发布（2026-11-10） 圆屋v12原损失同集验证与插件接入

- 完成同一200份冻结v2增强点云的400次真实服务预测，逐次核对模型目录、输入哈希及辅助单位。v12原损失版八项参数MAE均低于旧v10：底座半径0.4416→0.2134米、顶部半径0.2316→0.1489米、隆起高度0.0493→0.0368米；三段等权剖面距离0.3442→0.2663米，130/200份改善。使用同一训练尺度标准化后参数误差降低21.7%，不把差异单独归因于数据生成修复，也不代表真实点云或位置对齐精度。完整报告在 `evaluations/tower_v10_v12_same_set_20261109/summary.md`。
- 配置新增可见且可保存的“PTv3 曲面顶圆屋后缀”，默认 `_v12_tower_baseline_normals`；留空跟随通用后缀，可显式选回v10。分类和其他类别保留原选择。配置一次确定模型目录与后缀，远程请求使用该后缀，避免本机与远程不一致或设置在请求中途变化。
- 97项真实Qt配置/路由检查通过，覆盖十三类的新旧别名、路径与远程后缀一致、手动改回v10、清空并保存、重置与取消，以及原有分类默认值；检查使用隔离的Qt设置，不读取或修改用户QGIS配置。另40项服务选择检查通过，包含v12显式选择和缺少权重时不回退。独立测试编译不等于插件DLL编译，插件由用户重新编译后生效。
- 插件实际选择结果已用于一次真实远程预测，样本 `test/CurvedRoofRoundHouse/sample_00182.txt` 返回目录确认是 `ptv3_reg_curvedround_v12_tower_baseline_normals`。本次未改Python服务或训练文件，无需同步Ubuntu或重启服务；剖面损失实验版不接入。

### 未发布（2026-11-09） 圆屋随机缩放联动修复

- v11圆屋基线和剖面实验均完成100轮。测试集隆起MAE约0.0540→0.0561米，顶部半径0.1955→0.1990米，檐口半径0.4281→0.3731米；三段等权剖面平均距离0.3567→0.3463米，验证参数总分0.1901→0.1927，暂不替换v10。训练耗时约47分12秒与48分04秒。该单种子实验仅说明当前数据上的取舍，未证明稳定提升。
- 核查原始/增强metadata发现圆屋测试集56/200份檐口半径超过底座1.3倍，38份外径超过40.1米，最大120米。源头是水平缩放循环边读边写：底座变大触发檐口输入框最小值联动，随后又把已被抬高的檐口乘以缩放系数。此前无联动的替身控件检查遗漏了此问题。
- `parammodeler_randomizer.cpp` 改为先保存全部水平目标尺寸，再统一写入输入框。两条批量导出路径将新记录标记为 `horizontal_strata_v2`，便于区分旧样本；不增加手动参数限制、不改目标定义。
- 补充联动限值回归检查，旧实现复现檐口比例失败，修后50,400次随机采样及L形相关检查通过。另用真实Qt控件、现有联动绑定和生产缩放代码检查放大/缩小及6,000次连续采样：外径6.1～39.9米、檐口/底座半径约1.05～1.20，滑块和数值同步；边缘有输入精度舍入差异。本机MinGW不可启动，检查使用已安装MSVC编译独立测试，未编译插件DLL。
- 旧点云和权重不自动变化；需用户重新编译插件，仅覆盖生成圆屋1600/200/200份数据，再增强、同步和准备法向缓存，后续训练使用新实验目录。Python训练/服务脚本无此次变更。操作说明见 `scripts/README.md`。

### 未发布（2026-11-09） 曲面顶圆屋剖面监督实验入口

- 在 `scripts/main_reg.py` 和 `scripts/train_ptv3_reg.py` 增加默认关闭的 `--tower_profile_loss_weight`。首先限定单独训练曲面顶圆屋，保留八个物理尺寸和原有训练设置。新损失由参数生成檐口4点、曲面17点、顶锥2点，按训练集各坐标标准差归一化后计算SmoothL1，三段等权；公式对应插件现有贝塞尔剖面，中点抬高量为 `middleRise`，损失不截断预测值。
- 配置及权重保存实验权重、版本和训练集剖面标准差；训练历史记录分段损失和验证剖面距离。最佳轮仍按原有验证参数分数选择。测试现有八参数圆屋权重也可生成相同的逐段/逐样本剖面报告，旧六参数权重跳过该报告；报告是对应位置的几何距离，不能当作点云表面残差。
- 新增12项CPU检查，覆盖独立三次贝塞尔公式、端点与中点、目标顺序、逐参数梯度、有限差分、训练统计量、命令开关、报告和两轮替身训练。连同辅助单位、朝向管线、截顶尺度训练及圆屋服务选择的既有检查，共99项通过。替身训练验证关闭时跳过新损失，开启时原参数指标仍决定最佳轮，不代表实际PTv3 GPU训练。
- 当前圆屋1600/200/200份数据及文件/几何预检通过；1600份训练标签的剖面前向和反向计算有限，现有v10测试报告的200份标签与当前数据匹配。可复用现有增强点云和PCL法向缓存，无需生成新数据。同步与基线/剖面对照命令见 `scripts/README.md`；本次不启动训练，不切换v10插件或服务权重。

### 未发布（2026-11-06） 入选19份真实点云的保守清理

- 读取用户两份累计入选清单并去重，保留双坡顶10份、矩形平顶9份，生成独立的原版/保守清理版/分离点/保留待复核点及同视角同范围对照。原清单、原始H盘点云与上一轮局部XYZ保持不变，全部新结果放在 `E:/pointnet/real_datasets/real_validation_clean_20261106`。
- 只自动分离极小且与有支持分量距离极大的点群；所有较大分量均保留。低邻域支持、小分离分量及极端高度只触发复核，不能自动当作地面或杂点。超过保守分离点数上限时停止自动分离，防止大面积误删稀疏结构。详细阈值与操作见 `scripts/README.md`。
- 19份合计125,381点，4份自动分离9点，原版与分离点均可追溯；3,374个待复核点仍保留。23164的两个低处远离主体点分离后，观测高度跨度28.23变为8.03，不解释为建筑总高真值。47007的候选量过多，暂停自动分离，留待手动清理；长条大尺度样本不缩小尺寸。
- 七项CPU检查覆盖稀疏墙与邻近附属物保留、密集高处附属物仅标复核、多大分量保留、过量分离暂停、坐标/单位变化一致性、累计清单去重及输出可逆性与不覆盖。浏览器检查类别/复核筛选、放大、版本确认保存、确认版本路径导出和桌面/手机布局；本步未进行新分类、回归或训练。

### 未发布（2026-11-06） 真实点云200份试筛图册

- 增加独立工具 `scripts/screen_real_clouds.py` 与本地HTML图册模板，用现有v10辅助筛选真实验证样本，不修改插件C++、训练流程或原始点云。实际扫描 `H:/333/PointClouds` 共47,078份文件，seed=42固定随机抽取200份；当前仅运行此试筛，未启动全量分类。
- 首次读取使用float64，先去除非有限及完全重复XYZ，再平移到局部坐标，保留源单位、实际尺寸、原始路径、SHA256与可逆偏移。后两列未知特征不当作法向，未补洞或按模型预测清理点云。200份三视图和局部XYZ副本输出在 `E:/pointnet/real_datasets/pointclouds_review_200`，其中59份不足2048点，保留并提示推理会重复抽样。
- v10分类200/200成功、0失败；每条结果记录实际模型目录，网页把模型建议与人工类别、质量和入选决定分开。支持搜索、类别/状态筛选、分页、图片放大、当前浏览器保存审核选择及JSON清单导出；导出前要求人工确认类别和质量，读取失败样本不能作为有效入选样本导出。高分类置信度不作为可用性或真实标签判据。
- 图像和分类成功结果可按源文件哈希和模型目录复用；源文件改变重新准备，网络断开保留进度后退出，重跑续接。原服务串行子进程方式本轮进度计时约19分30秒，缓存续跑实测约2.3秒；这不是未来常驻模型全量筛选的性能结论。
- 九项CPU检查覆盖大坐标细节、去重与无效点、固定抽样、源文件保护、失败恢复、分类版本及断网续跑；真实Edge检查搜索、筛选、审核持久保存、未完成审核禁止导出、完整清单导出、分页、放大和桌面/手机布局，未出现脚本异常。操作命令见 `scripts/README.md`。

### 未发布（2026-11-06） 真实点云回归输入尺度修复

- 剑桥第一栋真实建筑的原服务对照复现尺度问题：同一几何、双坡顶v10权重，物理坐标输入预测长宽约24.93/24.52，等价归一化输入约7.72/6.10。点云本身的水平跨度约5.50/6.53，之前的去重与平移没有改变尺寸。
- 修正 `scripts/main_reg.py` 的单云推理：对于已完成朝向规范化、使用legacy辅助单位的权重，将明确声明为物理坐标的包围盒跨度除以原物理归一化尺度，再重算体积等辅助量；scale本身保留物理单位。L形physical辅助单位路径、未应用朝向规范化的路径及原归一化输入保持原约定。拒绝非正或非有限尺度；不修改训练、数据集、标签或权重。
- 辅助单位、朝向管线及截顶尺度训练相关49项CPU检查通过。真实剑桥点云的修后输入准备对照中，标准化辅助特征最大差约5.4e-7，方向均为-90度；网络XYZ最大差约4.1e-5，属于现有FP32归一化的数值差异。该真实样本检查使用模型和法向替身，不代表修后线上GPU预测已完成。
- Windows训练目录同步同一份 `main_reg.py`；Ubuntu只需更新此文件。当前服务每次推理启动新的脚本子进程，复制完成后下一次预测生效，无需重训或重编插件。原服务的归一化对照预测仍有尺寸偏差，不能视为真实点云精度已解决。

### 未发布（2026-11-05） 对齐回退、长宽固定端切换与真实数据准备

- 从插件移除三棱柱与三棱锥组合基元，清理下拉项、参数页及控件绑定、参数读取、随机生成、网格接口和参数导出。界面、参数页和现有名称表均为十三类，相关翻译和自测同步更新；配套训练脚本对历史三棱柱数据的过滤继续用于旧数据兼容。
- 移除验证：十三类名称/UI映射、翻译和随机采样共13项Python检查通过；角点、线框、对齐、尺寸控制、拟合与浮窗原生自测通过，包含十三类实体与56组变参网格检查；六个修改的C++源文件语法检查通过。重新编译插件后在QGIS中验收。
- 将底层轮廓与全点稳健包围盒的一致性检查扩展到双坡顶、短脊四坡顶、四坡尖顶和平顶四坡房屋。底层轮廓覆盖不足时，使用全点水平范围确定定位参考，减少缺墙或局部底部点造成的水平错位。
- 带檐曲面顶圆屋在多高度截面的圆心支持不足时，增加檐口投影外轮廓圆拟合。按36个方向选取接近外边缘的点，并检查半径、拟合残差、有效方向数与角覆盖范围，避免单侧残缺轮廓直接决定圆心。定位依据统一记为 `tower-circle-center`。
- 矩形平顶、L形平顶、双坡顶、四坡尖顶、平顶四坡、筒拱顶和短脊四坡顶七类房屋的长宽输入旁增加方向按钮，选择后续尺寸编辑所固定的一端。补偿平移按模型旋转后的局部X/Y轴计算，配合锚点锁定更新，使选定墙面在编辑长宽时保持位置。
- 尺寸方向控制复用高度与内槽深度控制逻辑，支持滑块和数值框编辑。保留位置输入框精度之外的补偿余量，减少连续编辑的舍入漂移；补偿超出平移范围时回退尺寸与滑块。同步更新中文TS/QM和相关回归测试。
- 本次运行角点拟合、对齐几何、回归坐标轴及尺寸方向四项独立C++测试和六项翻译资源测试，全部通过。完整QGIS场景中的叠加与交互效果仍以用户编译后的实际验证为准。
- 已获取泰国Thammasat校园、苏黎世、剑桥摄影测量、剑桥机载LiDAR与普渡校园LiDAR五套公开区域点云，并完成文件大小、文件头或压缩包完整性检查。文件保存在 `E:/pointnet/real_datasets`；剑桥LiDAR本次选取2019年TL45nw区域，普渡选取2018年校园区域，论文具体建筑样本与裁剪范围仍待核对。
- 继续核对Li与Shan的真实数据处理流程，确认单栋轮廓裁剪、屋面分割、候选组织、采样及归一化步骤。作者纽约处理脚本从DSM GeoTIFF生成LAS，纽约数据准备后续沿用这条路径。本周工作、问题与计划见 `evaluations/周报_20261105.md`。

### v2.4.2（2026-11-04）：v10 接入、推理状态、拟合对比与任务终止

- 源码版本升级到 2.4.2，汇总下列五项改动。发布内容为插件源码、配套脚本和测试，数据集与权重单独管理。
- 对 v10 十三类各 200 份合成点云复测，以真值尺寸和朝向隔离平移误差。水平偏移超过 1 米的 46 份中，平顶四坡 13 份、四坡尖顶 9 份、双坡顶 7 份、短脊四坡 5 份均采用底层轮廓；带檐曲面顶圆屋 11 份回退到包围盒中心；内凹平顶 1 份。竖直偏移超过 0.5 米的 24 份也采用了底层轮廓。
- 平顶四坡 1890、双坡顶 1806 和曲面顶圆屋 1983 的水平偏移分别为 7.03、1.79 和 2.92 米。坡顶底层边界校验和圆塔圆心回退是后续待修项，本版保存复测基线。

#### 一键完成的终止按钮（2026-11-03）

- 参数估计窗口的进度条旁新增“终止”，仅运行时显示；分类、回归和一键完成共用终止逻辑。终止后跳过后续步骤、保留窗口及已完成的结果，恢复输入与重试操作，不误报推理失败。分类候选更正功能按用户要求暂不增加。
- 推理接口新增可选取消回调：远程等待中止 HTTP 请求，本机等待停止当前 Python 子进程；阶段之间检查终止状态，取消后的返回值不应用到参数区。同步文件读取、网格与场景加载在当前步骤结束后响应，未引入强行中断或回滚。
- `ptv3_server.py` 检测对应请求的 ASGI 断连，停止且回收该请求的推理子进程，清理临时点云；正常输出、错误输出和超时处理保持可用，不影响其他进程或服务。Windows 实际服务入口同步后，Ubuntu 仍需用户同步并重启。
- 验证通过：独立 Qt HTTP/本机终止与重试测试、FastAPI 分类和回归断连/临时文件清理测试（含其他进程存活、正常请求和超时）、38项现有服务测试、6项翻译检查及两份修改源文件的MSVC语法检查。未编译插件DLL，未在QGIS或实验室GPU服务现场验收。

#### 实际模型版本与方向状态（2026-11-03）

- 参数估计窗口显示实际分类/回归模型版本和方向预处理状态，权重全路径与方向原因放入悬停说明；窗口关闭后重新打开同一输入、基元及后端可查看最近推理信息。新输入或新推理会清理旧信息。
- 服务端分类成功响应补充 `model_log_dir`，保持原 `result` 数组结构。插件本机模式使用实际传入的权重路径，远程模式使用响应路径；缺失字段时显示未确认，不以设置窗口的版本代替。规范化已应用、类别跳过、未应用和状态未返回分别显示，保留 `poseRotateZ` 的既有应用逻辑。
- 38项服务/选模测试、6项翻译检查、C++模型版本与方向状态及坐标轴检查通过，三份相关插件源文件MSVC语法检查通过。Windows实际服务入口已同步；Ubuntu仍需用户同步 `ptv3_server.py` 后重启，插件由用户编译。本次不训练或修改权重。

#### 微调前后拟合对比（2026-11-03）

- 保留现有三维浮窗，增加“初始 → 当前”的 RMSE、表面贴合率；外侧/内侧比例和详细 P95、点数明确为当前值。初始网格、姿态和固定点样本保留快照，微调期间不覆盖。
- 新点云、显式重新加载模型、切换基元或应用新预测时重新记录基准。两条自动估计入口在完成对齐后记录；修改容差只重算同一初始快照，避免把微调后的模型当成初值。初始指标按容差缓存，日常微调不重复评价初始模型。
- 初始快照/容差数值测试、十三类实体评价和6种视口/DPI的GPU浮窗测试通过，确认浮窗外的模型与点云像素不受影响；6项翻译/UI检查和相关源文件MSVC语法检查通过。未构建插件DLL；本次无需同步Ubuntu或重新训练。

#### 分类与十三类回归接入 v10（2026-11-03）

- 核对拿回的 v10：十三类回归各100轮、每类1600/200/200，分类测试2598/2600正确（99.9231%）；新数据与v9不是同一测试集，保留这一比较限制。逐参数与耗时见 `evaluations/v10_training_review_20261103.md`。
- 插件分类默认及恢复默认值切为 `ptv3_cls_v10`，十三类回归统一 `_v10_normals`。新增 `ptv3ModelDefaultsV10` 一次性迁移，切换已有设置后仍允许用户手动改版本。v10 使用新类别短名，v1～v9 的旧短名兼容保留。
- 服务与串联推理脚本默认同步到 v10，Windows 实际脚本同步到 `E:/pointnet/ptv3_simple`。Ubuntu 部署命令显式指定分类/回归版本并清空旧单类环境覆盖；不改变权重、训练配方或 PCL 库。
- 验证：41项模型选择与名称兼容CPU测试通过，覆盖十三类新旧名称请求、旧版本路径、单类覆盖优先级、缺少v10权重拒绝回退；配置源文件MSVC语法检查通过。本地分类和十三类回归权重及配置齐全，分类索引顺序与新名称表一致。本次未构建插件DLL、重启Ubuntu或执行远程GPU推理，后续步骤见 `scripts/README.md` 文首。

#### 建筑类别名称统一（2026-11-02）

- 十三类中文名称改为房屋/屋顶类型，英文类别 ID、数据目录及新训练短名按统一表对应。新增 C++ 与 Python 名称表；保留原参数结构、控件对象名及建模函数，几何与训练目标定义不变。
- 插件下拉框用 itemData 保存类别 ID，界面显示中文名称；建模、参数页、定位、采样、导出和数据生成读取 ID。全类别批量生成跳过三棱柱，所选类别复选框显示中文。
- PTv3 分类逐项转换旧 checkpoint 类别名称，保持原索引顺序；回归读取旧 class_name、旧 metadata 时做名称归一化，再执行原规范方向和参数转换。v1～v9 使用旧目录短名，v10 使用新短名，当前默认权重仍为 v9。旧 Ubuntu 服务仍可接受插件传递的旧名，新脚本兼容新旧请求。
- 训练配方默认 run_tag 改为 v10，增强脚本、PCL 离线缓存、串联推理及评测入口配套更新。历史数据、实验目录与权重不移动；用户后续重新生成十三类数据。名称表及后续操作见 `scripts/renaming-v10.md`。
- 验证：47 项名称/模型路由/训练/测评入口检查、6 项翻译检查及 11 份插件源文件语法检查通过；117 份真实样本的独立副本验证十三类新名称、标签路径、分尺度与训练预检，并确认现有十三类 v9 权重路径齐全。13 份 Windows PTv3 脚本已同步并逐份核对 SHA256。未构建插件 DLL、操作 Ubuntu、生成或增强用户数据、启动实际训练。

### v2.4.1（2026-11-02）：v9 接入、对齐与拟合评价，保存改名前版本

- 插件源码版本从 2.4.0 更新为 2.4.1，汇总上一发布以来的修改；保留现有基元中文名称、英文类别标识及权重映射，后续改名在本标签之后单独实施。
- 分类与十三类回归统一接入 v9，插件默认值、恢复默认值、一次性设置迁移及服务入口同步；所有类别共用用户选择的回归后缀。用户已确认当前使用正常，本次不再操作 Ubuntu 服务或构建插件 DLL。
- 保存檐口/圆形中心/半圆柱剖面等定位优化，以及双人字形第一段、凹陷外框、L 形缺墙定位和屋顶判向修复；保留凹陷内外独立定位，补齐物理/归一化输入声明与辅助尺度一致性处理。
- 保存十三类约 6～40 米水平分档、L 形常规面积采样、所选类别增量增强恢复、点云与法向缓存、并行加载、法向阶段计时和 PCL 离线预处理。分类 AMP 保持可选，v9 使用 FP32。
- 保存实时 RMSE、固定容差表面贴合率与内外点比例，详细统计包含 P95、容差和有效样本数；实体判定使用真实几何外壳，避免将 L 形缺口与内槽空气计入实体。
- 纳入配套训练/服务/复测脚本、测试及评测记录。v9 合成分类测试 2591/2600 正确；同集回归 38/64 参数 MAE 下降、26/64 上升。已知朝向测试不等同于完整重建精度，历史条目的实施日期、检查范围和当时部署状态保留。
- 发布前复核：37 项模型路径、请求与训练配置检查和 6 项翻译资源检查通过，保留旧名称；差异空白检查通过。评测中本机构建的 PCL DLL 排除在源码版本之外。

### 未发布（2026-11-02）：分类与十三类回归统一接入v9

- 已分析拿回的v9完整日志：13类各100轮、1600/200/200；分类2591/2600正确（99.65%），同集回归64参数中38项MAE下降、26项上升。分类总耗时6:02:01，后10类可比回归7:16:16；前三类原v9耗时日志已被重启报错覆盖，不补猜13类总时间。逐参数结果见`evaluations/v9_training_review_20261102.md`。
- 按用户要求全部采用v9：插件分类默认及恢复默认值改为`ptv3_cls_v9`，13类回归改为`_v9_normals`。新增一次性v9设置迁移，覆盖已有分类目录/回归后缀；后续手动改窗口仍生效。L形、圆塔、截顶等共用所选后缀，没有另行固定旧权重。
- 仓库与Windows实际`ptv3_server.py`默认分类/回归同步为v9；显式请求后缀仍优先于旧单类环境覆盖。部署命令明确指定v9并清空旧圆塔/人字形环境覆盖。Ubuntu沿用训练时的推理脚本及PCL库，只需同步服务入口后重启；插件DLL由用户编译。
- 37项分类/回归路径、13类请求、缺权重拒绝回退、单类/全局自定义配置等CPU检查通过；配置源文件MSVC语法检查通过，未生成DLL。未SSH、重启Ubuntu或完成远程推理验收；同步及health检查步骤见`scripts/README.md`首节。

### 未发布（2026-10-30）：v9分类与十三类回归训练入口

- v9使用当前十三类1600/200/200数据、100轮、2048点、seed42、PCL缓存和FP32；分类batch8，回归batch4。保留现有数据、网络和损失，L形延续完整朝向/物理辅助尺度/稳健包围盒，截顶屋顶延续尺度平衡配方。AMP五轮对照慢约3.6%，本轮分类显式关闭。
- 修复批量入口只能单类开启L形和截顶配置的限制：支持同一批次按类别应用，并仅对相应类别补geometry朝向测试；其它类别保持原配方。三项命令生成检查、本地13类数据量与标签/尺度分档预检通过。未覆盖旧输出，Windows实际入口同步后由用户补传Ubuntu。
- 完整串行训练/测试命令及查看日志方式写入`scripts/README.md`首节。输出分类`ptv3_cls_v9`、回归`ptv3_reg_<类别>_v9_normals`，总日志`ptv3_v9_train.log`。本地无CUDA训练，仅准备并预检，尚未启动Ubuntu任务或切换插件权重。

### 未发布（2026-10-30）：实时贴合/内外比例

- 三维指标改为RMSE、表面贴合率和模型外侧/内侧点比例；以同一个固定容差将点分为三类，三类计数和等于有效样本量。按模型实际实体判断，L形缺口与凹陷内槽的空气区域不算内部；基于固定最多2048点样本，保留离群点。该统计不能替代参数真值误差或模型完整度评价。
- 默认容差0.10场景单位，微调时固定；“场景 → 拟合统计与容差...”提供非模态窗口，可调整容差并查看P95、样本量和分类点数。中文TS/QM同时更新，主视图继续使用已有Qt3D文字叠加。
- 评价副本按顶点几何位置处理分段共边和开口附加面，圆塔内部檐面不作为外表面参与新统计。闭合外壳使用BVH射线奇偶判断与多方向复核，不依赖旧网格部分反向法线；无法形成封闭外壳时内外比例显示不可用，距离与贴合率仍有效。三参数离线距离接口保持旧口径。
- 验证覆盖十三类默认模型和位姿变换、56组参数变化、缺口/内槽、固定容差、有限样本计数、开口回退；6组视口/DPR的真实GPU叠加和6项翻译检查通过。新旧距离基础测试通过，两个修改的Dock源文件MSVC语法检查通过。本机圆塔2048点约18～21毫秒/次，仅作独立测试性能记录；未构建QGIS插件DLL，用户自行编译后验收。

### 未发布（2026-10-30）：分类AMP与每轮耗时/显存

- 分类`main.py`增加`--amp/--no-amp`，默认关闭，CUDA float16 autocast配合GradScaler，兼容Ubuntu现有PyTorch 2.1 API。顺序为缩放loss并反传、裁剪前unscale、scaler.step、scaler.update；非有限AMP训练或验证loss停止本次运行，避免继续保存异常模型。
- 验证、测试及单云预测使用FP32，模型参数不手工转half，配置与checkpoint记录AMP。保持原点数、batch、学习率、网络、数据增强、PCL后端选择与最佳模型标准；本次仅接分类，回归未启用AMP。
- 每轮新增耗时、PyTorch峰值allocated/reserved显存、AMP末尾缩放值。计时前后同步CUDA，覆盖该轮训练/验证/保存，不含数据准备；峰值计数每轮重置，CPU显存显示N/A。仅报告分配器统计，不当作nvidia-smi整卡占用。
- 12项分类CPU检查及6项真实PCL/缓存检查通过。新增开关与训练模式限制、无CUDA时提前拒绝、精度设置保存、AMP标记权重的FP32预测，以及计时日志验证；真实CUDA检查覆盖缩放/裁剪/更新顺序、FP16训练与FP32验证、权重精度及非有限loss拒绝保存，因本机仅CPU而跳过，未冒充已执行。
- Windows实际`E:/pointnet/ptv3_simple/main.py`同步后由用户覆盖Ubuntu。已补充相同PCL数据与相同设置、串行FP32/AMP各五轮的对照命令，日志`logs/ptv3_cls_amp_compare.log`。未启动远程训练或切换插件权重；GPU加速与完整分类精度尚待评测。
- 用户已在Ubuntu完成PCL法向缓存：26000份107.95秒，240.85份/秒，hit=0、computed=26000，包含首次计算和缓存写入。该结果属于法向准备，不能当作AMP加速结论。

### 未发布（2026-10-30）：增强后PCL法向缓存接入

- `pcl_normals/`增加共享ctypes计算与NPZ缓存、`python -m pcl_normals`预处理入口；独立benchmark复用同一计算封装。保留原16近邻、排除查询点自身、相对质心定向，不把网格理想法向当成增强点云特征。原增强脚本与XYZ/标签均不修改，已有数据可直接补算法向，默认排除三棱柱。
- 缓存保存在增强目录`.normal_cache/pcl_v1/`，检查归一化源XYZ的SHA256、算法版本、PCL版本、形状/类型及有限性；命中直接读，过期/损坏重新计算，临时文件写完后原子替换。PCL采用单Python进程加OpenMP线程，日志包含库版本、线程数、进度、耗时、ETA和命中/重算数。
- 分类、回归和批量回归入口增加`--normal_backend pcl --normal_threads 4`；默认仍NumPy，旧checkpoint缺后端字段时保持原算法。新权重记录后端，测试/预测按权重选择，PCL库缺失或法向无效时报错，不静默回退。canonical回归读取源坐标法向后只做方向旋转，线上推理使用同一规则，采样与在线旋转保持六通道对应。
- 6项新增检查通过：缓存复用与失效/损坏重算、旧权重兼容、无平移的方向旋转、真实DLL离线缓存→分类/规范朝向回归/单云特征一致、缺库拒绝降级，以及真实六通道小分类模型训练→checkpoint→预测。原16项分类/回归加载与4项串行/spawn法向检查通过，共26项；未执行完整GPU网络训练或固定v8权重的PCL准确率对照。
- Windows实际目录同步`main.py`、`main_reg.py`、`train_ptv3_reg.py`、`pcl_normals/`源码及实测Windows DLL；Ubuntu需用户同步后用当地PCL开发库构建SO、执行预处理。未SSH、重启服务、改权重或编译QGIS；当前部署分类v7/回归v8保持原算法。命令见`scripts/README.md`首节。

### 未发布（2026-10-30）：PCL法向独立试验

- 新增独立的`scripts/pcl_normals/`，只有CMake构建文件、一个C++计算模块与Python基准入口；通过ctypes内存传递，不依赖新增Python绑定包。使用PCL KD-tree、computePointNormal和OpenMP，匹配原16近邻、排除自身、相对质心定向规则。未改生产训练/增强/推理入口、点云、权重或QGIS构建。
- 本机复用polyfit_env的PCL 1.8.1，编译测试动态库；Windows旧PCL的log2f与现代MSVC冲突仅在试验模块兼容，不改安装库。平面、曲面、小点云检查通过。
- 十三类各10份现有增强测试点云，共130份266240点，三次计时中位数：原NumPy23.356秒、PCL单线程0.601秒、2线程0.404秒、4线程0.270秒。计时含调用/建树/计算，不含首次读文件、加载库和预热；不是Ubuntu双进程预处理或完整GPU训练的加速结论。
- 近邻几何集合相同，无NaN/无穷法向和符号翻转，单线程与4线程输出逐元素相同。对NumPy夹角中位数0.000413度、P95 0.004682度、最大1.371501度，3点超过1度，未宣称完全一致。差异点与局部平移诊断保留，后续需Ubuntu固定v8权重补测分类精度。
- 结果、输入哈希、实测动态库及限制见`evaluations/pcl_normals_20261030/summary.md`；临时构建文件清理后只保留实测DLL和报告。尚未生成永久法向缓存、重训、同步Ubuntu或切换模型。

### 未发布（2026-10-29）：服务部署实测与配置编译修复

- 用户已将`main.py`、`main_reg.py`、`train_ptv3_reg.py`、`ptv3_server.py`同步到Ubuntu。`http://100.70.215.84:8008/health`实际返回分类目录`/home/xubo/pointnet/ptv3_simple/logs/ptv3_cls_v7`，回归默认`_v8_normals`，圆塔与普通人字形默认目录也为v8；这是服务配置确认，不冒充十三类回归的新一轮精度评测。
- 实际POST `/classify`复测`test/LHouse/sample_00978.txt`：`ok=true`，Top-1为LHouse，概率0.9552357197（95.52%），请求总耗时约5.70秒。该耗时包含服务调用流程，不是纯GPU前向耗时；只确认本份点云的分类推理通过，不代表参数回归、对齐或QGIS叠加全部通过。
- 修复用户编译报告的C2664：Qt字符串拼接得到`QStringBuilder<QString,QString>`，不能直接转换为`QgsSettings::setValue`的`const QVariant &`参数。v7迁移路径先保存为`const QString newClsDir`，再传给setValue；配置文件同类直接拼接传参已检查，无其他匹配。仅修复C++配置类型，Ubuntu脚本不受影响；未执行修复后的DLL构建，待用户重新编译确认。
- 当前复测先看非对称人字形907/972/1086、半圆柱992、L形978/1023、金字塔1087，再看双人字两段长度、圆塔细部、凹陷内槽和人字形屋脊。`canonical_orientation.py`承载此前判向修复，不在本次四文件SCP记录中；若此前未同步，需补传。分类、姿态位置与形状拟合分别记录，回归v8绝对误差及已知朝向测试限制见`evaluations/v8_training_review_20261026.md`。

### 未发布（2026-10-29）：分类 v7 接入插件与服务

- 核对v7权重：13类，checkpoint与配置类别顺序相同，best第87轮、验证99.92%；新测试2587/2600正确（99.50%），L形00978正确、两类人字形各200份全对。旧v6报告与新报告无同类同名样本交集，不把二者准确率差当作同集提升或退步。
- `parammodeler_config.cpp`的本机默认与恢复默认改为v7；新增独立一次性迁移，将空值及当前根目录下旧v2/v5/v6默认路径改为v7，自定义目录保留，之后手动改回其他版本不会再次覆盖。旧回归迁移及v8后缀保持原样。
- `ptv3_server.py`默认分类改为v7，保留显式`PTV3_CLS_LOG`优先；分类仍按checkpoint类别顺序解码。Windows实际服务脚本已更新，用户完成Ubuntu同步，health及L形978实际分类请求通过，详见上方部署实测。未覆盖权重、编译插件、SSH或自动重启远程服务；新一轮GPU回归与QGIS完整流程仍待验收。
- 46项相关CPU检查通过，新增真实小模型predict验证checkpoint类别顺序，以及服务分类请求确实传入v7目录并清理临时输入；原分类加载、回归选模与环境覆盖检查仍通过。服务脚本已同步`E:/pointnet/ptv3_simple/ptv3_server.py`并核对SHA256；插件迁移逻辑完成源码检查，未构建DLL或执行QGIS运行验证。

### 未发布（2026-10-29）：法向并行预处理与阶段耗时

- 分类和回归共用有界的spawn法向进程池；Ubuntu默认2进程，Windows默认串行，新增独立的`--normal_workers`并从批量回归入口传给训练和测试。0/1串行，负值拒绝；任务按输入顺序返回，保持路径、坐标、法向和标签对应。每个法向worker限制PyTorch为1计算线程。
- 原16邻居PCA、归一化、canonical坐标、法向符号、训练采样/jitter和选模规则保持原实现。每次启动重新计算、仅当次RAM缓存；单云预测不启动进程池，未加入AMP或持久缓存。
- 准备开始打印任务量和进程数；进度新增百分比、已用时间、预计剩余时间和吞吐，完成打印总耗时。计时包括该法向阶段的启动、必要的读取/归一化、计算与收集；不把它冒充纯计算内核耗时或完整训练加速比例。
- 配置和checkpoint的data_loading补normal_workers，记录运行设置。Windows实际目录三份入口脚本随验证后同步，Ubuntu由用户覆盖同步后下次启动生效；不改数据和旧权重、不编译插件。
- 19项相关检查通过，包括真实spawn双进程、两种缓存设置下分类/回归法向及输入逐元素一致、canonical标签与辅助量、在线增强、随机状态、有界提交、异常传播及计时。另13类各10份真实点云共130份本机CPU小测：串行36.09秒、双进程32.12秒，全部法向哈希相同；这是含启动开销的单次Windows小测，不代表Ubuntu或完整训练加速比例。实际三脚本已同步并核对哈希，法向算法及单云推理经AST对照保持原实现。记录见`evaluations/normal_preparation_20261029/`。

### 未发布（2026-10-26）：屋顶错轴、L形判向失败与金字塔斜轴回退

- 保留六份异常点云和标签，不回避难例或重训回归。屋脊候选由顶部PCA改为两个垂直方向的稳健相对覆盖：裁去Z两端0.5%极值，选Z90%至99.5%的顶部带，用XY10%-90%跨度除以整体1%-99%跨度；覆盖比不足1.35时返回不确定。非对称907/972/1086与半圆柱992的约90°错轴改为0°/0.46°/0°/0°。
- L形原缺角检查不通过时，从上层40%点重估外框，再用原三角点支持规则验证，不放宽0.25比例或最低点数。978由判向失败改为约2°误差；此前分类v6判成Cuboid仍未修复，不能将指定LHouse的几何结果冒充分类改善。
- 金字塔比较上层屋面矩形与全点云外框，先消除90°等价矩形轴；分歧大于10°时修正斜向外框。test1087由41.5°降为0.5°，val886由39.5°降为0°。其余样本角度不变；val仍3份90°轴差（一份为正方形），保留为限制，不宣称所有歧义消失。
- 最终五类test/val各200共2000份真实CPU前后复测，已接受样本无角度退步、无新增失败，L形接受数199/200变为200/200；另八类80份逐字段/数组检查保持原样。公共函数、标签变换与训练坐标约定不改，105项相关检查通过。分阶段结果保留，最终源码哈希与诊断见 `evaluations/2026-10-26-roof-axis-fix/integrated/`，尚未执行部署后的GPU参数复测。
- 已将新main.py和canonical_orientation.py同步Windows实际推理目录，共享main_reg.py与仓库一致；用户本轮同步三份Python文件到Ubuntu即可。分类计划v7、当前分类v6保留，回归仍v8；不改点云或旧权重、不编译DLL、不SSH、不启动GPU训练或重启远程服务。

### 未发布（2026-10-26）：分类缓存与 v7 训练准备

- 将实际PTv3分类入口纳入仓库 `scripts/main.py`，同步回Windows `E:/pointnet/ptv3_simple/main.py`。默认RAM缓存归一化XYZ，与法向共用一次读取；增强保留在线采样、旋转开关和jitter，缓存不写回，无磁盘缓存。复用main_reg的spawn持久worker、2批预取和种子逻辑，Ubuntu默认2进程、Windows默认0，按实际device选择锁页内存；支持0进程＋关闭缓存回退。
- 单云predict、模型构建、评估损失及原指标函数经AST核对未改，batch8/2048点/100轮等原配方不变；验证准确率优先、同准确率取较小验证loss。配置和权重增加data_loading运行记录，日志补总训练耗时，不承诺与旧worker随机序列或GPU权重逐位一致，也没有完整GPU提速结论。
- 当前class_names仍含三棱柱；在分类的清单/文件夹发现两条路径明确排除它，原数据和清单不删除不重写。真实文件预检13类各1600/200/200，合计20800/2600/2600。新分类计划保存v7，当前插件/服务v6和旧权重保留；测试样本L形00978不改标签、不并入训练。
- 新增8项CPU检查：缓存开关输入一致、在线增强及缓存不可变、重复读取回退、两种类别发现排除三棱柱、显式CPU锁页与spawn选项、参数校验、真实CPU两轮训练保存配置，以及真实双进程两轮复现。已全部通过，用户同步main.py/main_reg.py后在Ubuntu训练；未启动GPU训练、SSH或更换线上分类器。

### 未发布（2026-10-26）：十三类回归接入 v8 与实际朝向补测

- 核对 v8：十三类各1600/200/200、100轮完成，训练累计10:08:24（不含训练后测试），单类约46-48分钟。同一1600份截顶训练由58:19.1缩至48:01.6；相同原100份测试中，64个参数有63个MAE低于v7，但训练步数、验证集和加载随机序列也改变，截顶另沿用尺度均衡损失，不能称为纯数据量消融。逐参数分析见 `evaluations/v8_training_review_20261026.md`。
- 按用户要求十三类全部接入 v8，包括截顶。插件已有后缀仅一次迁移为 `_v8_normals`，读取默认和恢复默认同步更新；取消 L形固定实验版本和插件端圆塔单类环境覆盖。本机与远程都按窗口后缀选择，后续手动设置不被反复迁移覆盖；v4旧名转换也收进一次迁移。分类器、几何对齐、参数校正、采样与训练配方不变，旧权重不覆盖。
- 服务默认后缀改为 v8，显式请求后缀优先旧单类环境覆盖，缺少指定权重明确报错，不回退旧版。Windows实际目录已同步服务脚本和批量补测入口；Ubuntu仍由用户同步、重启，未SSH、停止或重启远程服务，也未构建插件DLL。
- 新增 `evaluate_ptv3_reg.py`：十三类每类200份测试，按checkpoint配置、2048点、seed42独立串行跑几何朝向参数测试。预检全部权重/配置/点云，结果隔离到evaluations，拒绝覆盖非空目录；记录输入和模型哈希、完成状态、逐类错误日志和逐参数汇总。仅测试，不训练、不修改原报告。包含缺失权重、输出保护、仅测试命令、失败记录等5项新测试；选模、服务、坐标单位及管线等共85项检查通过。
- CPU真实朝向补查实际完成2600份：1599接受、1份L形判向失败、1000明确跳过旋转；其中非对称人字形3份、半圆柱1份被接受但接近90°错轴，另有少量近正方形轴交换和金字塔异常。完整诊断及源码/配置哈希在 `evaluations/v8_orientation_cpu_20261026/`；这是朝向检查，不是网络或平移/形状残差测试。
- 远程抽样补测已完成401份，耗时19.6分钟（两并发、请求中位5.84秒）：400份成功返回、1份L形00978因判向条件不满足被拒绝；所有成功响应均核实实际v8目录。常规三尺度各10份/类，共390份全部成功；额外11份异常和既有L形样本分开统计，避免选择偏差混入普通样本均值。原始JSON、选样清单、逐参数同文件metadata比较与汇总见 `evaluations/v8_remote_tailscale_20261026/`。小幅单云/批量差异不单独归因于几何朝向，抽样不冒充2600份全量网络测试。
- 少数错轴在真实服务上复现：非对称00907屋脊长真值9.7米、预测2.53米，00972/01086及半圆柱00992也有明显角度/参数偏差；applied=true并不等于角度正确。普通人字形30份真实抽样屋脊比例MAE约0.00984；双人字两段长度仍约1.389/1.173米，圆塔檐口厚度约0.125米，保留为后续薄弱项。本轮未修改几何判向逻辑或重新训练。
- 恢复断网后局域网地址不可达，终止并保留8份连接失败记录，切换Tailscale完成上述401份；连接失败没有计作模型精度样本。Ubuntu运行服务当时的默认仍为v4，但每份补测明确请求v8且逐份验证实际目录；新版服务默认值需用户同步脚本并自行重启后生效。

### 未发布（2026-10-25）：回归点云缓存与并行数据加载

- 回归Dataset默认缓存固定旋转/归一化后的XYZ，沿用现有法线估计并从同一份缓存取坐标，避免每轮反复读取/解析TXT。缓存只读，采样与在线随机旋转/jitter继续在新数组上执行；不添加磁盘缓存、不改任何点云或标签。支持 `--no-cache_points` 回退。
- 新增加载进程参数，Ubuntu包装入口默认2、Windows默认0，独立main_reg仍默认0。正进程数使用spawn、persistent_workers和2批预取；CUDA DataLoader开启pin_memory，训练和评估传输使用non_blocking，CPU不锁页。无AMP/Flash/batch/点数/轮数/损失/选模改动，分类和插件不变。
- worker种子由独立Torch生成器和Torch初始种子派生，显式设置NumPy/Python RNG；配置及checkpoint记录data_loading设置。同配置可复现，但多进程随机序列可能不同于旧单进程；相同进程设置下缓存开关输入逐元素一致。提供0进程＋关闭缓存的原路径回退，不能宣称新训练与旧训练权重逐位相同。
- 新增7项测试，含真实spawn双进程两轮与缓存开关复现；加上原104项相关测试共111项通过。4份真实截顶点云、40次CPU取样，未缓存约5.315毫秒/份、缓存约0.088毫秒/份，固定输入逐元素一致。仅为数据准备微测，本机无CUDA/spconv，未测整轮GPU训练或承诺训练加速倍数。
- Windows训练目录的两个脚本随本次更新同步，Ubuntu需由用户覆盖同步后用于下一轮；已在运行的任务不自动加速，不应为本次更新中断或覆盖旧目录。建议用新输出名 `v7_scale_data1600_fast` 做GPU计时，命令见 `scripts/README.md`。

### 未发布（2026-10-25）：截顶增量增强中断修复与扩充数据

- 用户实际追加800训练、100验证、100测试，最终按最新确认采用1600/200/200。1000份新点云已增强成功，原脚本因误要求未选中的TriPrismPyramid旧标签也有增强文件，在同步metadata前退出；不应为此生成三棱柱或全量重做增强。
- 增量脚本改为只检查/合并所选类别，原未选类别记录不变，新未选记录不盲目加入；默认忽略三棱柱。新增split筛选支持未来仅扩训练数据，保留旧标签一致性检查和原文件不重写策略，路径重复/越界先拒绝；单类清单从实际合并结果生成，不直接复制可能含未采用split的原始清单。
- 本次先按原固定评估计划同步800训练记录，后按用户最新确认继续同步新增验证/测试各100条。两次均为0份点云待增强，合计补写1000条标签，所有现有点云保留。最终截顶1600/200/200及单类清单预检查通过，未选类别标签哈希未变，原100份测试点云SHA256与标签均保持v7快照一致。
- 新增8项增量恢复测试，包括所选类别范围、忽略三棱柱、仅训练split保留验证/测试、已有文件复用、标签变更拒绝、重复/非法路径拒绝与dry-run只读；联合截顶/圆塔训练预检查共46项通过。新训练建议使用独立 `v7_scale_data1600`，沿用上轮相对尺寸损失与分尺度选模；本机未启动GPU训练或修改插件选模。操作和同步范围见 `scripts/README.md`。

### 未发布（2026-10-25）：截顶金字塔尺寸相对损失与分尺度选模

- 三类旧版/v7同集复测已全部完成，300份测试点云、两阶段12项测试均成功配对；六套checkpoint哈希与本地一致。新广尺度测试上v7整体误差更低，但中尺度截顶下底长MAE由v4的约0.383升至0.728米，说明整体收益不能替代分尺度精度评估。本次先做单类训练策略实验，不改生成器、增强、网络或数据，不动圆塔和插件权重。
- `main_reg.py` 与包装脚本新增默认关闭的 `--truncated_scale_balanced`，仅接受canonical截顶类六目标bbox_residual配方。保留原加权标准化SmoothL1；先反变换bbox残差为真实尺寸，再仅对长/宽/高增加0.05权重的加权相对L1项，比例目标不额外除以自身值。拒绝与通用相对、对称或角点损失混用，避免重复/错误归一化。
- 选best使用验证集：每样本尺寸相对误差、比例绝对误差按原权重汇总，再在三档各自取均值，最后三档等权。train/val均要求三档标签齐全；测试标签与误差不参与选模。history保留旧标准化指标并增加尺寸相对项及三个val_scale分数，config/checkpoint记录实验配方与系数。未开启时原行为不变；新训练目录用 `v7_scale_trial`，结束后自动做metadata和geometry测试。
- 新增8项CPU测试，包括物理尺寸反变换、比例不进入新增项、单位/目标顺序一致性、等档而非按档样本数选模、无效标签/参数拒绝、配方隔离，以及小模型两轮验证新旧选模排序确实不同。合计96项相关测试通过；现有100份截顶测试点云哈希和全部记录与v7同集快照一致，真实800/100/100及三档预检查通过。
- 本机没有CUDA/spconv，未实际重训或宣称精度提升；仅准备并同步Windows配套脚本，由用户同步Ubuntu后启动。不需要重生成/增强或重启服务，运行与日志命令见 `scripts/README.md`。

### 未发布（2026-10-25）：v7同集复测准备

- 核对十三类v7日志，各类均完成100轮；多类各自测试报告的相对误差上升，但新旧测试样本与尺度/形状分布不同，不能据此认定同集退步。圆塔测试总高/檐口直径范围由v5的约0.14-0.57扩为v7的0.035-1.46，水平单独缩放改变了整体比例；该现象与噪声实际尺寸变化是待验证的影响因素，不是已完成因果实验的结论。暂不重生成、重训或切换权重。
- `main_reg.py` 测试模式新增可选 `--eval_output_dir`，分离checkpoint输入目录与报告输出目录，拒绝权重目录及非空结果目录；未指定时保留原行为，不改训练/预测配方。
- 新增 `compare_ptv3_reg.py`：只取Cuboid、TruncatedPyramidRoof、FourStageRoundTower的100份当前测试点云；旧版v4/v4/v5分别与v7比较。复制300份测试数据和标签形成快照，记录输入及模型哈希，以固定2048点、seed 42、batch size 4串行执行metadata/geometry两阶段共12次测试，各模型沿用自身checkpoint统计，不重估训练均值方差。
- 输出逐参数及分尺度MAE/RMSE/MAPE/P95、v7胜率和平局率；按同文件、相同真值配对，真值不一致直接停止，metadata阶段要求全部样本有预测。geometry阶段缺失预测单列失败，保留原始朝向诊断；无配对样本的误差留空，不隐去失败或混合尺寸和比例求一个总误差。结果目录拒绝覆盖，不修改原点云、标签、checkpoint或原测试报告。
- 相关测试88项通过，包括隔离输出、原报告不变、失败可见和使用测试替身的完整串行流程；真实数据只读预检查确认300份点云、六套checkpoint/config均存在。当前Windows环境为CPU版PyTorch、无CUDA和spconv，未运行真实GPU复测，不报告模型胜负。Ubuntu操作和返回结果目录见 `scripts/README.md`。

### 未发布（2026-10-23）：十三类水平尺度分档采样

- 十三类训练基元按未旋转网格 XY 包围盒最大边分为 6-15、15-25、25-40 米三档，档内均匀抽取 0.1 米目标值；目标分别留在 6.1-14.9、15.1-24.9、25.1-39.9 米，避免输入精度使边界跨档。圆形按直径、圆塔按包含檐口的直径、双人字按整体包络衡量；随机旋转后的世界坐标包围盒不受 40 米限制。
- 保留各类基础形状采样，在其后统一缩放相关水平尺寸，内槽、短屋脊、圆塔顶部和檐口半径均包含在内。不额外排序长宽；比例、夹角与原竖向采样规则不变。半圆柱拱高仍由宽度决定。L形原独立长宽网格和圆塔原八尺寸统一倍率成为基础形状生成步骤，最终水平尺寸以分档为准。三棱柱和手动输入范围不变。
- 两个批量生成路径均按样本序号轮换档位，连续记录各档数量差不超过 1；追加仅作用于新增样本，失败/取消及原有样本可能改变最终统计。样本记录层新增 `horizontalScaleBand` 和 `scaleSamplingVersion=horizontal_strata_v1`，不改 `params`、800/100/100 划分规则或训练脚本。
- 新增隔离测试执行生产随机分支与分档块：15 个名称项（13 类、穹顶旧名称、三棱柱豁免）共 54,000 组，验证范围、档内覆盖、随机档分布、依赖水平尺寸同比例、非水平参数不变及批量轮换；使用输入精度与包络测试替身，不等同于完整 Qt 信号或真实 QGIS 网格生成验收。另通过原有 L形采样回归 6 项及 `randomizer/datasetgen/dock` 源文件语法检查，只有工具链弃用警告。
- 未构建 DLL，未生成或覆盖数据，未修改增强/训练/服务或线上权重。用户自行编译后另选目录生成，保留旧测试数据再做可比评估；本次不承诺分档一定提高预测精度。

### 未发布（2026-10-23）：LHouse取消缺口专门加密

- 按用户要求取消 L形两条缺口顶面边线的 8% 额外采点，删除不再使用的 sampleLHouseNotchEdgePoints 函数。缺口内墙不再固定占 24%，内墙和外墙改为按三角面总面积分配普通墙面采样预算，各组内部仍调用原 sampleGroup 面积加权采样，不给拐角点增加特殊配额。
- 初始总预算沿用普通平顶模型约 60% 顶面、40% 墙面，整数取整余量交给顶面。例：总长20/总宽10/翼部长比0.4/翼部宽比0.5/高度5米、2048点，初始顶面1229点、内墙177点、外墙642点；内墙数量随几何面积变化，不是固定比例。外墙遮挡及后续补采样会改变最终各组比例，不能把初始预算写成最终数据集占比。
- 保留原遮挡策略：只有外墙进入 applyBoxOcclusion，内墙仍与顶面一起保留；这次只取消定向加密，没有同时取消或扩大删面，也不宣称数据已是严格的可见表面均匀采样。底面剔除、2048等目标点数的最终复采样、坐标姿态、归一化、metadata流程及其他十二类生成逻辑不改。
- 新增3项采样配额检查，直接执行生产 LHouse C++ 分支，以既有几何分类/面积/采样函数的替身隔离配额计算；覆盖4组面积与4种点数、普通顶面/墙面预算、内墙随面积变化、无额外边线和最终复采样入口保留。这不是实际点云空间分布或 QGIS 导出验收。3项配额、3项十万次随机参数、11项朝向检查均通过，exportpointcloud.cpp语法检查通过。
- 本次不编译 DLL，不重新生成/覆盖数据，不增强、不训练、不替换当前模型，不同步 Ubuntu 或重启服务。用户编译后新生成的点云同时采用前一步40米随机范围、0.01比例与本次普通采样；如用于论文消融需分别控制变量，不能声称新旧变化仅由取消加密造成。

### 未发布（2026-10-23）：LHouse随机尺寸与比例采样

- 仅修改 LHouse 随机生成分支。按用户最新要求将长宽随机上限确定为 40 米，而非 50 米：总长 15.0-40.0 米、总宽 6.0-40.0 米，保留原下限，各自从 0.1 米离散网格独立均匀抽取。不是先生成大数再截断到上限，不人为加入中心偏置；不额外强制长大于宽，现有完整朝向算法已有宽大于长与方形检查。
- 翼部长比 0.25-0.65、翼部宽比 0.35-0.60 使用整数百分比生成，实际步长为 0.01。保留缺角面积占比至少 16% 的几何要求，拒绝不合法组合时同时重抽两个比例，替代旧的固定长度比、最多重抽宽比 20 次流程，避免宽比单边偏置和重试耗尽仍输出不合格组合。合法二维网格等概率，不宣称两个比例各自边际分布完全均匀。
- 高度仍为 2.5-7.0 米，其余类别、随机姿态、手动输入范围、点云采样与删面、Python 增强、训练损失、参数定义、对齐和模型路径均不改。本轮没有重新生成或覆盖数据，没有训练、同步 Ubuntu 或重启服务；用户自行编译 DLL 后仅对新生成样本生效。
- 新增直接执行生产 LHouse C++ 采样分支的十万次检查，使用无 Qt 的固定种子 RNG/输入框替身，不当作 QGIS GUI 或实际导出验收；检查尺寸网格覆盖、边界堆积、比例精度、缺角约束及合法比例组合分布。朝向检查扩展到 15x40、40x6、40x40 米，以覆盖新尺寸域。
- 最终 40 米范围下的 3 项十万次采样检查、11 项朝向检查均通过；parammodeler_randomizer.cpp 语法检查和 git diff --check 通过。未构建插件 DLL，未做 QGIS 现场验收。

### 未发布（2026-10-22）：LHouse稳健尺寸训练结果与插件选模

- 取回 robust_bbox_trial，800/100/100 划分、seed=42、100 轮完成，best checkpoint 确认第 99 轮、selection_score=0.06712759，训练耗时 00:30:28.3。保留原五目标、物理辅助单位和普通损失，corner loss=0；仅改变 XY bbox 辅助特征及其体积/长宽比派生量，checkpoint 保存 `canonical_bbox_mode=lhouse_xy_quantile_005_995_v1`，Z 和 scale 不变。
- 与 axis_scale_trial 的 val/test 标签逐项一致，geometry 测试均接受 100/100，方向诊断一致。外长 MAE 0.54004 → 0.34315 米（降低36.5%），外宽 0.24232 → 0.10731 米（降低55.7%）；缺角长比 0.01097 → 0.01040，缺角宽比 0.00880 → 0.01009，高度 0.12111 → 0.12305 米。验证分数 0.08761 → 0.06713，验证集长宽同样改善；不以混合米制/比例的 Mean MAE 代替逐参数比较。
- 固定共同外框左下角、使用相同局部方向，仅计算参数引起的内拐角误差：均值 0.49250 → 0.38725 米，P95 1.16284 → 1.06172 米，最大 2.08289 → 1.28212 米，64 份改善。该指标不含方向或平移误差，不是点到面残差。中心对齐且计入几何朝向的拐角均值仅 0.30593 → 0.30065 米，P95 0.68193 → 0.76641 米，不能声称拐角全面解决。
- 第 67 份外长真值 15.10 米、上一版 17.00、本轮 16.43；缺角长比 0.56080 → 0.59508，真值 0.60，仍有尺寸残差。第 4 份仍短约 0.97 米，第 88 份没有全面优于上一版，第 44/93 份需保留为退化样本。只有单 seed，且合成测试集已反复查看，不当作真实点云或独立论文泛化结论。
- 插件公共选模函数仅将 LHouse 改为 `_robust_bbox_trial_normals`，同时覆盖本机 CLI 和局域网/Tailscale JSON 请求；其他十二类、分类器、全局后缀、几何校正与定位逻辑不改。旧 axis_scale/corner/v4 权重和数据不覆盖，corner_trial 不部署；新增新目录选择与缺少 checkpoint 不回退检查，并更新 C++ 选模断言。
- Windows 推理目录的 main_reg.py、canonical_orientation.py、ptv3_server.py 与仓库版本一致；服务已有 model_suffix 和 input_coordinates 透传，无需增加新服务选模规则或环境变量。Ubuntu 必须同步配套脚本，保留训练生成的 robust_bbox_trial 目录，再重启现有 8008 服务；具体同步、重启和验证步骤写入 scripts/README.md。
- 30 项训练/服务选模、14 项辅助单位/特征、17 项 canonical 管线、11 项方向检查，共 72 项 CPU 检查通过；git diff --check 通过。C++ 选模断言已更新，但未编译执行 C++ 测试或插件 DLL，也未做 QGIS 验收。
- 本次 SSH 到 xubo@100.70.215.84 认证被拒绝，读取 /health 超时；用户随后确认由自己同步 Ubuntu，后续不再操作远程。没有远程修改文件、终止进程或重启服务。插件源码已接入，DLL 由用户自行编译，实际远程权重以回归响应 model_log_dir 为准；CPU 检查与现场部署状态分开记录。

### 未发布（2026-10-21）：LHouse物理辅助量格式

- 新增checkpoint字段canonical_aux_units，missing/legacy保持旧行为，physical明确表示物理场景bbox。L形单类实验入口自动为新训练添加physical，其他已部署模型及默认后缀不迁移；原axis_trial不改写，另存axis_scale_trial重训，不能直接重解释旧权重。
- 数据集在转正后，根据metadata.normalization识别归一化TXT，以原物理scale恢复xyz跨度；物理坐标不重复缩放。后续bbox体积、长宽比、对角线及归一化bbox均由一致的物理跨度派生；原五个目标、损失、方向规则、scale及数据不变。仍使用全点跨度，噪声/离群点会影响bbox，不把它等同于真值尺寸。
- 插件回归请求和本机PTv3 CLI显式声明input_coordinates，服务以可选physical/normalized字段透传。新physical权重在远程无metadata且未声明坐标类型时拒绝，normalized还要求有限正物理scale。旧模型不因新增字段改变行为，未知单位版本拒绝静默回退。没有扩展参数界面或修改几何对齐。
- 9项辅助量、22项canonical与27项训练/服务CPU检查通过，覆盖训练/测试一致、normalized与physical同云一致、派生体积/比例、metadata自动识别、显式远程声明、旧checkpoint兼容及缺失/非法尺度。parammodeler_pointnet.cpp语法检查通过，未构建DLL或做HTTP/QGIS联调。
- 实际800份L形训练记录验证xyz按scale、体积按scale三次方换算，标签/scale/长宽比不变；100对等价测试坐标表示换算后最大bbox差3.8147e-6场景单位。明细和最终源码哈希保存 `evaluations/2026-10-21-lhouse-aux-units/`；只是输入单位验证，不是新训练精度。
- main_reg.py、train_ptv3_reg.py和ptv3_server.py核对原文件哈希后同步到E:/pointnet/ptv3_simple，Ubuntu仍需用户同步；新训练命令、部署前的插件编译与服务重启要求已写入scripts/README.md。没有重新生成/增强数据、启动GPU训练、替换权重或切换模型。
- 当前axis_trial几何测试中，缺角长比MAE=0.01196/R2=0.97864，缺角宽比MAE=0.01064/R2=0.93696。宽比绝对误差略小，但长比相对于自身变化范围解释得更充分，不仅凭MAE判定谁更好。

### 未发布（2026-10-21）：LHouse方向实验结果与尺度限制

- 取回axis_trial，100轮训练完成，checkpoint最佳第92轮、验证分数0.09588235，训练耗时00:26:57.1。checkpoint确认LHouse新开关和完整方向版本有效；metadata与geometry测试各100份，几何失败0、方向中位数0.5°/P95 2°/最大3°。
- 同标签旧v4到新geometry：外长MAE0.8817到0.5570（降低36.8%），外宽0.7881到0.2351（降低70.2%），缺角长比0.03151到0.01196，缺角宽比0.03899到0.01064；高度0.0972到0.1459，反而增大50%。验证集高度也退化，不以平面改善掩盖它。
- 外框中心对齐后的内拐角平均误差1.0206到0.3521米，80份改善/20份变差；固定共同左下原点时为1.0897到0.5807米，69/31。后者计入几何朝向、不含插件平移，不是点到面RMSE。旧v4按真值朝向给有利对照，不能把这些米制数直接当成插件定位精度。
- 第4份参数明显改善；第67份宽度改善但长度从16.53变17.01米，偏离真值15.10更多；第88份宽度等改善，但共同原点内拐角从0.307到0.361米。原先第4份约0.42米定位问题本轮未验证，仍需独立处理。
- 发现canonical路径由归一化TXT重算bbox辅助量，旧LHouse却用metadata物理bbox，辅助量尺度也随本实验变化，例如bbox_z均值4.728到0.372。这不是严格的“只改方向”消融，前面该表述不够严谨。需要统一训练/推理单位，并核验物理坐标输入；当前只证实相同归一化合成测试上的成绩，不直接替换线上权重。
- val/test新旧各100标签一致，测试均与当前metadata匹配；没有历史点云逐点哈希，保留可比性限制。对照文件、输入哈希和详细范围保存 `evaluations/2026-10-21-lhouse-axis-results/`。本次只分析并保存报告，没有改训练/推理代码、构建DLL、部署服务或替换默认模型。

### 未发布（2026-10-21）：LHouse单类完整朝向实验

- 新增显式 `--lhouse_canonical`，仅允许单类LHouse、canonical开启；训练目标、损失、采样与选模规则不变。实验目录 `ptv3_reg_lhouse_axis_trial_normals`，不覆盖v4、不改默认模型，不重新生成或增强数据。
- 训练按metadata完整rz旋转，标签维持原五参数，不套长短边交换或180°折叠。几何推理用现有稳健矩形轴加平顶外侧四角支撑辨认缺角，支持不足或无明确缺角则拒绝。初版内侧窗口容易混入密集缺角边缘，验证集上改为外侧四分之一区域，之后固定规则检查测试集。
- 配置和best checkpoint保存 `lhouse_canonical` 与 `lhouse_full_yaw_v1`，测试/推理按checkpoint自动启用；旧模型无标记时继续原行为，其他类别不变。没有修改插件对齐或参数界面。
- 单类训练结束后自动测试metadata及几何估计朝向，后者分开保存test_geometry报告，记录接受/失败与完整方向误差；新增中心对齐后的L形六顶点和内拐角米制误差，不包含插件平移。不增加拐角训练损失，本轮只隔离方向处理变量。
- 方向模块预检覆盖原始/增强val与test各100份，共400份，均接受且未出现90°/180°翻转。增强test方向误差中位数0.5°、P95 2°、最大3°；增强val中位数约0.407°、P95约1.664°、最大3.5°。结果及源码哈希保存 `evaluations/2026-10-21-lhouse-axis-preflight/report.json`。验证集参与窗口开发，测试只在固定后测量；仍是当前合成数据，不能作为真实点云泛化或新回归精度。
- 22项canonical/数据管线/推理CPU检查及26项训练/服务检查通过，覆盖旧模型跳过、新标记与完整姿态、方向不确定报错、180°失败不被折叠、米制角点和训练命令仅多实验开关。训练入口dry-run确认只训练L形并执行两套测试。三个脚本已核对旧文件后同步到 `E:/pointnet/ptv3_simple`；Ubuntu同步及GPU训练由用户执行，尚未启动训练、构建DLL或替换线上权重。

### 未发布（2026-10-21）：v4回归目录名简化

- 将Windows `E:/pointnet/ptv3_simple/logs` 下13个 `ptv3_reg_*_v4_canonical_normals` 目录改名为 `ptv3_reg_*_v4_normals`；先检查全部目标不存在，再同目录重命名，不覆盖其他版本。圆塔v5、分类目录、权重和训练配置不动，配置哈希及checkpoint文件大小逐目录核验一致。
- 插件默认后缀、“恢复默认值”改为 `_v4_normals`；即使已有canonical迁移标记，也会把旧默认 `_v4_canonical_normals` 转为新名，其他自定义后缀保留。服务默认后缀和评测入口同步；本机 `ptv3_server.py` 原先与仓库一致，已同步更新。
- 只改名称，不取消canonical训练或推理设置，不重训、不改当前对齐逻辑。历史日志、冻结评测结果中的旧路径作为当时记录保留，不回写。Ubuntu目录、环境变量或服务进程未操作，部署步骤已补入 `scripts/README.md`。
- 25项训练/服务CPU检查通过，包含新默认、空环境变量回退、自定义覆盖以及13类v4命名仍保留canonical训练标志；配置源文件语法检查通过。未构建插件DLL或进行线上推理验收。

### 未发布（2026-10-21）：L形缺墙方向水平定位

- 仅修改LHouse的自动XY参考，不改高度、缺角比例、预测尺寸、朝向、训练、服务或微调规则。已有可靠外墙的方向保留原拟合坐标；只在未拟合到外墙的方向补顶面外缘。
- 复用凹陷外框的分段平顶外缘方法，改为通用函数并增加按轴启用参数；凹陷调用默认仍处理两轴，其数值路径不变。顶面沿边分8段，至少6段支撑充分、边缘散布符合条件才采用，不以密集缺角边线或单个最小点确定外框。
- 只接受有支撑的小幅向外修正，若原底部参考比候选更靠外则保留原参考；覆盖不足、边界缺失或候选异常时回退，不用预测尺寸推算不可见边缘。
- 同100份增强点云、固定真实类别和metadata朝向：水平误差中位数0.2059 → 0.1334米，P95 0.5685 → 0.4016米，66改善/1变差/33不变。唯一变差为sample_00100，增量约0.0158米；69份采用顶缘候选，其中2份坐标未实际变化。两种形状组的高度逐样本不变。
- 真值形状RMSE中位数0.2152 → 0.1999米，65改善/2变差/33不变；原预测形状组合RMSE中位数0.4152 → 0.4176米，26改善/41变差/33不变，最大增量0.1261米，跨样本P95 0.8247 → 0.8908米。定位改善不能等同于预测形状贴合改善，仍需分别看两类指标。
- 新结果保存到 `evaluations/2026-10-21-alignment-lhouse/`，前五轮目录保留。增量比较使用 `comparison-indented-outer.csv`，`comparison.csv`仍为相对v2.4.0的累计结果；这批数据用于开发回归，不作为未知朝向、真实点云或独立论文测试精度。
- 补充L形平顶、密集缺角边缘、缺任一外墙时保留另一坐标、两轴均锁定、更靠外底部参考及顶面覆盖不足检查。未构建插件DLL，用户自行编译并重启QGIS后，在参数估计窗口重新执行“一键完成”；几何校正保持关闭即可，不需要重新训练或重启Ubuntu服务。
- 最终5200条均有效、52组各100份，其余十二类4800条与上一轮逐字段完全一致；L形高度逐样本不变，最终源码哈希匹配。2600条baseline/shape残差与覆盖率和v2.4.0一致，1300份原始回建RMSE均低于1e-6米。独立平面拟合、对齐几何、坐标转换和两处插件源文件语法检查通过；临时评测编译文件已清理，未做QGIS GUI验收。

### 未发布（2026-10-20）：凹陷长方体外框水平定位

- 仅调整IndentedCuboid的外框XY参考，不改既有顶缘高度、内槽定位方法、长宽高/槽深等预测尺寸、朝向或其他十二类；不训练、不更换权重、不构建插件DLL。
- 完整点云轮廓作为回退，避免稀疏底部切片决定左下角。顶面沿边分8段，至少6段有足够点且外缘位置一致时，用分段最外侧点的中位数细化边界；单个极值、覆盖不足、散布过大或异常位移不采用。
- 原顶缘以下取点拟合外墙并按直立结构细化XY；检查候选墙外侧的顶面支撑，排除内槽壁。没有可靠墙面时保留顶缘或完整轮廓参考，不根据预测长宽反推缺失边缘。
- 外框定位后仍执行原有内槽独立定位与合法范围换算；本轮不修改内槽尺寸或让它随外框刚性移动。极端预测尺寸导致的容纳范围限制仍保留。
- 新结果写入 `evaluations/2026-10-20-alignment-indented-outer/`，之前四轮结果保留。保持几何校正关闭即可验证；用户自行编译并重启QGIS后，在参数估计窗口重新执行“一键完成”。
- 同100份合成点云、固定真实朝向：外框水平中位数0.3418 → 0.1778米，P95 0.6683 → 0.5429米，99份改善/1份不变；高度逐样本完全不变。内槽角点XY误差中位数保持约0.0536米，逐样本差异小于1e-6米，内槽顶面Z误差不变。
- 原预测形状组合RMSE中位数0.2193 → 0.2127米，81份改善/18份变差/1份不变，最大增量约0.061米；不据此宣称全部残差改善。83份采用顶缘、59份采用外墙，其中43份两者均采用。水平尾部偏差仍在，这批数据用于开发回归，不作为独立论文测试结论。
- 最终52组各100份均有效，其余十二类4800条记录与上一轮逐字段完全一致；2600条baseline/shape残差与覆盖率保持v2.4.0一致，1300份原始回建与源码哈希检查通过。独立平面拟合、对齐几何和坐标转换测试、两处插件源文件语法检查通过。保存 `comparison-first-gable.csv` 对比上一轮，`comparison.csv`保留累计对v2.4.0结果，未构建DLL或做QGIS交互验收。

### 未发布（2026-10-20）：双人字第一房体三维角点

- 只修改TwoGableHouses的自动平移参考；保留预测尺寸、朝向、连接关系及其他十二类定位，不训练、不更换权重、不构建插件DLL。
- 外墙仅在原檐口高度以下取样，前坡仅在点云前端的局部X范围取样；宽度由该范围内的点云估计，不使用整个转折房屋的Y跨度。复用现有平面拟合、三平面求交和外墙识别，不新增生产CPP。
- 首个窄檐口带方案在开发对照中出现高度退化，未作为最终结果采用；改为由第一房体高处点估计屋脊参考，再取前坡内部区域，避开墙面混合点。该参考只用于选点，不回填屋脊参数。
- 新三维定位路径按已有直立结构约束外墙竖直、前坡沿第一房体水平长轴不升降，避免拟合噪声产生的假倾斜被外推放大；其他类别的墙面拟合和屋面逻辑不变。
- 为避免新拟合大幅跳动，高度与原檐口参考相差超过点云高度1%时沿用上一轮定位；它只是候选一致性门限，不是模型高度的UI限制，也不把预测回退参考误称为独立观测。
- 有可靠前墙和屋面时，由前坡与外墙确定三维檐口角点；没有端墙则固定原X坐标。没有前墙、平顶退化、拟合不足或异常交点时保留上一轮墙面/预测檐口定位，不擅自改预测高度或移动第二房体。
- 独立检查覆盖屋面噪声、较高且更密的第二房体干扰、缺端墙保留X、缺前墙回退、无屋面和平顶退化。结果另存 `evaluations/2026-10-20-alignment-first-gable/`，不覆盖前三轮记录；用户自行编译后在参数估计窗口重新执行“一键完成”，几何校正可保持关闭。
- 与上一轮同100份点云对比：真值形状水平定位中位数0.0734 → 0.0550米、P95 0.2230 → 0.1819米；高度中位数0.0694 → 0.0475米，P95维持0.1468米。60份采用新角点、40份保留旧定位；高度35份改善/25份变差/40份不变，并非逐样本全部提升。
- 原预测形状组合RMSE中位数0.6220 → 0.6183米，34份改善/16份变差/50份保留；高度中位数0.1245 → 0.1218米。形状弱项仍未解决，点到面P95的跨样本尾部仍有上升；同一批数据参与了开发调试，不作为独立论文精度结论。
- 最终52组各100份均有效，1300份原始几何回建及源码哈希校验通过；其余十二类4800条记录与上一轮逐字段完全一致，2600条baseline/shape结果与v2.4.0一致。保存与上一轮的 `comparison-horizontal.csv` 及累计对v2.4.0的 `comparison.csv`。原平面拟合、对齐几何、坐标转换检查和两处插件源文件语法检查通过，未构建DLL或做QGIS交互验收。

### 未发布（2026-10-20）：圆塔及两类房屋水平定位

- 在下方第一阶段优化之上，只补充圆塔、L形和双人字的XY定位，不改训练、服务、预测尺寸、既有高度参考或其他模型；保留双人字仅对齐第一房体的约定。
- 圆塔从多个互不重叠的高度层拟合圆弧，检查半径范围、径向残差以及至少三层圆心的一致性；只有多数候选支持同一中心才采用，失败回退完整轮廓中心。拟合半径仅用于识别，不写回底座/檐口参数。
- L形及双人字在左下外边界附近拟合竖直外墙，在既有顶面/檐口高度求交点；拒绝斜屋面和第二房体的斜墙。某方向缺墙时保留该方向原定位，不借用另一端预测尺寸推算左下角。
- 新增部分圆弧、不同高度同轴/不同轴、第二房体干扰、缺单面墙且保持另一坐标、只有屋面不伪造墙面等独立检查。保留第一阶段评测目录，后续结果写入 `evaluations/2026-10-20-alignment-horizontal/`；未构建插件DLL，用户自行编译后在估计窗口重新执行“一键完成”验证。
- 固定真实朝向、真值形状的100份同数据对照：圆塔水平中位数0.3043 → 0.0154米，P95 0.7166 → 0.0516米，99份改善/1份变差；双人字0.2100 → 0.0734米，P95 0.6154 → 0.2230米，同为99/1；L形0.2196 → 0.2059米，52份改善/2份变差/46份回退不变，水平P95仍0.5685米，缺墙下的剩余偏差未解决。
- 原预测加定位的RMSE中位数：圆塔0.2789 → 0.2495米，L形0.4289 → 0.4152米，双人字0.6406 → 0.6220米；分别有27、17、37份残差上升，不等同于定位或预测全部改善。三类高度逐样本完全不变，其余十类4000条记录与第一阶段完全一致；5200条有效结果、1300份原始回建及最终源码哈希校验通过。不把固定metadata朝向的合成开发对照当作真实点云精度。

### 未发布第一阶段（2026-10-20）：仅自动对齐参考优化

- 以已推送的 v2.4.0 为不可覆盖基线，只修改自动平移参考，不改分类、朝向回填、训练数据、权重、参数估计目标或预测尺寸；几何校正开关不参与新定位。手动对齐、内槽独立定位、角点固定伸缩及圆塔/双人字原有定位规则保留。
- 凹陷外框从外侧顶缘筛选有点集支撑的高度，排除内槽底面，不再直接使用最高点。两类人字、金字塔和截顶屋顶复用已有平面拟合能力，在靠近外侧的屋面带拟合并外推檐口；拒绝墙面/水平顶台及弱候选，无法可靠识别时保留原有基于模型檐口偏移的底部定位回退。
- 圆柱、圆锥圆柱、穹顶圆柱用低层可见圆弧拟合圆心，通过现有 Eigen 求解并做稳健迭代、径向残差与角度覆盖检查；不修改预测半径。失败时回退完整轮廓中心，而非遮挡底部切片中心；仅改变对齐用包围盒的 XY 中心，评估 CSV 的实测全点云 bbox 保持独立。
- 半圆柱以已知朝向下的 YZ 圆弧剖面估计横向边界与檐口。先由高处点集给出候选，再用全部合格径向内点重拟合，避免高度截取造成拱面变平、檐口下偏；退化或支撑不足时保留旧路径。估计的剖面半径只用于定位，不写入宽度控件。
- 补充顶缘/槽底干扰、墙面缺失、截顶平台、圆弧离群点、短弧/直线退化、平移圆心及缺失半边拱顶检查；原28项平面拟合、对齐几何与坐标转换检查通过。两处插件源文件语法检查通过，未编译插件 DLL。
- 对同一13类1300份增强点云重跑四组共5200条评测，并用1300份原始点云核验几何回建。对照工具核对预测、配置、metadata 哈希一致，全部2600条 baseline/shape 结果与 v2.4.0 相同，确认变化来自定位而非预测形状。结果保存在 `evaluations/2026-10-20-alignment-refined/`，原基线目录保持不变。
- 真值形状定位中位数：圆柱/圆锥/穹顶水平 0.222/0.362/0.501 → 0.010/0.008/0.010 米，三者每类100份均改善，水平 P95 分别降至 0.029/0.025/0.028 米。半圆柱水平 0.556 → 0.099 米，P95 1.571 → 0.271 米；竖向中位数约0.009米、P95约0.029米，原中位数接近零主要包含预测檐口回退，不视为原几何识别已成功。
- 凹陷/截顶/金字塔/普通人字/非对称人字的竖向误差中位数依次为 0.485/0.467/0.272/0.174/0.196 → 0.005/0.043/0.034/0.044/0.034 米。凹陷和金字塔各100份定位均改善；其他屋顶有少数定位变差，明细记录数量与最大增量。预测加对齐的 RMSE 中位数普遍下降，但普通人字24份、非对称12份、半圆柱13份等仍出现表面残差上升，不能声称逐样本全部改善。
- 这些是固定 metadata 朝向、已知类别、同一合成测试集上的开发回归对照；没有重新执行网络推理或 QGIS GUI 验收，也不作为独立留出集的论文泛化结论。圆塔约0.304米中心偏差、L形/凹陷外框部分水平偏差等未由本轮解决，不通过修改预测形状掩盖定位问题。

### v2.4.0（2026-10-20）：交互约束、点云着色与对齐评测基线

- 发布插件源码版本 v2.4.0，汇总上一提交以来的分类 v6 默认配置、圆塔檐口线框过滤、实际隆起高度 middleRise、尺度扩展、实时 RMSE/P95 叠加和对应训练/服务兼容检查。保留各历史条目的实施时间和当时部署状态；本版不自动切换远程权重。
- 圆塔微调改为保留其他独立尺寸：扩大底座半径不会推大檐口外半径，缩小基础高度不会压缩檐口厚度或隆起高度，达到几何边界时只限制当前编辑值。相关滑块刻度固定，重复越界拖动恢复真实数值位置；约束先于高度方向补偿执行，避免按被拒绝的输入产生位移漂移。预测/随机批量更新仍可整体替换参数。
- 凹陷长方体深度滑块刻度固定；手动缩小外高时保留槽深，以一个输入精度单位的底厚限制当前外高。例如外高 10、槽深 6，外高缩到 6.01 后停止，回增时槽深仍为 6。直接编辑槽深仍不能穿底；保留原有内槽角点伸缩、外框长宽调整时固定内槽位置和批量回填规则。
- 三维点云着色改用独立于基元预测的局部邻域平面/法向和上下层判断，补充底面、薄层、平顶、拱顶及重复采样检查。覆盖 13 类原始/增强点云的离线运行，不把颜色展示当作有真值的语义分割精度。
- 完成圆塔 v5 日志检查：100 份增强测试中 baseRadius MAE=0.3373 米、MAPE=3.334%、R²=0.9907，middleRise MAE=0.0496 米、R²=0.8944。字段定义和数据尺度已变，不与旧 middleBulge 的误差直接比较；未因此修改分类或其他类别权重。
- 新增可复现的四组对照评测，直接链接网格、点云、参数映射和残差函数；平移调度按插件逻辑复现，LHouse 使用与现有网格等价的六墙面模型。13 类各 100 份增强点云，四组共 5200 条有效结果；额外 1300 份原始点云的真值回建 RMSE 全部低于 0.000001 米。日志真值与当前标签一致；尚无训练时逐点文件哈希，不能据此证明点云内容从未变化。
- 评测固定真实类别和 metadata 朝向，使用其他 12 类 v4 canonical、圆塔 v5 的已有预测，不含重新网络推理、几何估计朝向、QGIS 控件限幅/舍入和 GUI 交互。定位误差对比生成原点，而不是算法自己选择的两个锚点。单向残差包含离群点，不能将四组残差相减视为独立误差贡献。
- 真值形状自动对齐的水平误差中位数：半圆柱屋顶 0.556 米、穹顶圆柱 0.501 米、圆锥圆柱 0.362 米、圆塔 0.304 米；圆锥圆柱水平 P95=2.123 米。凹陷/截顶金字塔竖向误差中位数为 0.485/0.467 米，主要向上。内槽世界角点水平误差经独立定位从原预测 0.251 米降至 0.054 米，但顶面仍受外框上移影响。双人字形仅对齐/仅形状 RMSE 中位数为 0.274/0.606 米，形状预测仍是重点。
- 结果、逐样本明细和核验记录保存到 `evaluations/2026-10-20-alignment/`，复现入口为 `scripts/evaluate_alignment.ps1`。v2.4.0 明确保留这些未解决问题，作为下一轮只改对齐、不重训的比较基线；此次尚未实施新的高度参考或圆形中心算法。
- 验证：高度方向/尺寸联动、对齐几何/坐标转换独立检查通过；评测程序完成 52 组各 100 份有效样本汇总、源码哈希与原始网格还原校验。本次发布前另通过 20 项圆塔训练/服务 CPU 检查和 6 项中文界面/翻译检查。未构建插件 DLL，未声称完成完整 QGIS 实机验收。

### 2026-10-19：圆塔鼓包改为实际隆起高度

- 扩大随机圆塔的整体尺度：先按原范围采样八个尺寸，再统一乘以均匀随机倍率 0.5～2.0，最后写入控件，避免单独放大半径而压扁造型。理论底座半径约 2.5～24 米、中段高约 0.5～6 米；保留原有形状比例，控件舍入有轻微误差，最终尺寸不是均匀分布。现有数据、权重和训练/增强脚本不变，用户须编译后替换生成数据。

- 按用户要求取消中段顶部半径相对檐口外半径 2%～35% 的隐藏截断，仅保留 `0 < middleTopRadius < eaveRadius`。输入框/滑块联动此边界，网格直接使用有效输入值；训练标签检查同一关系。此后增加上述统一尺度变化，基础造型采样仍沿用原范围。

- 将 FourStageRoundTower 的 `middleBulge` 替换为 `middleRise`（米），总计仍八参数。中段采用三次贝塞尔精确表示 `z=baseHeight+H*t+4*d*t*(1-t)`，径向线性插值；中点最大相对隆起为 d，上下圈位置固定。穹顶、底座、檐口、尖锥和线框规则不改。
- 输入/导出/数据标签/回填统一使用新字段；界面范围随 H 为 `0～H/4`，精度 0.001，首次有效高度默认 `0.10H`，后续保留合法实际尺寸，超限收缩。随机生成采用 `0.03H～0.20H`。该范围来自候选曲线单调约束和实验采样选择，不声明为真实建筑标准。
- 训练配方改为 middleRise，并拒绝缺少新标签、混合旧 middleBulge、非有限值及越界隆起。插件本机/远程响应和服务显式拒绝旧塔参数，避免把系数当成米数；新塔权重未训练，默认模型路径未切换，当前旧塔权重在新版插件中暂不可用。
- `train_ptv3_reg.py`、`ptv3_server.py` 已核对差异并同步到 `E:/pointnet/ptv3_simple`；通用 main_reg.py 无需修改，augment_dataset.py、数据和 checkpoint 未动。使用说明、中文资源及 README 同步新定义和重建流程。
- 检查：20 项训练/服务 CPU 检查、6 项翻译/UI 检查通过；独立 C++ 高度联动/坐标兼容/线框检查通过；实际 BuildMesh 圆塔网格覆盖 3 种高度 × 5 种隆起，确认连接圈、中点隆起、零/上限形状及非法值拒绝；增加 0.5/1/2 倍八尺寸缩放后的逐顶点一致性检查。相关插件源文件语法检查通过。未构建插件 DLL、生成新数据、运行 GPU 训练或部署 Ubuntu。

### 2026-10-16：残差原生浮窗显示回归修复

- 用户反馈新增指标后模型和点云不可见。原生工具窗口包含跨窗口transientParent绑定及全局事件过滤/零延时同步，存在影响嵌入Qt3D窗口层级和暴露状态的风险；尚未在完整QGIS中定位唯一触发路径，原离屏文字检查不足以排除该回归。
- 移除原生QLabel浮窗、winId/transientParent操作与应用事件过滤，改为在既有rubber-band渲染层中绘制小块屏幕空间文字纹理。仅添加独立叠加实体，不创建窗口、修改相机、清空帧缓冲或调整模型/点云图层。视口尺寸信号按模型根实体生命周期自动断开，清空场景时同步释放叠加资源。凹陷长方体固定内槽行为和残差数学定义不变。
- 新增实际OpenGL合成回归检查：800×600、320×240、1280×720各测试DPR1/2；全部保留红色测试几何及青色测试点，指标区域外像素逐点与无指标基线相同，并验证不新增原生窗口。截图已检查文字方向与显示；三处插件源文件语法检查通过。未构建DLL或执行完整QGIS实机验证，用户须编译并重启QGIS后复测。

### 2026-10-16：残差浮窗与外框微调保留内槽位置

- 初版按用户确认，将拟合指标从主面板移到三维视图左上角的原生浮窗；该实现随后收到显示回归反馈，现已撤换为Qt3D叠加层（见上条）。显示RMSE、P95和场景单位，距离计算定义不变。
- 将已有内槽固定角点绑定移入现有高度/尺寸约束头文件并补充外框调整：手动改外长/宽时维持内槽实际偏移及尺寸；缩小时按输入精度限制在内槽远端边界，不移动或缩小内槽。偏移比例随可移动空间重新计算，主动改偏移仍可移动内槽。沿用现有批量更新保护并刷新基线，训练、预测及导出参数语义不变。
- 高度/内槽/檐口独立交互检查通过，覆盖外框输入和滑块、边界回退、内槽单端伸缩、主动偏移和批量回填。浮窗离屏检查覆盖位置、缩放、父窗口移动、隐藏/关闭、鼠标穿透标记和实际文字像素；中文显示截图已检查，6项翻译/UI检查通过。两处插件源文件语法检查通过，未构建DLL或执行QGIS实机回归。

### 2026-10-16：微调实时拟合残差

- 初版在主面板显示RMSE与P95，后按用户确认迁移至三维视图浮窗（见上条）。无需导出或手动点击计算；尺寸、平移、旋转与模型/点云加载后按200毫秒节流刷新。仅评价当前参数，不运行ICP或更改位姿、网络输出。
- 在显示点云完成坐标还原时缓存最多2048个固定间隔采样点，与预览使用相同T/Rx/Ry/Rz变换顺序；通过现有Eigen库BVH加速精确点到三角形距离，包含退化边/点处理。清空、加载失败、删除当前点云和无有效网格时清除指标；停止定时器后销毁窗口。
- 数值为场景坐标单位下的无符号观测点到面距离，包含离群点。P95采用nearest-rank分位数；单向距离不能衡量未观测区域完整性，也不能单独区分参数和位姿误差。暂不增加分区域评价或CSV字段。
- 独立C++检查通过，覆盖面内投影、边/顶点、退化三角形、空输入、非有限点、刚体变换、平移误差与离群点；4096三角形/2048点基准约7.6毫秒/次。两处插件源文件语法检查通过，中文资源已更新。未构建插件DLL或执行QGIS实机拖动验证。

### 2026-10-16：PTv3 分类 v6 接入

- 已取回 `ptv3_cls_v6/best_model.pth`、配置及测试报告。13类顺序不变，测试1298/1300正确（99.85%）；GabledRoof的sample_00013误分为TwoGableHouses，sample_00020误分为Cuboid。此前重点样本sample_00007分类正确，两类人字形互相误分均为0。旧v5测试数据已更新，准确率差值不是严格同数据对照。
- 插件本机分类默认目录、恢复默认值和头文件说明更新为v6；独立一次性迁移将空值和当前根目录下的旧v2/v5默认路径更新到v6，保留自定义路径，并在旧canonical迁移提前返回之前执行。PCT和参数回归配置不变。
- 服务脚本分类默认改为v6，保留 `PTV3_CLS_LOG` 覆盖能力；回归默认仍为 `_v4_canonical_normals`。Ubuntu需同步新版脚本并重启，或显式指定分类环境变量；`/health`的 `cls_log` 用于核对实际配置。未编译插件或执行远程GPU/QGIS验证。
- 验证：15项训练/服务配置检查通过，`parammodeler_config.cpp`独立语法检查通过；服务脚本已同步到Windows的 `E:/pointnet/ptv3_simple/ptv3_server.py`，与仓库副本一致。未构建插件DLL。

### 2026-10-15：圆塔檐口线框多圈修复

- 原因：圆塔中部曲面第一层网格在某些鼓包/高度组合下超过通用折边角门限，被当作额外圆圈显示，位置紧贴檐口上圈。新增圆塔专用曲面水平分层边过滤，保留檐口上下两圈、八方向檐口底面连接线和顶部尖锥交界；不修改实体网格或参数。
- 独立线框检查通过；取100份测试真值参数、100份预测参数和1个复现案例生成201个实际网格，旧逻辑38例出现额外曲面圈，新逻辑全部保持两圈檐口、八条连接线且无曲面分层圈。未编译插件DLL，QGIS现场待用户编译验证。
- v4圆塔测试鼓包预测均值0.2951，49/100份落在0.2至0.3，与真值相关系数约-0.0272；本次仅修线框，不调整网络输出或训练数据。

### 2026-10-15：规范坐标与插件姿态修复

- 插件两条参数估计入口统一将 v4 规范参数转换回 metadata 原始坐标：同步处理屋脊比例、矩形长宽、截顶屋顶上下底比例、凹陷长方体四向边距；无 metadata 时保留几何角度和规范参数。旧权重无姿态字段时沿用旧映射，避免二次交换长宽。
- 几何方向改用去除极端离群点后的候选外接矩形，以分位数包络面积选轴；屋顶以顶部点云选择与屋脊对应的矩形轴。近正方形返回 WEAK，不再因 PCA 比值低直接失败；不支持的类别仍跳过。移除了本次替代后不再使用的旧 RANSAC/直方图处理。
- CPU方向检查覆盖7类各100份增强测试点云，均成功；GabledRoof/AsymmetricGableHouse 最大轴误差均0.5°，HalfCylinderRoof/IndentedCuboid 最大2.5°，Cuboid/PyramidRoof 最大1.5°，TruncatedPyramidRoof 最大0.5°。这些不是重新计算的网络回归指标。
- 新增 `main_reg.py --mode test --test_orientation geometry`：按实际几何估计方向进行测试，单独保存 `*_test_geometry.csv` 和 `orientation_test_geometry.json`，记录失败数、角误差、中心对齐后的水平轮廓角点误差及两类人字屋的屋脊端点误差；原始 metadata 方向测试报告保留。
- 文件选择器跨估计窗口持久化上次目录，显式排除空目录记录；无有效历史记录时优先数据集目录，保留 Windows 原生对话框。
- 旧服务没有返回 `model_log_dir` 时清空未确认的 checkpoint 路径并在界面提示版本未确认，不再将本机 v4 路径当作远程权重来源。
- 尚未编译插件 DLL、部署 Ubuntu 服务或重新运行 GPU 参数回归；现有 v4 checkpoint 和数据集不变。
- 验证：12项规范方向/测试流程检查、5项原有屋脊损失检查、16项训练/服务入口检查通过；独立C++坐标转换测试通过，未构建插件DLL。差异空白检查通过。

### 2026-10-14：canonical 方向规范训练实现

- 回归训练入口默认按 metadata `params.rz` 旋转规范化 train/val/test 点云，并用规范点云重算 bbox aux；GabledRoof、AsymmetricGableHouse 的 `ridgeRatio` 与 IndentedCuboid 四向边距按同一变换同步改标签。180°等价损失与 canonical 模式互斥。
- 推理通过 checkpoint 的 `canonical_align` 自动调用几何朝向估计，重算规范 bbox aux 并返回 `poseRotateZ`；旧 checkpoint 没有该标记，仍按旧流程。需一并同步 `canonical_orientation.py`、`main_reg.py`、`train_ptv3_reg.py`。
- 当前规范轴覆盖 Cuboid、IndentedCuboid、GabledRoof、PyramidRoof、TruncatedPyramidRoof、AsymmetricGableHouse、HalfCylinderRoof。LHouse、TwoGableHouses 和旋转对称基元跳过，避免改变缺角/房体方向语义或引入无意义旋转。
- v4 训练已完成，结果见上方 2026-10-14 条目；尚未编译或在 QGIS 中实测，线上服务也尚未确认部署 v4 权重。

### 2026-10-13：文档同步与v3.3实验命名

- 下一轮两类屋顶参数回归约定保存为模型版本v3.3，目录分别为 `ptv3_reg_gabledroof_v3.3_normals` 与 `ptv3_reg_asymgable_v3.3_normals`；插件版本仍为v2.3.15，未声明v3.3已训练或部署。
- README更新普通人字形五参数表与JSON示例，脚本说明区分下一轮中心偏重数据的v3.3和已完成旧数据上的ridge180_trial，保留普通/等价误差与方向判别待实现的边界。
- 本次同步包含近期圆塔檐口实际尺寸、深度输入限制、八方向线框、人字形屋脊偏移、数据目录选择及对应训练/服务脚本和测试。未执行数据生成、GPU训练或插件编译。

### 2026-10-13：点云选择位置与屋脊实验

- 参数估计窗口优先打开已配置且存在的数据集目录，不存在时沿用默认位置。
- PTv3 新增默认关闭的非对称屋顶180°等价损失开关，保留普通误差报告；权重部署仍需解决朝向选择。脚本已同步到 `E:/pointnet/ptv3_simple`，4项新损失测试和15项原有检查通过，未运行GPU训练。
- 按用户反馈，非对称屋顶生成不再避开中线：屋脊比例采用0.20–0.80、峰值0.50的连续三角分布，长度仍约为房屋长度的45%–75%。已有数据不重写，不影响正在运行的 `ridge180_trial`。普通人字形增加屋脊偏移待训练结果评估后实施。
- 本轮未编译插件，新随机分布需要用户编译后才生效。

### 2026-10-13：屋脊实验结果与普通人字形扩展

- 非对称屋顶实验最佳选模为第93轮。相同100个验证/测试标签上，180°等价屋脊MAE分别从0.1250/0.1275降至0.0377/0.0407；测试有方向MAE约0.2167，45份预测更接近反向表示。屋脊幅度已明显改善，方向仍未解决，不自动部署该权重。
- 普通人字形增加屋脊比例输入、默认0.50、范围0.20–0.80，网格保持贯通屋脊。更新参数结构/访问器、界面联动、随机生成、屋脊交线采样、导出/标签、回填、五参数训练及服务单类权重选择。旧权重回填居中，训练入口拒绝缺少ridgeRatio的旧标签。
- 普通人字形采用同样的中心偏重随机分布，后续须重新生成/增强该类。对称损失实验开关 `--gabled_ridge_symmetry_180` 默认关闭，部署前仍需处理方向。
- 验证：5项屋脊损失测试、3项人字形训练/服务测试、11项圆塔兼容测试、15项原有回归检查及5项离屏翻译/UI测试通过，共39项。Python/UI语法与差异空白检查通过；未编译DLL或运行真实QGIS场景。训练/服务脚本已同步至 `E:/pointnet/ptv3_simple`。
> **开发边界提醒**：原则上只修改自己的 ParamModeler 插件，不修改 QGIS 核心。2026-09-17 的近距离缩放核心实验已按用户要求撤回，当前源码不再包含本次 `qgis_3d` 修改。备份和回退记录见文末“QGIS 核心实验的备份与回退”。后续核心改动必须先说明影响、确认并提前备份。
> 插件版本 **v2.5.0**（二维微调、斜拍遮挡与 v14 分类）
> 最近更新 **2026-11-19**（发布内容见文首，下文保留历史实验条件）
> 注: 下文 PCT 分类实验指标仍是旧数据上 `pct_cls_v2` 的历史结果；PTv3 v5 测试准确率为 99.62%（1300 份）
> 当前模型入口: **PTv3**（默认远程 Ubuntu/GPU 服务）与 **PCT**（本机兜底）
> 分类模型为 `ptv3_cls_v14_actual_points`，PCT 保留 `pct_cls_v4` 路径设置
> 回归模型为 `ptv3_reg_<类别短名>_v13_normals`，迁移后可手动配置
> 远程服务的实际分类和回归版本可通过 `/health` 与响应 `model_log_dir` 核对
> 法向量实验: 阶段 0/1/2 全部完成，bulge 转正（v4 corr=0.578）、middleBulge 仍≈0（详见第七章）
> 数据集: 当前 PTv3 的 13 类均为 **2000 样本/类**（train 1600 + val 200 + test 200），合计 26000 样本；下文旧实验的数据量和指标仅供历史对照
> 后端: PTv3 远程优先；PCT 本机可选；PointNet/PointNet++/PointNeXt 不再作为估计窗口下拉选项

### 2026-10-14：v4 canonical 训练结果与插件接入

- 13类 v4 canonical 模型完成 800/100/100 训练与测试；分类 v5 的1300份测试准确率为99.62%。插件回归后缀默认改为 `_v4_canonical_normals`，远程请求携带 `model_suffix`，响应解析并记录实际 `model_log_dir`。
- 测试集薄弱项：FourStageRoundTower 的 `middleBulge` MAE=0.081、R²=-0.593，`coneHeight` MAE=0.164、R²=0.608；TwoGableHouses 的 `ridgeRatio` MAE=0.079、R²=0.219，`length1/length2` MAE=1.742/1.484；LHouse 的 `cutoutWidthRatio` MAE=0.039、R²=0.383。CylinderDome `bulge` MAE=0.051、MAPE=16.6%、R²=0.817，仍值得改进。
- 屋脊规范化后 GabledRoof / AsymmetricGableHouse 的 `ridgeRatio` MAE 分别为0.0120/0.0119、R²为0.977/0.975；IndentedCuboid `innerHeight` MAE=0.163、R²=0.981。仍需在 QGIS 里检查规范旋转及参数回填方向。
- 分类混淆主要为 LHouse→Cuboid 2例，其余误分各1例（AsymmetricGableHouse、PyramidRoof、TruncatedPyramidRoof）；共5/1300例。回归误差来自合成测试集，不能直接代表真实点云泛化。
- 参数估计窗口的文件选择器保留 Windows 原生样式；同一窗口连续加载点云时，下一次从上个成功加载文件的父目录开始。每次新开估计窗口仍优先使用配置的数据集根目录。
- 远程服务代码支持 `model_suffix`，但 Ubuntu 当前运行版本尚未确认部署新版。部署 `ptv3_server.py`、`main_reg.py`、`canonical_orientation.py` 并重启后，再用 `/health` 和回归响应 `model_log_dir` 验证。插件未编译，QGIS现场流程未验证。

---

## 2026-10-12 更新：圆塔中心对齐、内槽独立对齐与固定角点微调

- 后续新增圆塔檐口独立输入，最终统一为实际尺寸：`eaveRadius` 是檐口外半径，`eaveHeight` 是檐口厚度。按用户最新反馈，造型范围仅用于随机生成：外挑量为底座半径的 5%–20%，厚度在 0.1 到 `min(底座高度×0.25, 0.9)` 内采样，底座高度仍为 1.2–3.5。手动输入、网格和训练检查只保留基本几何关系：外半径大于底座半径，厚度为正且小于底座高度。取消随机范围对手动尺寸的硬限制，不改变实际合法尺寸或强制截断预测到随机范围。底座高度保留原 0–50 输入范围，尺寸输入保留技术上限（半径 60、厚度 50）。首次有效底座采用 1.12 倍半径与 `min(底座高度×0.20, 0.9)` 默认厚度，后续保留仍合法的实际尺寸。零底座清零并禁用对应控件；底座高度仍包含檐口厚度，总高度语义不变。
- 两个实际尺寸字段已接入网格、JSON、样本 metadata、随机生成和预测回填。新八参数训练目标与界面尺寸一致；旧回归缺字段时使用旧檐口规则，同时兼容过渡比例字段换算。新字段不继承前一次微调值。训练包装脚本的圆塔配方已更新为八目标，并拒绝缺少新标签或尺寸越界的数据；其他类别配方不变。当前 v3 权重保持六输出，新训练使用独立目录。仓库部署副本已同步到 Windows 的 ptv3_simple，Ubuntu 需再同步。尚未生成新数据、重训或切换服务权重。
- 远程服务和插件本地 PTv3 推理增加圆塔专用 `PTV3_TOWER_LOG`；未设置时保留 v3，显式设置时只改变圆塔模型目录，缺少 checkpoint 会报错。服务端另支持 `PTV3_CLS_LOG` 单独切换分类路径，默认仍为分类 v5。`/health` 增加 `tower_reg_log`，其他类别回归继续使用 v3。11 项 CPU 测试验证八目标配方、旧数据拒绝、基本几何边界、超出随机范围但合法的尺寸、高底座薄檐口及分类/回归独立路径选择；HTTP/GPU 推理本轮未执行。按用户要求，数据流程改为原目录仅替换圆塔，CMD 增强后训练圆塔回归 v4_eaves、13 类分类 v6；命令见 `scripts/README.md`，尚未执行数据生成、增强或训练。
- 后续输入约束：凹陷长方体深度最大为外框高度减去一个输入精度单位（当前 0.01）。缩小外框时同步限制深度和滑块，并暂停由关联修正引起的整体位姿补偿；零外高禁用深度控件。网格构造另拒绝深度不正或深度达到/超过外高。17 项高度方向、深度限制与几何检查通过。
- 后续线框：圆形模型母线采用八方向；穹顶仅保留圆柱顶面接圈，过滤穹顶分层圈。半圆柱保留五个纵向/端面半径方向。圆塔补八条沿檐口底面向外的连接线，按实际外圈半径连接；双人字房屋显式保留交接坡边与两段屋脊。线框规则测试通过，实际画面待 QGIS 验收。

- 四段式圆塔的显示点云对齐目标改为完整轮廓的稳健 XY 包围盒中心，Z 底面沿用原规则。低层圆柱可见弧段不完整，原低层切片中心会偏向可见一侧；其他模型的目标选择规则保留。在 100 个增强测试样本中，离线中心误差中位数由约 2.46 米降至 0.34 米，99 个样本改善；此结果不是完整 QGIS 对齐验收。
- 凹陷长方体的内槽识别先用凹陷底面粗定位，再在顶面四条内缘附近估计边线，最终参考点为内槽顶面左下角。顶缘点不足时回退到底面轮廓。100 个增强样本的离线检查中，顶面左下角 X/Y 误差中位数约 1.7/1.8 厘米；该检查使用元数据框架，不代表完整自动对齐链路的误差。
- 自动对齐在完成外框原有位姿设置后，单独把点云转换到模型局部坐标，计算内槽 `OffsetX/Y`。内槽长宽、深度和外框位姿不由此步骤修改；无法可靠识别时保留原值。两个自动对齐入口共用该流程，独立于几何校正开关。
- 内槽长宽手动调整改为固定当前左下角：用原实际偏移补偿比例变化，长度只移动右端，宽度只移动另一端。达到外框边界时限制增长；偏移比例保留 6 位小数，降低连续调整的舍入漂移。预测回填、恢复预测和随机生成沿用批量保护，跳过人工伸缩补偿并刷新基线。
- 可选几何校正复用同一内槽识别函数，修正内槽尺寸和深度。非零强度时内槽偏移优先采用识别结果，尺寸仍按强度融合；0% 保留预测。几何校正默认关闭，用户当前主要使用网络预测与独立对齐。
- 顶部菜单“帮助 → 插件使用说明”同步基本流程、内槽角点对齐、固定角点伸缩、高度箭头和圆塔中心规则；明确几何校正只是可选参数修正，并同步中文 `.ts/.qm`。
- `backups/` 与 `patches/` 合并为 `archive/`，保留 22 个历史文件并更新恢复脚本、测试和文档路径。移除已跟踪的 `.vs` 缓存，新增缓存忽略规则；空 `.agents` 因权限限制保留。本轮没有修改 QGIS 核心源码。
- 半圆柱屋顶仅核对数据流程，未修改生成或增强逻辑：插件导出跳过底面并删除最低约 1.5% 高度的点；`--no-drop_bottom` 只关闭 Python 增强的再次删底。当前噪声标准差 0.006、离群比例 0.003、外扩 0.03，孔洞沿用脚本默认。
- 验证记录：相关源文件语法检查、插件 RelWithDebInfo x64 编译以及历史恢复脚本临时副本测试通过；本次中文资源生成 326 条完成译文、0 条未完成，5 项翻译测试通过。离线统计只作识别依据；最终外框保持、内槽角点对齐和长宽单端伸缩仍待 QGIS 实际点云交互验证。本次保留插件版本标识 v2.3.15，不新增发布标签。

## 2026-10-10 更新：PTv3 分类 v5、回归 v3 与模型路径切换

- QGIS 数据集补齐后，13 类均为 train/val/test = 800/100/100。用 `E:/pointnet/ptv3_simple/augment_dataset.py` 对全部类别重建增强集，参数为 `--overwrite --no-drop_bottom --noise_sigma 0.006 --outlier_ratio 0.003 --outlier_extent 0.03`；成功 13000、失败 0，bbox-min 漂移中位数 0.0179、p99 0.0332、最大 0.0465。孔洞沿用脚本默认设置。
- 回归 v3 使用普通损失，未开启 IndentedCuboid 的 180° 对称损失。13 类各完成 100 轮并写出测试报告；在目标定义相同的 12 类里，按重合测试样本编号计算的加权标准化误差有 11 类下降，IndentedCuboid 从 v2.1 的 0.5580 变为 v3 的 0.5613。TruncatedPyramidRoof 的目标改为稳定长短边口径，不能直接与旧版总分比较。增强集整体重建过，同编号点云不保证逐点相同，因此这些比较是参考，不是严格控制变量实验。
- 分类 v5 的最佳验证准确率为 99.77%，测试集为 99.62%（1300 份中误判 5 份）；两份 LHouse 误判为 Cuboid，其余误判各 1 份。分类暂不需要继续扩大数据量。
- 后续优先检查 IndentedCuboid 四个凹陷边距的方向/标签可辨识性（v3 测试 R² 约 -0.08 至 0.01，预测明显向均值收缩），再检查 FourStageRoundTower 的 `middleBulge` 和 AsymmetricGableHouse 的 `ridgeRatio`。先抽样核对点云与标签、做针对性实验，再决定是否重训；不优先追加 epoch 或全类扩量。
- 插件本机 PTv3 默认路径切到分类 `ptv3_cls_v5`、回归 `ptv3_reg_<类别短名>_v3_normals`；首次读取时仅迁移仍为旧 v2 默认值的 QgsSettings，其他自定义路径保留。“恢复默认值”和设置界面的远程说明同步更新。`plugin_parammodeler` RelWithDebInfo x64 编译通过，5 项翻译测试通过；尚未在 QGIS 中完成实际推理与对齐验收。
- Windows 侧 `E:/pointnet/ptv3_simple/ptv3_server.py` 已将 `CLS_LOG` 改为 v5、`REG_SUFFIX` 改为 `_v3_normals`，只读语法检查通过且本地权重齐全。用户在 Windows CMD 中 `tailscale ping 100.70.215.84` 成功，并通过 `http://100.70.215.84:8008/health` 收到 Ubuntu 服务返回的 v5/v3 路径。插件默认值、恢复默认值和当前 QGIS profile 的 Tailscale URL 已改为 `http://100.70.215.84:8008`；分类/回归完整请求尚待 QGIS 现场验收。

---

## 2026-10-07 更新：v2.3.15 发布

- 自 v2.3.14 起接入 PTv3 远程分类/回归，保留本地 PCT 入口；支持推理服务地址和模型路径配置，矩形外框类采用稳定长短边回归口径，HalfCylinderRoof 保持原参数语义。
- 首批角锚定模型自动对齐到点云左下墙顶/檐口语义角；先按 metadata 角度还原方向，屋顶檐口从点云剖面估计，证据不足时安全回退。圆形基元继续以底面中心对齐。
- 将体量较大的 dock 估计窗口和对齐逻辑拆到 `parammodeler_dock_estimation.cpp`、`parammodeler_dock_alignment.cpp`，相关点云与语义角辅助函数归入现有 `parammodeler_dlutils.cpp`；导出流程保持原位置。
- 修复圆锥圆柱、穹顶圆柱、四段式圆塔线框上半部母线缺失，以及半圆柱屋顶屋脊线缺失；保留少量引导线而非恢复全部三角剖分。四段式圆塔额外隐藏底部圆柱上方与底座同半径的两条内圈，保留外挑檐口轮廓。仅改变实时线框，实体和导出网格不变。
- 插件报告版本改为 `2.3.15`。验证：角拟合与线框几何测试通过，`plugin_parammodeler` RelWithDebInfo x64 已编译并链接；用户已确认圆塔线框调整。PTv3 推理服务、各点云自动对齐与全部线框场景仍需在 QGIS 中做完整现场回归。

---

## 2026-10-04 更新：左下墙顶/檐口语义角自动对齐

- `Cuboid / PyramidRoof / TruncatedPyramidRoof / GabledRoof / AsymmetricGableHouse / IndentedCuboid / LHouse` 的自动对齐模型参考点改为手动 2D/3D 对齐默认红叉所用的 `UpperOrigin`。平顶模型对应左下顶角；屋顶模型对应左下墙顶/檐口，不取屋脊或屋顶顶点。
- 点云先按 metadata `rz` 转回模型规范方向，再用稳健外框求左下角并转回世界坐标，避免旋转后直接对齐世界轴 bbox 极值造成语义角漂移。
- 平顶模型的目标高度取点云全局顶高；屋顶类从整幅点云的分层横截面收缩位置估计檐口，因此不要求左下角附近恰好存在采样点。证据不足时以回归模型自身檐口高度维持底面对齐；点云读取或几何校验失败时退回原 bbox 对齐。
- 圆柱、圆锥、圆顶、圆塔等中心锚定模型保持原底面中心对齐；`HalfCylinderRoof` 与 `TwoGableHouses` 暂不进入首批语义角规则。
- 验证：`plugin_parammodeler` RelWithDebInfo 编译并链接成功；已有角点/拾取测试通过（28 项角拟合、22 项投影与 UpperOrigin、6 组覆盖层渲染）。尚待在 QGIS 中用真实缺面点云检查初始贴合效果。

---

## 2026-09-24 更新：v2.3.14 棱台几何修复、圆柱线框简化与按类最佳回归模型

- 修复 `TruncatedPyramidRoof` 建模几何：顶面原先从局部 `(0,0)` 向 `+X/+Y` 生长，导致顶面贴在底面左下角；现改为按底面中心居中，保持底面左下角锚点不变，不新增 top offset target，也不需要因此重新训练。
- 明确点云分面里的 `top` 表示屋顶语义，不是只表示水平面：类似人字形屋顶，墙高以上的斜屋面也应归入屋顶显示/屋顶区域判断。棱台几何校正继续使用屋顶上部区域估计 `topLength/topWidth`，斜坡参与该屋顶区域，不单独剔除。
- 复查其他主要几何中心语义：`GabledRoof` 屋脊位于宽度中线，`PyramidRoof` 顶点位于底面中心，圆柱/圆顶/圆塔以底面中心为原点，`LHouse`、`IndentedCuboid`、`TwoGableHouses` 维持外包络左下角锚定；未发现同类“应居中却贴边”的顶面错误。
- 实时线框模式调整圆形模型显示：上下圆环保留原始细分以保持圆滑，顶面径向辅助线改为十字，底面不显示径向线，侧面只保留十字方向的少量竖向线。实体网格、导出网格和训练数据不受影响。
- PCT 回归加载改为按基元优先选择当前验证/测试效果较好的后缀：部分基元使用 `_v6_normals`，`GabledRoof/HalfCylinderRoof` 等可回退到 `_v5_normals`，`CylinderDome/FourStageRoundTower/PyramidRoof/TwoGableHouses` 保留 `_v4_normals`；若目标目录缺失，则退回设置中的默认 PCT 回归后缀。
- 翻译已同步到 `i18n/parammodeler_zh_CN.ts/.qm`，新增 Help、锚点菜单和 3D 对齐提示等文案；`lrelease` 生成 297 条完成译文、0 条未完成。未运行翻译自动测试；已做 `git diff --check`，尚未完整编译 DLL 或在 QGIS 中实测最终交互效果。

## 2026-09-22 更新：多锚点 3D 对齐、锚点锁定与点云分面显示

- `Point Cloud & Alignment` 主入口从运行时动态拼控件回收到 `parammodeler_dock.ui`：`Classify and estimate parameters...`、`Align in 3D`、`Align in 2D`、`Wireframe` 现在可在 Qt Designer 中直接看到；C++ 仅保留图标、tooltip、菜单和信号连接。`Align in 3D` 主按钮改为普通按钮，右侧单独下拉箭头，避免文字偏位和箭头显示异常。
- `Align in 3D` 下拉菜单新增 `Anchor point`：支持 `Upper current anchor`、顶面四角（min/max X/Y）和 `Top center`。红 X/source、拾取对齐和后续锚点锁定均按当前锚点模式计算；切换锚点时若已有锁定，会把新锚点当前世界位置设为新的锁定目标。
- 新增“当前对齐锚点锁定”机制：3D 对齐成功后锁定所选锚点，2D 对齐成功后锁定底部生长原点；后续调长宽高或旋转时按新 mesh 重新计算对应锚点，并自动补偿 `TX/TY/TZ`，尽量保持该点世界坐标不漂。手动修改 `TX/TY/TZ` 时不拉回旧位置，而是重定当前锚点目标；切换基元清除锁定。记录 `[AnchorLock] enabled/retargeted/compensated/skipped`。
- 点云加载到 3D 时增加仅用于显示的分面点层：小点云用邻域 PCA 估计法向区分顶面/侧面/其他，大点云退化为高度带判断；顶面青色、侧面橙色、其他灰色。完整点云层保留为隐藏拾取层，3D 对齐仍使用全量真实点，不因分色而只拾取子层；已放宽 3D 拾取前“必须在可见 layer 列表中”的旧检查，并输出 `[PointCloudSurface] pick/top/side/other`。
- 3D 视图风格统一为黑色背景并关闭 terrain 渲染，覆盖实时预览、模型加载和点云加载路径，避免点云分层后新建/刷新 3D canvas 回到白色背景。
- 构建修复：`parammodeler_dock.h` 补充 `struct MeshData;` 前置声明，修复锚点锁定函数声明导致的 MSVC `C4430/C2143` 连锁报错。按当前开发约定未更新翻译文件、未运行翻译测试；本轮已做 `git diff --check`，尚未完整编译 DLL、未在 QGIS 中完成实测。

## 2026-09-21 更新：三面拟合虚拟角点与 v4-1 几何校正

- 同日新增估计窗口“一键完成”，位于“估计参数”与“返回微调”之间：复用分类、参数估计、场景加载和 bbox/底部截面对齐，成功后返回微调；保留单独操作按钮，不自动触发三面拟合。无有效输入时禁用，任一步失败短路中止，不把旧预测当作成功结果。
- 推理过程中禁用输入、模型选择、设置、几何校正和操作按钮，拒绝关闭估计窗口，防止 QProcess 事件处理期间重复执行或销毁局部回调。失败后恢复操作。中文译文已补齐；已做语法与语言包检查，完整一键推理/加载交互仍待 QGIS 实测。
- 几何校正增加正则化式强度百分比：`0%` 保留 PCT，`100%` 等价旧版几何强覆盖，默认 `70%` 采用 `PCT + alpha * (geometry - PCT)`。已从 Cuboid / Cylinder / GabledRoof 扩展到第一批 v4-1 四类 HalfCylinderRoof / TruncatedPyramidRoof / LHouse / IndentedCuboid；CSV schema v2 新增 `correction_strength_at_inference`，日志 `[ParamCorrection]` 同步记录 strength、几何测量值和融合后值。

- 构建跟进：用户反馈插件 CMake 自定义生成退出代码 1；检查发现 `Eigen3_DIR=Eigen3_DIR-NOTFOUND`，而 Eigen3 3.4.0 实际安装在 qgis_dev 的 `Library/share/eigen3/cmake`。插件 CMake 增加基于 `Qt5_DIR` 安装前缀的搜索提示，保留显式 `Eigen3_DIR` 的优先级；修复 VS 未激活 conda 时找不到该依赖的问题。上一轮 `/Zs` 使用显式 include 路径，因此未覆盖此配置阶段问题。
- 修复验证：在原有 build 目录重新运行 CMake，`Configuring done`、`Generating done`，退出码 0；缓存已解析到正确的 Eigen3 目录。只更新构建工程文件，未执行完整 DLL 编译，也未修改 QGIS 核心源码。

- 保留原有点云点拾取；“3D 对齐”改为带下拉菜单的按钮，新增“三面拟合角点...”，对 Cuboid / TruncatedPyramidRoof / LHouse / IndentedCuboid 启用。其他类型仍用直接拾取，TriPrismPyramid 不调整。
- 用户依次在同一个外角附近选两面墙及平顶面，程序按真实 XYZ 球形邻域拟合，不要求角点本身存在采样点。默认半径为模型包围盒对角线的 15%，可调整；修改半径清空已选面。
- 交互补强：选面失败不再只“没反应”，浮窗和鼠标提示会区分未点到点云、附近点太少、邻域像边线/不是面、半径混到多个面、面方向不符、第二墙不垂直及三面交点不稳定，便于现场调整选点和半径。
- 宽容候选模式：局部平面拟合从严格的 60% 支撑、低残差和窄方向阈值放宽为可用候选；强候选用青色十字，弱候选或被拒候选用橙色十字显示。弱候选允许继续三面求交，同时提示内点数/RMS；方向不符、第二墙过平行或三面交点不稳定时保留候选中心，避免“点了但不知道拟合到哪”。
- 新增 `parammodeler_cornerfit.h`：固定种子一致性筛选 + Eigen PCA 精修；基础可用候选至少 8 个支撑点、35% 支撑比例，达到旧版 12 点/60%/低残差时标为强候选，否则标为弱候选。两墙和顶面的方向判断已放宽以适应轻微姿态误差；使用中心化双精度三平面求交，拒绝退化和超过各邻域半径四倍的远距离外推。邻域拟合最多均匀抽取 4096 点。
- 青色十字显示已选面的拟合中心，黄框预览虚拟交点；仅点击“应用对齐”后复用现有红 X 到 target 的平移流程，TX/TY/TZ 范围检查保留。不改变模型尺寸或朝向；整面缺失时不强行推算。
- 浮动工具窗口支持上一步、取消及相机导航。导航开启时暂停拾取，可转到其他面，关闭导航后继续；关闭窗口、Esc、选面时右键及切换基元会退出。图层移除或 CRS 不匹配时取消。记录 `[CornerFit3D]` 支撑数/半径/残差，最终平移沿用 `[ManualAlign3D]` 日志。
- TruncatedPyramidRoof 顶面长宽曾在本轮改为固定顶面左下角、向局部 +X/+Y 生长，以配合当时的三面拟合/人工微调假设；该策略后来被 v2.3.14 纠正为“底面左下角锚定、顶面按底面中心居中”。IndentedCuboid 的外框仍固定左下角向 +X/+Y 生长，innerHeight 保持从顶面向下凹的原语义。
- UI 维护约定：实验中、可能频繁调整的功能先在 `parammodeler_dock.cpp` 运行时动态创建/重排；确认会长期保留的稳定界面，再回收到 `parammodeler_dock.ui`，让 Qt Designer 能看到真实布局，C++ 只负责信号连接和业务逻辑。本轮已将 `Point Cloud & Alignment`、`Classify and estimate parameters...`、`Align in 3D` / `Align in 2D`、`Wireframe` 固定到 `parammodeler_dock.ui`，C++ 仅设置图标、下拉菜单和信号连接。
- 新增 Eigen3 CMake 依赖（本机 qgis_dev 已安装）；中文语言包更新为 284 条。仅修改插件，无 QGIS 核心改动。
- 验证：MSVC 相关 C++ 文件语法检查通过；28 项拟合检查覆盖角点缺失、噪声/离群点、大小尺度、旋转、大坐标、重复面、非平面及远距离交点；原 22 项拾取数学检查通过；直接/拟合标记在 400x300、800x600、1600x1200 共 6 组离屏 OpenGL 检查通过，截图已检查。按当前开发约定，本轮未再运行翻译测试。
- 待验收：尚未完整构建 DLL、未在 QGIS 中实测三面选择/相机导航/取消交互。重新编译插件后优先用 TruncatedPyramidRoof 顶面角点、IndentedCuboid 内凹和带缺角采样的 Cuboid 验证。测试命令：`powershell -File scripts/test_cornerfit.ps1 -WithPicking`。

## 2026-09-20 更新：评估 CSV、菜单整理与中文界面

- 用户已反馈中文界面可用。本轮同步源码、翻译源文件及编译后的插件语言包、检查脚本和文档；未将本机 QGIS 构建目录语言包纳入插件仓库。
- 功能后续建议（尚未实现）：优先保存/恢复微调会话，其次撤销/重做，再评估点云到模型表面距离可视化。现有参数 JSON 与评估 CSV 不能代替完整会话恢复。

- 同日接入简体中文翻译：新增 `i18n/parammodeler_zh_CN.ts/.qm`，245 条完整翻译，通过插件资源嵌入。`initGui()` 按 QGIS 界面语言安装翻译器，卸载时移除；中文菜单、参数标签、对话框及操作提示不影响 CSV 字段、参数键和模型路径。
- 基元下拉框的 14 个内部类型名显式标记 `notr="true"`，避免翻译破坏 `currentText()` 驱动的基元选择。高度控制与 3D 拾取使用显式翻译上下文，修复无 Q_OBJECT 类的翻译查找问题。
- QGIS 本机语言包：从原有 `i18n/qgis_zh-Hans.ts` 生成 `build/output/i18n/qgis_zh_CN.qm`（28923 条译文）；这是经授权补充构建目录资源，不是修改 QGIS 核心源码。未更改用户语言设置；在选项中选择简体中文并重启生效。
- 验证：插件相关 4 个 C++ 文件 MSVC `/Zs` 通过；5 项 Qt 离屏翻译测试通过（含全部译文与占位符、资源加载、中文界面、英文回退、内部类型名）。QGIS 语言包可由 QTranslator 成功加载。开发侧未执行完整 DLL 链接；随后用户反馈中文界面可用，不将此反馈扩大为全部功能验收。

- 同日整理顶部菜单为 Scene / Export / Dataset：CSV、JSON 放在导出一级；网格 OBJ/STL 与模型采样 PLY/TXT 分组；输入点云转换与批量生成放入 Dataset，当前基元生成排在全部生成之前。
- 清除入口改名为“Clear plugin models and point clouds”，保留现有清理范围；打开菜单时根据输入文件和插件场景内容更新启用状态。CSV action 纳入 `.ui`，语法检查会重新生成临时 UI 头文件。

- 导出菜单新增 `Current evaluation CSV...`，UTF-8 BOM 编码，标准 CSV 引号转义，原子写入；每次保存独立快照。
- 两个回归入口均保存原始预测的 UI 语义映射、校正后值、当时的校正开关和实际模型/权重路径。v4-1 只训练了 HalfCylinderRoof、TruncatedPyramidRoof、LHouse、IndentedCuboid 四类，导出不统一写死版本。
- 导出当前物理参数、TX/TY/TZ 和旋转角；参数变化分别记录 corrected-raw、current-corrected，后者也可能包含 UI 限幅/舍入，不能全归因于人工修改。
- 对齐指标使用当前模型完整位姿变换后的 bbox，与匹配的已显示点云全点云稳健 bbox 比较。单独缓存全点云 bbox，避免把底部截面范围误当整个形体范围。差值统一为 model-cloud；z 最小/最大值差分别表示底部/顶部差。
- 无真值评估（ground_truth=not_evaluated）；bbox 差不是参数 MAE 或表面拟合误差。未推理、切换输入/基元后预测留空；没有对应显示点云时点云指标留空。仅修改插件。
- 验证：使用现有 VS 工程 include/define 执行 MSVC `/Zs` 语法检查；新增 `scripts/check_plugin_syntax.ps1` 可复查。尚未完整链接插件 DLL 或在 QGIS 中实测导出。

## 一、整体流程图

```
┌────────────────────────────────────────────────────────────────────┐
│  1. 数据生成 (QGIS 插件)                                            │
│     randomize params → BuildMesh → 表面采样 → 旋转 rz → 归一化     │
│     → 输出 TXT + sample_params.json                                │
├────────────────────────────────────────────────────────────────────┤
│  2. 数据增强 (外部脚本，Ubuntu)                                      │
│     用户自行处理（旋转增强、jitter 等）                              │
├────────────────────────────────────────────────────────────────────┤
│  3. 训练 (Ubuntu, Python)                                          │
│     main.py (分类) / main_reg.py (回归)                             │
│     → best_model.pth + regression_config.json + 评估 CSV            │
├────────────────────────────────────────────────────────────────────┤
│  4. 部署到插件                                                      │
│     复制 logs/ 目录到 Windows → 插件 QProcess 调用 Python 预测       │
│     → 结果写回 UI → auto-align 平移 → 3D 预览                       │
└────────────────────────────────────────────────────────────────────┘
```

---

## 二、数据生成（插件端）

### 入口函数

| 功能 | 函数 | 文件 |
|------|------|------|
| 批量生成全部 14 类 | `onExportDLDatasetClicked()` | `parammodeler_dock.cpp:1748` |
| 生成当前单个基元 | `onExportCurrentPrimitiveDLDatasetClicked()` | `parammodeler_dock.cpp:1893` |
| 导出单样本 TXT | `ExportPointCloud::exportDLInputTXT()` | `exportpointcloud.cpp:267` |

### 参数随机化

`randomizeCurrentPrimitiveParams(false, true)` — `parammodeler_dock.cpp:685`

- 形状参数：各类各自随机范围（如 Cuboid length 6-18m）
- **Pose（仅 rz）**：Omega=0, Phi=0, Kappa=random(-180, 180)，tx=ty=tz=0

```cpp
// 第 826-833 行
ui->spinBoxROmega->setValue( 0.0 );
ui->spinBoxRPhi->setValue( 0.0 );
ui->spinBoxRKappa->setValue( rnd( -180.0, 180.0, 1.0 ) );
ui->spinBoxTX->setValue( 0.0 );
ui->spinBoxTY->setValue( 0.0 );
ui->spinBoxTZ->setValue( 0.0 );
```

### 点云生成流程

`exportpointcloud.cpp:92-187` — `sampleCurrentPrimitive()`

```
BuildMesh::build(primitiveType, dock)
    ↓
按面积加权随机采样三角面 → 2048 个点
    ↓  跳过底面（法向量 n.z < -0.7 的三角面）
    ↓  顶面 ~40%，侧面 ~60%
    ↓
applyPose(p, 0,0,0, 0,0,rz)   // 绕 Z 旋转点云
    ↓
normalizeForDL(points)          // 中心化 + 最大半径归一化到单位球
    ↓
写入 TXT（每行 x y z，8 位小数）
```

### 归一化公式

```
center = mean(points)
maxRadius = max(||p - center||)
p_normalized = (p - center) / maxRadius
```

### 元数据结构

写入 `{datasetsBaseDir}/metadata/sample_params.json`：

```json
{
  "file": "train/Cuboid/sample_00001.txt",
  "type": "Cuboid",
  "split": "train",
  "pointCount": 2048,
  "params": {
    "length": 12.5, "width": 7.3, "height": 5.1,
    "rz": 45.0
  },
  "pointCloudInfo": {
    "bboxMin": [-0.8, -0.5, -0.3],
    "bboxMax": [0.8, 0.5, 0.7],
    "bboxSize": [1.6, 1.0, 1.0],
    "center": [0.0, 0.0, 0.2],
    "scale": 1.0
  }
}
```

参数命名由 `currentPrimitiveParamsObject()` (`parammodeler_dock.cpp` 约 1600-1745 行) 决定。

### 数据集目录结构

```
E:/pointnet/datasets_aug/
├── train/
│   ├── Cuboid/sample_00001.txt ... sample_00400.txt
│   ├── Cylinder/...
│   └── ...（14 类）
├── val/
│   └── ...（每类 50 样本）
├── test/
│   └── ...（每类 50 样本）
└── metadata/
    ├── class_names.txt
    └── sample_params.json
```

训练集 : 验证集 : 测试集 = **8 : 1 : 1**（每类 500 样本：400 + 50 + 50）

---

## 三、训练（Ubuntu, Python）

### 路径约定（训练时）

| 项 | 路径 |
|----|------|
| **PCT 代码** | `E:/pointnet/pct_simple/` |
| 分类入口 | `main.py` → `PCTClassifier` |
| 回归入口 | `main_reg.py` → `PCTRegressor` / `PCTNeighborRegressor` |
| 数据集根目录 | `--data_root E:/pointnet/datasets_aug` |
| 元数据 | `--metadata E:/pointnet/datasets_aug/metadata/sample_params.json` |
| PointNeXt 代码 (legacy) | `E:/pointnet/pointnext_simple/` |

### PCT 分类训练

```bash
cd /home/xubo/pointnet/pct_simple
source /home/xubo/pointnet_envs/pointnet_gpu/bin/activate
python main.py --mode train \
  --data_root /home/xubo/pointnet/datasets_aug \
  --log_dir logs/pct_cls_v2 \
  --num_points 1024 --epochs 80 --batch_size 32 --lr 5e-4 --train_jitter_sigma 0.005
```

输出到 `logs/pct_cls_v2/`：
- `best_model.pth`（~1.48M 参数）
- `classes.txt`（14 类名）
- `classification_report_test.csv`
- `confusion_matrix_test.csv`

### PCT 回归训练（v4 起：basic + 法向量单一变体，13 类）

生产用脚本是 `train_pct_reg_normals_v4.sh`（内部就是下面这条命令跑 13 遍 + test）。
下面留一类的单跑示例；`--pct_variant neighbor`（kNN 局部增强）是 v2 时代的旧路径，v4 不再用。

```bash
# 当前生产 — basic + PCA 法向量
python main_reg.py --mode train \
  --data_root /home/xubo/pointnet/datasets_aug \
  --metadata /home/xubo/pointnet/datasets_aug/metadata/sample_params.json \
  --class_name Cuboid --targets length width height \
  --log_dir logs/pct_reg_cuboid_v4_normals \
  --num_points 2048 --epochs 100 --batch_size 4 --lr 3e-4 \
  --weight_decay 1e-4 --smooth_l1_beta 1.0 --train_jitter_sigma 0.003 \
  --aux_features bbox_x bbox_y bbox_z scale bbox_volume aspect_ratio_xy \
  --pct_variant basic --pct_d_model 256 --pct_heads 4 --pct_blocks 4 --pct_dropout 0.1 \
  --use_normals

# 旧路径（v2 时代，已不用）— neighbor 变体
#   --pct_variant neighbor  （无 --use_normals）
```

⚠️ test 模式**必须显式传 `--pct_variant`**，否则 `main_reg.py:796` 打印的版本名是 CLI 默认值
`neighbor`，与实际加载的 checkpoint 不符（模型本身走 `load_checkpoint()`，指标不受影响，只是日志骗人）。
正式脚本里 test 段没传这个参数，所以 `v4_reg_train.log` 里每段 test 都印着 `(neighbor)`。

**PCT 特有超参：**

| 参数 | 含义 |
|------|------|
| `--pct_variant` | `basic`（全局 attention）或 `neighbor`（+kNN 局部图） |
| `--pct_d_model` | 特征维度，默认 256 |
| `--pct_heads` | 多头注意力头数，默认 4 |
| `--pct_blocks` | offset-attention 层数，默认 4 |
| `--pct_dropout` | Dropout，默认 0.1 |

**通用参数：**（与 PointNeXt 训练相同，见之前文档）

### 回归输出文件

```
logs/pct_reg_{primitive}_v2{_neighbor}/
├── best_model.pth              # 模型权重（~1.5M 参数，PointNeXt 的 1/3）
├── regression_config.json      # 训练配置 + target/aux 的 mean/std
├── train_history.csv           # epoch, train_loss, val_mae_mean, val_rmse_mean
├── regression_metrics_test.csv # target, mae, rmse, mape_percent, r2
├── regression_errors_test.csv  # 每个测试样本的误差
├── regression_predictions_test.csv  # 预测值 vs 真值
├── regression_report_test.csv  # 汇总报告
├── regression_metrics_val.csv  # 同上（验证集）
├── regression_errors_val.csv
├── regression_predictions_val.csv
└── regression_report_val.csv
```

### 当前已训练的模型

| 实验 | 目录 | 说明 |
|------|------|------|
| **PCT 分类 v2** | `pct_cls_v2` | **当前使用**，98.92% F1（旧数据；v4 重训待跑） |
| **PCT 回归 v4_normals ×13** | `pct_reg_*_v4_normals` | **当前使用**（v2.3.8 默认后缀），basic + 法向量 |
| PCT 回归 v3_normals ×13 | `pct_reg_*_v3_normals` | 旧数据上同类变体，保留作对照 |
| PCT 回归 basic v2 ×13 | `pct_reg_*_v2` | 旧数据，basic 变体 |
| PCT 回归 neighbor v2 ×13 | `pct_reg_*_v2_neighbor` | 旧数据，neighbor 变体，10 类最优（v4 起不再用） |
| PointNeXt 分类 v2 | `pointnext_cls_v2` | 旧实验，79.9% F1（**不用**） |
| PointNeXt 回归 aux ×13 | `pointnext_reg_*_aux` | 旧实验（**不用**） |
| PointNeXt 回归 rot ×13 | `pointnext_reg_*_rot` | 旧实验（**不用**） |

---

## 四、插件调用预测

### 模块职责

| 文件 | 职责 |
|------|------|
| `parammodeler_config.h/cpp` | 可配置路径（pythonExe, pointnetBaseDir, datasetsBaseDir） |
| `parammodeler_pointnet.h/cpp` | QProcess 调用 Python 脚本，解析 JSON 输出 |
| `parammodeler_dock.cpp` | UI 交互：分类按钮 → 回归按钮 → 结果写回 UI → auto-align |

### 分类调用链

```
用户点击 "PointNet Classify"
    ↓
onPointNetClassify() - dock.cpp:2503
    ↓
PointNetRunner::predict(inputTxt, 2048, topK=3)
    ↓
backendConfig(PCT)
    → script: pct_simple/main.py
    → logDir: pct_simple/logs/pct_cls_v2
    ↓
QProcess: python main.py --mode predict --input X --log_dir Y
         --num_points 2048 --topk 3 --cpu
    ↓
JSON 输出 → 解析 top1 → 自动切换 comboPrimitive
```

### 回归调用链

```
用户点击 "Inverse Params"
    ↓
onInverseParams() - dock.cpp:2552
    ↓
PointNetRunner::predictParams(inputTxt, primitiveType, 2048)
    ↓
regressionConfig(PCT, primitiveType)
    → script: pct_simple/main_reg.py
    → logDir: pct_simple/logs/pct_reg_{primitive}_v2{_neighbor}  (per-class variant)
    ↓
QProcess: python main_reg.py --mode predict
         --input X --log_dir Y --num_points 2048 --cpu
         --data_root ... --metadata ...
         --bbox_x .. --bbox_y .. --bbox_z .. --scale ..
    ↓
JSON 输出 → pointNetParamsToUiParams() → PointNetRunner::applyToUI()
    ↓
auto-align: 计算 pcCenter - modelCenter → setPoseTranslate(tx,ty,tz)
```

### 插件传给 Python 的参数（预测模式）

Python 预测脚本 (`main_reg.py`) 的处理：
1. 读取 `--input` 点云，自动 `normalize_points()`（中心化+最大半径归一化）
2. 读取 `--log_dir/regression_config.json`，获取 target_mean/std、aux_mean/std
3. 用 aux_mean/std 归一化 bbox/size 输入，用 target_mean/std 反归一化输出
4. 输出 JSON: `{"class": "Cuboid", "params": {"length": 12.5, "width": 7.3, ...}}`

### 网络输出 → UI 参数映射

`pointNetParamsToUiParams()` — `parammodeler_dock.cpp:117`

网络输出的参数名和 UI 控件名**不完全一致**，需要转换：

| 网络输出 | UI 控件 | 说明 |
|----------|---------|------|
| `length`, `width`, `height` | 同名 | Cuboid 直接映射 |
| `totalHeight` + `wallRatio` | `*WallHeight` + `*RoofHeight` | 所有带屋顶的基元：`totalHeight * wallRatio` / `totalHeight * (1-wallRatio)` |
| `totalHeight` + `cylinderRatio` | `*CylHeight` + `*UpperHeight` | ConeCylinder / CylinderDome |
| `radius` + `height` | `*Radius` / `cylHeight` | Cylinder |
| `outerLength`, `outerWidth`, `cutoutLengthRatio`, `cutoutWidthRatio` | `lTotalL`, `lTotalW`, `lWingR`, `lWingWR=1-cutoutWidthRatio` | LHouse v2.3.10 起 |
| `topLengthRatio`, `topWidthRatio` | `tpTopLength=bottomLength*ratio`, `tpTopWidth=bottomWidth*ratio` | TruncatedPyramidRoof v2.3.10 起 |
| `innerLengthRatio`, `innerWidthRatio`, `innerMinXRatio`, `innerMinYRatio` | `icInnerL/W` 和 offset 滑块 | IndentedCuboid v2.3.10 起 |

### Auto-Align（平移对齐 + 朝向回填）— v2.3.4 bbox 极值 / v2.3.5 按锚点取角或中心 / v2.3.6 旋转后取极值

`alignModelToPointCloud()` — `parammodeler_dock.cpp`（共用函数，`onInverseParams` 和对话框均调用）

```
corner   = BuildMesh::usesCornerAnchor(primitiveType)
posMat   = Rx(rx) · Ry(ry) · Rz(rz)            // 与 scene3d / STL 导出同约定（只取旋转部分）
meshBBox = bbox( posMat.map(v) for v in mesh.vertices )   // v2.3.6：在**旋转后**的顶点上取
modelRef = corner ? meshBBoxMin            : meshBBoxCenter   // 角锚定 → 左下角；圆类 → 中心
pcRef    = corner ? pcBBoxMin              : pcBBoxCenter     // 两侧必须同一语义
setPoseTranslate( pcRef - modelRef )
```

**为什么必须在旋转后的 mesh 上取极值**（v2.3.6）：点云坐标导出时已被 `applyPose(..., rz)` 转过，
它的 `bboxMin/bboxSize` 是**旋转后点集**的极值。模型侧若拿未旋转的 mesh bbox，两侧就不是同一语义。
旋转绕 mesh 自身原点（= 锚点，见 scene3d 的 `T·Rx·Ry·Rz`），所以 rz=0 时 `posMat` 是单位阵，
结果与 v2.3.5 逐位一致——这次改动对无旋转输入是零行为变化。
注意角锚定类在 rz≠0 后**锚点本身已不再是 bbox 极值**（把矩形绕左下角转 45°，min x 会跑到负值），
所以"角对角落对齐"必须两边都用旋转后的 AABB，不能拿构建原点当极值。

⚠️ **对齐目标绝不能用 `pointCloudInfo.center`**：那是采样点**质心**，采样比例是屋顶 60% / 墙 40%
（`exportpointcloud.cpp`，三处一致），底面又被剔除。实测（`sample_params.json` 7502 条）
"质心 − bbox 中心"的 Z 偏差逐类统计：Cylinder **+3.19 m**、HalfCylinderRoof +3.17、
IndentedCuboid +2.84、TruncatedPyramidRoof +2.58、LHouse +1.83、ConeCylinder **−1.60** ……
XY 偏差 0.4–1.7 m。**必须用 bbox 极值**（所有类 `bboxMin.z ≈ 0`，故 bbox 中心 z 严格等于 h/2）。

`pointCloudAlignTarget()` 的优先级（`parammodeler_dock.cpp`）：

1. `m_displayCloudBBoxMin/Center` —— **场景中实际显示的点云**的 bbox 极值（`loadPointCloudToQGIS3D` 里
   对着"真正写进显示用的那些点"累积 min/max 得到）。仅当显示的文件 == 当前 `m_inputDataPath` 时才用。
   显示什么就对到什么，彻底消除"点云画在 A、模型对到 B"。
2. `m_metadataBBoxMin/Center`（点云没显示时的退化备选，来自 metadata 的 `bboxMin` / `bboxMin+bboxSize/2`）。

坏 metadata（`pointCloudMetadataLooksBuggy()`：scale<2 且 center≈0，即从归一化坐标存下来的旧记录）
判据由显示路径和对齐路径**共用**，且坏记录不参与对齐（否则模型被对到世界原点）。
`metadataPointCloudInfoForInput()` 增加了 `bboxSize` 出参（JSON 里本来就有，只是没读）。

### 点云对齐 bbox 的当前实现（v2.3.9）— 底部截面 + 稳健 bbox 组合

`loadPointCloudToQGIS3D()` 现在不是单纯拿全点云硬 min/max 对齐，而是同时算三套量：

| 统计量 | 用途 |
|---|---|
| 硬 bbox | 只保留 `z_min`，确保模型落到点云底部 |
| 全点云稳健 bbox | X/Y 用 1% 分位数，避免少量离群点把对齐角拉走 |
| 底部截面 footprint | 优先作为 X/Y 对齐目标，更接近建筑底面外轮廓 |

底部截面取 `z_min` 到 `z_min + max(0.5m, 高度*0.12)`。只有同时满足：

- 截面点数不少于 `max(50, 总点数*5%)`
- 截面 X/Y 范围至少达到全点云稳健范围的 25%

才使用底部 footprint；否则退回全点云稳健 bbox。也就是说，v2.3.9 是"底部截面优先，
稳健 bbox 兜底"，不是把旧 bbox 方案删掉。

调试日志对应：

| 日志 | 含义 |
|---|---|
| `[PointCloudBBox]` | 硬 bbox、全点云稳健 bbox、离群点造成的 min 偏移 |
| `[PointCloudFootprint]` | 本次用 bottom 还是 full-coarse，以及底部截面点数/退回原因 |
| `[PointCloud] align bbox ...` | 最终缓存给 `pointCloudAlignTarget()` 的对齐 bbox |

### 手动点选目标平移（v2.3.9）— 用 QGIS 2D 画布做最后一跳

按钮：`Manual align: Pick target for model anchor`。

工作流：

1. 点击按钮后，插件计算当前模型的**生长/旋转锚点**：局部 `(0,0,0)` 经过当前旋转和平移后的 XY。
2. QGIS 2D 画布上显示红色 X；红色短线表示模型局部 +X，绿色短线表示模型局部 +Y。
3. 用户在点云上点击目标位置。
4. 插件只更新 `TX/TY`：`delta = target - source`；`TZ`、旋转、形状参数全部保持不变。

注意：红 X 表示**模型语义锚点**，不是"旋转后 AABB 的左下角"。
角锚定类（Cuboid / GabledRoof / PyramidRoof / TruncatedPyramidRoof / HalfCylinderRoof /
IndentedCuboid / AsymmetricGableHouse / LHouse / TwoGableHouses）红 X 是外包络左下角；
圆形类是底面中心。LHouse 的缺口在右上，所以红 X 不是 L 的内拐角。

### 朝向 rz 回填（v2.3.6）— metadata 真值，不是 DL 预测

`applyMetadataRz()` — `parammodeler_dock.cpp`，在两个对齐调用点（`onInverseParams` / 对话框
`btnFinish`）里**先于** `alignModelToPointCloud` 执行。

```
m_metadataRz / m_hasMetadataRz ← cacheInputMetadata() 读 metadata 的 params.rz
applyMetadataRz() → ui->spinBoxRKappa->setValue(m_metadataRz)
```

**为什么不做训练**（关键结论，纠正了我此前"DL 不预测 rz"的含糊表述——数据里一直有 rz 真值）：

| 环节 | 位置 | 状态 |
|---|---|---|
| UI → JSON 写 `rz` | `parammodeler_dlutils.cpp` `currentPrimitiveParamsObject` | ✅ 一直有 |
| 采样时把 rz **烘进**点云坐标 | `exportpointcloud.cpp` `applyPose(..., rz)` | ✅ 一直有 |
| DL 输出 `rz` → `poseRotateZ` 映射 | `parammodeler_dlutils.cpp` `pointNetParamsToUiParams` | ✅ 早已写好，但**永不触发** |
| PCT 回归 target 列表含 rz | `train_pct_reg.sh` | ❌ 注释明写"纯形状参数，不含 rz" |

映射永不触发的原因不是工程缺口，而是 **rz 在标签层面不可辨识**：

- **圆柱类**（Cylinder / ConeCylinder / CylinderDome / FourStageRoundTower）：底面是圆，
  绕自身轴旋转点云**完全不变** → rz 没有定义，标签是纯噪声，还会污染共享 backbone。
- **矩形底面类**：rz 只确定到 **mod 180°**；底面近正方形时（PyramidRoof / TruncatedPyramidRoof）
  只确定到 **mod 90°** → 目标多值，MSE 收敛到"平均"。

`_rot` 实验（`train_reg_with_rot.sh`，把 `rx ry rz` 追加到 13 类 target）实测"形状参数精度明显更差"
（`scripts/README.md`）——**该文档原先把这个归因于"数据量翻倍、每类有效样本变少"，是错的**：
对称性导致的多值标签加数据也修不好。v2.3.6 已把归因改正。

**归一化不背这个锅**（容易被误判的一环）：`normalizeForDL`（`exportpointcloud.cpp`）是
质心平移 + 单一标量 `maxRadius` **各向同性**缩放，两者都与旋转可交换
（`|R(p−c)| == |p−c|`）→ 归一化后 rz 在 TXT 里**完整保留**。
真正会碾平朝向的是**逐轴**归一化（分别除以 `bboxSize.x/y/z`），当前没有做。
辅助特征里的 `bbox_x bbox_y bbox_z` 更是主动提供朝向线索。

**把 metadata 的 rz 记进 DL 锚点**：`onInverseParams` 里 `m_dlAnchorParams.insert("poseRotateZ", m_metadataRz)`
并在 `tableInverseParams` 补一行 `poseRotateZ (metadata)`，使 `↺ Reset` 恢复的是完整自动估计结果（含朝向）。

**未覆盖**：PLY 输入 / 没有 `params` 字段的记录读不到 rz（`metadataPointCloudInfoForInput` 返回 NaN，
调试日志记 `<none>`），此时保持当前朝向不变——需要纯推理场景（无 metadata）时只能靠人工微调，
或先做对称性改造再训 rz。

### 点云显示反归一化（尺度还原）— 解决"点云很小 / 缩不上去"

**问题现象**：加载点云到 QGIS 3D 后点云极小；放大到一定程度就上不去了。

**根因**：DL 导出把点云归一化成单位球（`normalizeForDL`：中心化 + 最大半径归一化），坐标变成直径约 1~2 的无量纲尺度，而模型 mesh 是米级（十几米）。早期显示路径直接把归一化坐标渲染，没还原尺度 → 点云显得极小。
"缩不上去"是连带效应：3D 视图 extent 从点云 bbox 推（`padded3DViewExtent` / `setExtent` / `setViewFrom2DExtent`），云越小 extent 越小、相机近裁剪面越近，缩放空间被卡死。

**解决（反归一化链路，两个 commit）**：

| commit | 内容 |
|--------|------|
| `441b726` (2026-07-01) | 引入反归一化：`pointCloudLooksNormalizedForDisplay()` 判断是否归一化（bbox 最大边 ≤3.5 或最大半径 ≤1.5）→ `metadataPointCloudInfoForInput()` 取原始 center/scale（JSON `pointCloudInfo.center/scale` → PLY `denorm_center/denorm_scale` 注释 → 兜底自算）→ `restored = p*scale + center` 还原后写临时文件再显示 |
| `7d30106` (2026-07-24, v2.1.2) | 补坏元数据兜底：`metadataLooksBuggy`（scale<2 且 center≈0）检测旧导出的坏记录；坏时改用当前模型 mesh 估算 center/scale（mesh bbox 中心 + 尺寸×0.8） |

关键函数：`loadPointCloudToQGIS3D`（dock.cpp:1438）、`metadataPointCloudInfoForInput`（dlutils.cpp:500）、`pointCloudLooksNormalizedForDisplay`（dlutils.cpp:398）、`denormInfoFromPlyComment`（dlutils.cpp:420）。

---

## 五、路径配置

### 可配置路径（QgsSettings）

| 设置项 | 默认值 | 说明 |
|--------|--------|------|
| `parammodeler/pythonExe` | `E:/mambaforge/envs/pointnet_train/python.exe` | Python 解释器 |
| `parammodeler/pointnetBase` | `E:/pointnet` | PointNet 根目录 |
| `parammodeler/datasetsBase` | `E:/pointnet/datasets_aug` | 数据集根目录 |

### 派生路径（自动计算）

```
分类脚本: {pointnetBase}/pct_simple/main.py
回归脚本: {pointnetBase}/pct_simple/main_reg.py
分类日志: {pointnetBase}/pct_simple/logs/pct_cls_v2
回归日志: {pointnetBase}/pct_simple/logs/pct_reg_{primitive}_v2{_neighbor}
         (CylinderDome/HalfCylinderRoof/LHouse → _v2, 其余 10 类 → _v2_neighbor)
元数据:   {datasetsBase}/metadata/sample_params.json
数据根:   {datasetsBase}
```

设置对话框：`ParamModelerConfig::showSettingsDialog()` (`parammodeler_config.cpp:131`)

---

## 六、关键文件速查表

| 文件 | 行数 | 核心内容 |
|------|------|----------|
| `parammodeler_dock.cpp` | 2642 | 数据生成入口 (1748/1893)、参数映射 (117)、分类 (2503)、回归 (2552)、auto-align (2589) |
| `exportpointcloud.cpp` | ~300 | 表面采样 (92)、归一化 (169)、DL TXT 导出 (267) |
| `parammodeler_pointnet.cpp` | 471 | 分类预测 (301/306)、回归预测 (383/390)、模型目录映射 (92/107) |
| `parammodeler_config.cpp` | 219 | 路径设置、设置对话框 |
| `parammodeler_config.h` | 41 | 配置接口声明 |
| `parammodeler_pointnet.h` | 55 | 数据结构 (PointNetPrediction, PointNetRegressionResult) |

---

## 七、当前模型质量速查

> **数据规模**: 500 样本/类（400 train + 50 val + 50 test），14 类共 7500 样本
> **模型**: PCT (Point Cloud Transformer)，~1.48M 参数（分类）/ ~1.5M 参数（回归）
> **变体部署策略**: v4 起**统一 basic + 法向量**（v2.3.8 生产默认）；下表 v2/v3 的双变体数字保留作历史对照

### 分类 (pct_cls_v2) — 🟢 基本毕业

| 指标 | PointNeXt `cls_v2` | **PCT `cls_v2`** | 提升 |
|------|:---:|:---:|:---:|
| Overall F1（macro avg） | 79.9% | **98.92%** | **+19%** |
| 满分（100%）类 | ~4/13 | **8/13** | 翻倍 |
| 总错误数（/650） | ~130 | **4** | 97% 减少 |

**逐类 F1：**

| 类 | PointNeXt | PCT |
|----|:---:|:---:|
| Cuboid | ~70% | **100%** ✅ |
| Cylinder | ~80% | **100%** ✅ |
| CylinderDome | ~80% | **100%** ✅ |
| FourStageRoundTower | ~85% | **100%** ✅ |
| HalfCylinderRoof | ~90% | **100%** ✅ |
| IndentedCuboid | ~70% | **100%** ✅ |
| LHouse | ~80% | **100%** ✅ |
| PyramidRoof | ~80% | **100%** ✅ |
| TruncatedPyramidRoof | ~75% | **100%** ✅ |
| AsymmetricGableHouse | ~78% | 97.96% |
| ConeCylinder | ~80% | 98.04% |
| TwoGableHouses | ~70% | 95.05% |
| GabledRoof | ~65% | 94.95% |

**残留混淆（仅 4/650 错误）：**
- AsymmetricGableHouse：1→GabledRoof、1→TwoGableHouses
- GabledRoof：1→ConeCylinder、2→TwoGableHouses
- TwoGableHouses：1→ConeCylinder、1→GabledRoof

PointNeXt 时代的主混淆（Cuboid↔Cylinder↔IndentedCuboid）**全部消除**。

### 回归 v4_normals — 🟢 当前生产（2026-09-14）

`datasets_aug` 用修复后的 `augment_dataset.py` 重生成后重训（脚本 `train_pct_reg_normals_v4.sh`），
产物 `pct_reg_*_v4_normals/`，**v2.3.8 起是插件默认后缀**。超参与 v3 完全一致
（basic + 法向量 / 2048 点 / 100 epoch / batch 4 / lr 3e-4），**唯一变量是数据**。

**整体（62 个参数，test split）**：

| 指标 | v3（旧数据） | **v4（修复后）** | Δ |
|---|---:|---:|---:|
| 13 类 Mean MAE 的平均 | 0.770 | **0.709** | **−8%** |
| 62 个参数的平均 R² | 0.599 | **0.637** | **+0.038** |
| 逐参数 R² 改善 >0.02 | — | 28 个 | |
| 逐参数 R² 变差 >0.02 | — | 19 个 | |
| 持平 | — | 15 个 | |

**逐类平均 R² / Mean MAE**：

| 类 | v3 R² | **v4 R²** | ΔR² | v3 MAE | v4 MAE |
|---|---:|---:|---:|---:|---:|
| TruncatedPyramidRoof | 0.305 | **0.708** | **+0.403** | 1.463 | 0.942 |
| GabledRoof | 0.767 | **0.866** | +0.099 | 0.659 | 0.557 |
| AsymmetricGableHouse | 0.479 | **0.574** | +0.095 | 0.849 | 0.827 |
| IndentedCuboid | 0.384 | **0.428** | +0.044 | 1.604 | 1.495 |
| FourStageRoundTower | 0.410 | **0.453** | +0.043 | 0.237 | 0.194 |
| PyramidRoof | 0.722 | **0.758** | +0.035 | 1.003 | 0.861 |
| Cuboid | 0.773 | **0.787** | +0.013 | 0.866 | 0.779 |
| HalfCylinderRoof | 0.860 | 0.858 | −0.002 | 0.667 | 0.671 |
| ConeCylinder | 0.907 | 0.891 | −0.016 | 0.230 | 0.268 |
| Cylinder | 0.969 | 0.950 | −0.020 | 0.331 | 0.426 |
| CylinderDome | 0.823 | 0.786 | −0.037 | 0.214 | 0.175 |
| TwoGableHouses | 0.719 | 0.663 | −0.056 | 1.287 | 1.339 |
| LHouse | 0.437 | **0.207** | **−0.230** | 0.602 | 0.687 |

**分档（v4，按 avg R²）**：

| 🟢 可用 (>0.6) 9 类 | 🟡 部分可用 (0.3–0.6) | 🔴 困难 (<0.3) |
|---|---|---|
| Cylinder 0.950 / ConeCylinder 0.891 / GabledRoof 0.866 | AsymmetricGableHouse 0.574 | **LHouse 0.207** |
| HalfCylinderRoof 0.858 / Cuboid 0.787 / CylinderDome 0.786 | FourStageRoundTower 0.453 | |
| PyramidRoof 0.758 / TruncatedPyramidRoof 0.708 / TwoGableHouses 0.663 | IndentedCuboid 0.428 | |

对比 v3 只有 6 类 >0.6，v4 是 9 类。

**结论 1：旧数据上"某参数学不动"的判断确实作废。** 被离群点毁掉的那批全部翻身，且幅度很大：

| 参数 | v3 R² | v4 R² | Δ |
|---|---:|---:|---:|
| TruncatedPyramidRoof.bottomWidth | **−0.479** | +0.658 | **+1.137** |
| AsymmetricGableHouse.ridgeRatio | −0.553 | +0.023 | +0.576 |
| TruncatedPyramidRoof.wallRatio | 0.016 | +0.531 | +0.515 |
| TruncatedPyramidRoof.topWidth | 0.223 | +0.641 | +0.418 |
| FourStageRoundTower.coneHeight | 0.125 | +0.413 | +0.288 |
| FourStageRoundTower.middleTopRadius | −0.147 | +0.142 | +0.289 |
| GabledRoof.width | 0.688 | +0.884 | +0.195 |
| PyramidRoof.wallRatio | 0.831 | +0.945 | +0.113 |

**结论 2：退步的要分两类看，不要只看 R²。**

- `Cylinder.radius` 0.981 → 0.940（MAE 0.201 → 0.357）**数字难看但模型是好的**：
  corr(true,pred) = **+0.990**、pred_std/true_std = 1.07，预测与真值几乎一比一在动。
  这是 50 个测试样本上的小波动，不是坏掉。`Cylinder.height` 同理。
- `LHouse`（−0.230）和 `TwoGableHouses`（−0.056）是**真退步**：`wingWidthRatio` −0.287 → −0.927、
  `totalWidth` 0.641 → 0.415；TwoGable 的 `length1/length2/ridgeRatio/width` 全线小幅下滑。

**结论 3：有一批参数换干净数据也救不回来，且部分比 v3 更差。** 用 corr + 预测分布宽度当判据
（比 R² 更能说明"有没有信号"，数值均为 v4）：

| 参数 | corr(true,pred) | pred_std/true_std | v3 R² → v4 R² | 判定 |
|---|---:|---:|---|---|
| FourStage.middleBulge | **−0.241** | 0.34 | −0.057 → −0.436 | 反向 |
| LHouse.wingWidthRatio | **+0.028** | 0.35 | −0.287 → −0.927 | 完全没信号 |
| IndentedCuboid.offsetY | +0.184 | 0.27 | −0.073 → −0.140 | 完全没信号 |
| AsymmetricGableHouse.ridgeRatio | +0.243 | 0.42 | −0.553 → +0.023 | 无信号 |
| LHouse.wingRatio | +0.305 | 0.55 | −0.063 → −0.341 | 弱 |
| IndentedCuboid.offsetX | +0.384 | 0.38 | +0.123 → −0.076 | 弱 |
| FourStage.middleTopRadius | +0.407 | 0.41 | −0.147 → +0.142 | 弱 |

对照能读出来的：`CylinderDome.radius` corr 0.994、`FourStage.baseRadius` corr 0.993、
`Cuboid.height` corr 0.978、`GabledRoof.length` corr 0.959。

**⚠️ 读 R² 的方法**：`pred_std/true_std ≈ 0.3` 说明模型基本在输出一个常数，
此时 corr ≈ 0，R² 完全由"那个常数的均值偏差"决定 —— 在 50 个测试样本上偏一点就能把 R² 压成负数。
所以这一档参数的负 R² **是"没信号"的签名，不是"拟合比均值还差"**。判据应该看 corr + p/t，不要只看 R²。

**共同点：能读出来的全是绝对尺寸和整体形状，读不出来的全是"建筑内部找参照"的相对量/偏移量**
（翼从哪里起 / 凹口往哪偏 / 鼓肚多少）。这批不是数据量问题 —— 干净数据反而更差，
说明是任务本身在"归一化 + 随机姿态"这个输入表示下病态。

`IndentedCuboid.offsetX/offsetY` 大概率与 rz 同源：偏移方向在导出坐标系里被 rz 混合，
而 rz 本身不可辨识（见《朝向 rz 回填》），在含未知 rz 的坐标系里回归方向性偏移，
标签本身就是多值的。

**⚠️ 日志陷阱（不影响指标，别被误导）**：`v4_reg_train.log` 里 test 段打印的是
`=== PCT Regression (neighbor) | mode=test ===`，但实际用的**是 basic**。
原因：训练段脚本显式传了 `--pct_variant basic`，test 段没传，`main_reg.py:796` 那行只是打印
`args.pct_variant`（CLI 默认值 "neighbor"）；真正建模型走 `load_checkpoint()`，
从 checkpoint 里的 `pct_variant` 字段读（`main_reg.py:606`）。所以指标是对的，
只有那行日志文案不可信。v3 脚本同样如此。

### 回归 v4-1_normals — 四类重参数化验证（2026-09-15）

目的：验证 v2.3.10 的 target 重参数化是否比旧 v4 标签更适合回归。只重训 4 类：
`LHouse / TruncatedPyramidRoof / HalfCylinderRoof / IndentedCuboid`。训练脚本为
`/home/xubo/pointnet/pct_simple/train_pct_reg_normals_v4_1.sh`，输出后缀
`_v4-1_normals`；Windows 侧产物已同步到 `E:/pointnet/pct_simple/logs/`。

数据生成：先用修复后的 `augment_dataset.py` 只增强这 4 类，命令口径：

```bash
python augment_dataset.py --input E:/pointnet/datasets --output E:/pointnet/datasets_aug --classes HalfCylinderRoof TruncatedPyramidRoof LHouse IndentedCuboid --num_points 2048 --outlier_extent 0.08 --no-drop_bottom --overwrite
```

增强结果：`success=2000, failed=0`；bbox-min frame drift：median=0.0083、p99=0.0194、max=0.0304。

**v4-1 test split 指标摘要：**

| 类 | 结论 |
|---|---|
| `HalfCylinderRoof` | 可用。`length` R²=0.938、`width` R²=0.852、`wallHeight` R²=0.681；去掉 `radius` 单独回归是正确方向，`roofRadius=width/2` 派生即可。 |
| `TruncatedPyramidRoof` | 部分改善。`bottomLength` R²=0.797、`bottomWidth` R²=0.648、`totalHeight` R²=0.925、`wallRatio` R²=0.696；`topLengthRatio/topWidthRatio` 仍一般（0.398/0.453）。 |
| `LHouse` | 外包络和高度很好，缺口比例仍难。`outerLength` R²=0.925、`height` R²=0.945；`outerWidth` R²=0.517；`cutoutLengthRatio` R²=0.116、`cutoutWidthRatio` R²=-0.273。 |
| `IndentedCuboid` | 外框/高度很好，内凹位置仍失败。`outerLength` R²=0.785、`outerWidth` R²=0.656、`outerHeight` R²=0.940、`innerHeight` R²=0.929；`innerLengthRatio/innerWidthRatio` ≈0.23；`innerMinXRatio/innerMinYRatio` <0。 |

**逐参数明细（test）：**

| 类 | 参数 | MAE | R² |
|---|---|---:|---:|
| HalfCylinderRoof | length | 0.939 | 0.938 |
| HalfCylinderRoof | width | 0.786 | 0.852 |
| HalfCylinderRoof | wallHeight | 0.537 | 0.681 |
| TruncatedPyramidRoof | bottomLength | 1.260 | 0.797 |
| TruncatedPyramidRoof | bottomWidth | 1.538 | 0.648 |
| TruncatedPyramidRoof | topLengthRatio | 0.085 | 0.398 |
| TruncatedPyramidRoof | topWidthRatio | 0.075 | 0.453 |
| TruncatedPyramidRoof | totalHeight | 0.495 | 0.925 |
| TruncatedPyramidRoof | wallRatio | 0.033 | 0.696 |
| LHouse | outerLength | 1.702 | 0.925 |
| LHouse | outerWidth | 1.087 | 0.517 |
| LHouse | cutoutLengthRatio | 0.103 | 0.116 |
| LHouse | cutoutWidthRatio | 0.059 | -0.273 |
| LHouse | height | 0.256 | 0.945 |
| IndentedCuboid | outerLength | 1.547 | 0.785 |
| IndentedCuboid | outerWidth | 1.335 | 0.656 |
| IndentedCuboid | outerHeight | 0.454 | 0.940 |
| IndentedCuboid | innerLengthRatio | 0.074 | 0.236 |
| IndentedCuboid | innerWidthRatio | 0.074 | 0.232 |
| IndentedCuboid | innerHeight | 0.324 | 0.929 |
| IndentedCuboid | innerMinXRatio | 0.149 | -0.126 |
| IndentedCuboid | innerMinYRatio | 0.134 | -0.023 |

**当前判断：**

- v4-1 适合作为后续插件测试的候选后缀，但生产默认是否从 `_v4_normals` 改到 `_v4-1_normals`，需要先在 QGIS 真实叠加效果里看 4 类视觉表现。
- 对 `HalfCylinderRoof`，参数设计已经比旧 `radius` 单独回归更合理。
- 对 `LHouse` / `IndentedCuboid`，神经网络对"缺口比例/缺口位置"仍明显不稳；这批参数后续更适合接几何规则化或交互式微调，而不是继续单纯堆 PCT。
- 训练日志末尾出现 `$'\r'` 是脚本 CRLF 换行问题，发生在训练和 test 全部完成后，不影响模型。Ubuntu 侧可用 `sed -i 's/\r$//' train_pct_reg_normals_v4_1.sh` 修正。
- 日志 test 段仍可能打印 `(neighbor)`，但 4 个 `regression_config.json` 均为 `"model": "basic"`，实际模型是 basic + normals。

### 回归历史：PCT 2 变体混合部署（v2/v3，旧数据）

> ⚠️ 以下表格**全部基于修复前的 `datasets_aug`**，仅作对照，不要作为选型依据。

**变体选择：neighbor 10/13 胜出**

| 类 | 参数数 | basic avg R² | neighbor avg R² | 部署变体 |
|----|:---:|:---:|:---:|:---:|
| Cylinder | 2 | 0.985 | **0.989** | neighbor |
| ConeCylinder | 3 | 0.743 | **0.953** | neighbor |
| HalfCylinderRoof | 4 | **0.844** | 0.729 | **basic** |
| Cuboid | 3 | 0.697 | **0.778** | neighbor |
| GabledRoof | 4 | 0.718 | **0.739** | neighbor |
| PyramidRoof | 4 | 0.334 | **0.625** | neighbor |
| CylinderDome | 4 | **0.584** | 0.520 | **basic** |
| AsymmetricGableHouse | 6 | 0.328 | **0.468** | neighbor |
| LHouse | 5 | **0.414** | 0.389 | **basic** |
| TruncatedPyramidRoof | 6 | 0.323 | **0.415** | neighbor |
| FourStageRoundTower | 6 | 0.014 | **0.414** | neighbor |
| IndentedCuboid | 8 | 0.172 | **0.316** | neighbor |
| TwoGableHouses | 7 | 0.014 | **0.090** | neighbor |

**分档：**

| 可用 (avg R²>0.6) | 部分可用 (0.3-0.6) | 🔴 困难 (<0.3) |
|---|---|---|
| Cylinder (0.989) | PyramidRoof (0.625) | **IndentedCuboid** (0.316) |
| ConeCylinder (0.953) | CylinderDome (0.584) | |
| HalfCylinderRoof (0.844) | AsymmetricGableHouse (0.468) | |
| Cuboid (0.778) | TruncatedPyramid (0.415) | |
| GabledRoof (0.739) | FourStageRoundTower (0.414) | |
| **TwoGableHouses (0.811)** | LHouse (0.414) | |

### 🔴 历史灾难参数 — PointNeXt → v3 → v4

| 参数 | PointNeXt R² | v3 R² | **v4 R²** | 评估 |
|---|---:|---:|---:|---|
| bulge (CylinderDome) | −0.08 | +0.599 | **+0.322** | ⚠️ 保持在正区间但退步；corr 0.578 有信号，MAPE 22.5%→28.5% |
| middleBulge (FourStage) | −0.85 | −0.057 | **−0.436** | ❌ 仍不可辨识；corr −0.241、p/t 0.34（详见下方结论 3） |
| wallRatio (TwoGable) | 0.06 | 0.762 | **+0.749** | ✅ 已彻底解决，不再是灾难参数 |
| innerWidth (IndentedCuboid) | 0.21 | 0.177 | **+0.355** | ⚠️ 改善但仍弱；corr 0.658、p/t 0.61，预测方差不足 |
| ridgeLength (AsymmetricGable) | 0.52 | 0.607 | **+0.581** | ✅ 持平 |

### ✅ 法向量通道实验（阶段 2 全量 13 类，2026-09-10 完成）

根因：bulge/middleBulge 曲率参数学不动（R²≈0），2048 个纯 XYZ 点缺曲率信息。解法：**PCA 估计法向量**（kNN 局部平面拟合，不用 mesh 真值）作为额外点通道（3→6 通道），训练/推理用同一 `estimate_normals`。全程结论：

- 阶段 0（小集 A/B）：basic+normals 胜出（bulge +0.265，middleBulge +0.073）
- 阶段 1（neighbor A/B）：neighbor+normals 对 middleBulge 负迁移，判死路
- **阶段 2（全量 13 类，basic+normals，`pct_reg_*_v3_normals/`）** ← 当时的最终结果

> ⚠️ **本节数字全部基于修复前的 `datasets_aug`。** 结论中"法向量通道解掉 bulge"成立，
> 但具体指标已被 v4 取代（见《回归 v4_normals》）：`bulge` v3 0.599 → **v4 0.322**（退步但仍为正），
> `PyramidRoof.wallRatio` 0.831 → 0.945，`TruncatedPyramidRoof.bottomWidth` −0.479 → 0.658。
> 选型结论（basic + 法向量作为单一生产变体）不变。

**整体 mean R²（test，13 类平均）**：

| 变体 | mean R² | 说明 |
|---|---:|---|
| v2 (basic，当前生产) | 0.468 | — |
| v2_neighbor | 0.655 | kNN 图 6 通道边特征 |
| **v3_normals (basic + 法向量)** | **0.658** | ✅ 新候选 |

**核心曲率参数**：

| 参数 | v2 (basic) | v2_neighbor | **v3_normals** | 判定 |
|---|---:|---:|---:|---|
| **bulge** (CylinderDome) | -0.686 | -0.226 | **+0.599** | ✅ 彻底转正（MAPE 36.8%→22.5%） |
| **middleBulge** (FourStage) | -0.851 | -0.236 | **-0.057** | ⚠️ 大幅改善但仍≈0（MAPE 46.4%→26.0%） |

**连带大赢**：FourStage baseHeight/middleHeight 0.313/0.312→0.762/0.813；PyramidRoof width −0.192→+0.460、wallRatio −0.104→+0.831；TwoGable width −0.531→+0.850、angle −0.358→+0.487、ridgeRatio −0.201→+0.600；IndentedCuboid outerHeight 0.588→0.964；ConeCylinder cylinderRatio 0.271→0.802。

**回归项（诚实记录）**：cylinder height 0.981→0.957（仍>0.95）；halfcylinder width 0.930→0.843、radius 0.936→0.821；**truncatedpyramid bottomWidth 0.425→−0.479（崩塌）**。

**结论/建议**：v3_normals 整体≈v2_neighbor，但**唯一解掉 bulge**，且 basic 无 kNN 图、推理更快更简、PCA 法向量在合成+真实扫描两场景都成立。**建议 basic+normals 作为单一生产变体**；追求每类最优可做 per-class 混合（v3 用于 cylinderdome/fourstage/halfcylinder/lhouse/pyramidroof/conecylinder/indentedcuboid，neighbor 用于 asymgable/cuboid/cylinder/gabledroof/truncatedpyramid/twogable）。分类 `pct_cls_v3` F1 0.9923 vs `pct_cls_v2` 0.9892（边际提升）。

### 🔴 问题诊断

**IndentedCuboid 过拟合**（末 epoch 的 train_loss / val_MAE / val_RMSE，v4 值取自 `train_history.csv`）：

| 类 | train loss | val MAE | val RMSE | 诊断 |
|----|:---:|:---:|:---:|---|
| TwoGableHouses (v4) | 0.211 | 1.440 | 1.757 | ✅ 扩量至 1000 样本后已缓解（avg R² 0.663） |
| IndentedCuboid (v4) | 0.280 | 1.649 | 2.031 | ❌ 仍严重过拟合 |
| FourStageRoundTower (v4) | 0.248 | 0.226 | 0.269 | 正常 |
| Cuboid (v4) | 0.148 | 0.822 | 1.176 | 正常 |

根因：500 样本不足以支撑 7-8 个参数的回归。TwoGable 扩量 1000 后已解决，IndentedCuboid 待扩量。
注意 IndentedCuboid 的问题**不只是过拟合** —— 它的 `offsetX/offsetY` 属结论 3 的"无信号"档，
扩量也救不了（见上）。

**bulge / 曲率类参数**：`CylinderDome.bulge` 已由法向量通道转正（v3 +0.599 / v4 +0.322，
corr 0.578 有信号）；`FourStage.middleBulge` 仍是唯一真正负值的参数，corr −0.241、p/t 0.34，
属"无信号"而非"拟合不好"。2048 点 + 归一化后，局部鼓肚这种二阶量确实在噪声水平。

### 后续改进方向

见 [第九章](#九模型升级路线图)。

---

## 八、修改指南

### 场景 1：新增基元类型

1. **插件端**：`parammodeler_dock.cpp` — 添加 UI 控件 + `randomizeCurrentPrimitiveParams()` 加随机化逻辑 + `pointNetParamsToUiParams()` 加映射
2. **数据生成**：重新跑 `onExportDLDatasetClicked()` 生成新数据
3. **训练**：复制 reg config 跑新的 PCT `main_reg.py --class_name NewPrimitive`（推荐 neighbor 变体）
4. **部署**：`parammodeler_pointnet.cpp:92` — `stemNames` 加新条目 + `pctBestSuffix` 可选添加变体偏好，`parammodeler_config.cpp` — 如有新脚本路径需更新

### 场景 2：更换模型版本 / 变体

通过设置对话框（或直接改代码）：
- 分类：修改设置对话框「分类模型名」（当前 `pct_cls_v2`，v4 重训后改成 `pct_cls_v4`）
- 回归默认后缀：修改设置对话框「PCT 回归默认后缀」（**当前默认 `_v4_normals`**）
- 设置对话框路径：`设置 → PointNet 路径设置`

> 版本 ≥ v2.3.3 后回归是**单变体**（basic + 法向量），不再有 `pctBestSuffix` 每类覆盖表
> （`parammodeler_pointnet.cpp:129` 的注释保留了重新加回的提示，仅在将来确实需要 per-class 时才加）。

**注意**：改对话框设置后需重启插件生效。已有 `QgsSettings` 配置**不会**跟着默认值走 ——
老配置里存着 `_v3_normals` 的要在对话框里手动改，或点「恢复默认值」。

### 场景 3：重新训练

**回归 13 类**（一条命令跑完，含前置数据检查）：

```bash
cd /home/xubo/pointnet/pct_simple
nohup bash train_pct_reg_normals_v4.sh > logs/v4_reg_train.log 2>&1 &
```

**分类**：

```bash
cd /home/xubo/pointnet/pct_simple
nohup bash train_pct_cls_v4.sh > logs/v4_cls_train.log 2>&1 &
```

两者超参（2048 点 / 100 epoch / batch 4 / lr 3e-4 / basic + 法向量；分类 1024 点 / 80 epoch / batch 32 / lr 5e-4）
都写死在校本里，改版本号只需把输出目录后缀递增（`_v4_normals` → `_v5_normals`）并
同步 `pctRegressionSuffix()` 的默认值。

**重训前必须先确认数据**：两个脚本都会检查 `datasets_aug/metadata/augment_config.json` 里有没有
`outlier_extent` 字段（只有修复后的 `augment_dataset.py` 才会写），没有就直接退出。
在旧数据上跑完 13 类是 5 小时，这个检查值 5 分钟。

---


## 九、模型升级路线图

> ✅ **PCT (Li & Shan 2025) 已完成** — 分类 98.92% F1（旧数据），回归 v4 有 **9/13 类 avg R²>0.6**
> 🔴 剩余困难：`LHouse` 0.207；7 个"无信号"参数（见第七章结论 3，扩量也救不了）
> 🚧 **下一步：① 分类 v4 重训（脚本已就绪）→ ② canonical 对齐整套重训（最小验证：只做 Cuboid 一类）→ ③ IndentedCuboid 扩量**
> ✅ 已完成：法向量通道（阶段 0/1/2）、数据端修复（离群点 + 坐标系）

### 已完成

| 方案 | 状态 | 结果 |
|------|:---:|------|
| **PCT (Li & Shan 2025)** | ✅ 完成 | 分类 98.92%、回归 v4 有 9/13 类 avg R²>0.6（详见第七章） |
| basic + neighbor 双变体对比 | ✅ 完成 | neighbor 10/13 胜出，basic 3/13 胜出（旧数据结论） |
| **法向量通道（basic + PCA 法向量）** | ✅ 完成 | 解掉 bulge；v4 起为唯一生产变体 |
| **数据端修复（离群点 extent 0.08 + 坐标系不漂移）** | ✅ 完成 | 回归 avg R² 0.599→0.637，9 类转绿（v2.3.7/v2.3.8） |

### 下一步优先级

#### 🥇 优先级 1：分类 v4 重训（脚本已就绪，一条命令）

```bash
cd /home/xubo/pointnet/pct_simple && nohup bash train_pct_cls_v4.sh > logs/v4_cls_train.log 2>&1 &
```

`main.py` 同样按 max 半径归一化，同样受旧数据的离群点影响，所以 v2 的 98.92% 在新数据上不再成立。
预期：分类对这类扰动不敏感，持平或小升；若反而下降说明另有问题。跑完把 `logs/pct_cls_v4` 同步回来，
并更新第七章分类一节。

#### 🥈 优先级 2：canonical 对齐「整套」重训（当前最有价值的未知项）

**背景**：aux 特征里的 `bbox_x/bbox_y/bbox_volume/aspect_ratio_xy` 用的是**旋转后点云的 AABB**，
被 rz 撑大；rz≈45° 时 AABB 接近正方形，携带的 length/width 信息几乎为零。实例
`Cuboid/sample_00001`：params `14.5 × 6.8 × 7.2`、rz=142°，而 `bboxSize = 15.128 × 14.019 × 7.200`。
这解释了两件事：为什么 `Cuboid.width`（0.539）明显差于 `length`（0.875）；以及
`TruncatedPyramidRoof` 的 bottom/top 长度宽度类参数长期最难。

**为什么之前判"净效果为零"不算数**：`ab_canonical_align.py` 的 A/B 只测了**半套做法** ——
推理时把点云转到 canonical 姿态、aux 仍用原姿态的 AABB。该脚本自己的注释就写明这会
让 `(云, aux)` 组合落到训练流形之外，并明确说真正的做法是"训练也 canonical 化 + aux 用旋转后
点云重算"，当时因成本高搁置。另外那个 A/B 跑在 **2026-09-11 20:00，即损坏数据上**，本身也该重测。

**最小验证（建议先做这个，成本 ~30 分钟）**：
只挑 `Cuboid` 一类，导出时/训练前把点云 canonical 旋转、aux 用旋转后重算的 bbox，重训一次
（100 epoch）。判据：`width` 的 R² 是否从 0.54 跳到 0.85 量级。
- 跳 → 这条路成立，推全类重训，`[parammodeler_pointnet.cpp:464]` 那行 `--canonical_align` 也要恢复
- 不跳 → 彻底排除，以后不再纠结 aux 的旋转污染

#### 🥉 优先级 3：数据端增强 + 扩量

**3a. 随机裁切 / Mixup**（减少 IndentedCuboid 过拟合）：

| 增强 | 当前状态 | 建议 |
|------|---------|------|
| 随机裁切 | 未用 | 模拟遮挡，裁掉 10-30% 点 -> 强制模型用局部线索推理 |
| Mixup / CutMix | 未用 | 点云 mixup 可提升泛化，特别适合多参数空间 |
| Jitter | 已用 sigma=0.003 | 扩大到 0.005-0.01 |

**3b. 扩量**：IndentedCuboid 保持 500 样本（train loss 0.280 vs val RMSE 2.031 仍是教科书过拟合）。
注意：扩量只可能改善它的 6 个尺寸参数，`offsetX/offsetY` 属"无信号"档，扩量无用。

#### 优先级 4：架构升级（如果数据端不解决问题）

| 候选 | 核心优势 | 匹配度 | 迁移难度 |
|------|---------|:---:|:---:|
| **Swin3D** (Microsoft, CVPR 2024) | cRSE 感知局部几何差异；预训练可用 | (5/5) | 中 |
| **Point Transformer V3** (Wu et al., 2024) | 推理极快；NoKSR backbone | (4/5) | 中 |
| **Equivariant Diffusion** (TPAMI 2025) | SO(3)等变；联合位姿+形状 | (3/5) | 高 |

**推荐首选 Swin3D**：
- 迁移量 ~200-300 行（替换 PCT 的 backbone）
- 保留 PCT 的 aux_features 和双变体机制
- 预训练权重可从 Structured3D 加载
- 代价：推理速度比 PCT 慢 30-50%

#### 优先级 5：分类+回归联合训练

合并到一个模型共享 backbone，两个 head 分别输出类别和参数。消除分类误差->回归误差的传导（当前 TwoGableHouses 分类 95% 还有 5% 分错，错分后回归结果无意义）。

### 评估基准（v4，2026-09-14）

| 参数 | PointNeXt R² | v3 R² | **v4 R²** | 目标 R² | 状态 |
|------|:---:|:---:|:---:|:---:|---|
| bulge (CylinderDome) | −0.08 | 0.599 | **0.322** | >0.6 | ⚠️ 有信号但退步，corr 0.578 |
| middleBulge (FourStage) | −0.85 | −0.057 | **−0.436** | >0.5 | ❌ 无信号档，扩量无用 |
| wallRatio (TwoGable) | 0.06 | 0.762 | **0.749** | >0.7 | ✅ 达标 |
| innerWidth (IndentedCuboid) | 0.21 | 0.177 | **0.355** | >0.6 | ⚠️ 预测方差不足（p/t 0.61） |
| ridgeLength (AsymmetricGable) | 0.52 | 0.607 | **0.581** | >0.8 | ⚠️ 持平，距目标仍远 |
| wingWidthRatio (LHouse) | — | −0.287 | **−0.927** | >0.5 | ❌ 无信号档（corr 0.028） |

> 判定口径见第七章结论 3：**corr ≈ 0 且 pred_std/true_std ≈ 0.3 的，是"输入里没有这个信号"，
> 不要靠加数据/换架构去追**。当前 7 个这类参数：
> `FourStage.middleBulge`、`LHouse.wingWidthRatio`、`IndentedCuboid.offsetY`、
> `AsymmetricGableHouse.ridgeRatio`、`LHouse.wingRatio`、`IndentedCuboid.offsetX`、
> `FourStage.middleTopRadius`。

---

## 十、插件版本变更日志

### v2.3.1 (2026-08-05) — 模型路径统一 v2 + PCT 超参修复 + 数据集追加模式

**模型路径**
- `regressionModelSuffix()` 默认值从 `_aux` 改为 `_v2`（4 处：config 默认值、设置对话框复位、.h 注释、pointnet.cpp 回退）
- 策略不变：分类 `pct_cls_v2`，回归默认 `_v2_neighbor`（10 类）+ `_v2`（CylinderDome / HalfCylinderRoof / LHouse）

**PCT 超参修复（main.py / main_reg.py）**
- `--pct_d_model` 默认值 384 → 256
- `--pct_heads` 默认值 8 → 4
- `--pct_blocks` 默认值 6 → 4
- 修复原因：checkpoint 用 256/4/4 训练，argparse 默认值被误改为 384/8/6，导致 `load_state_dict` 尺寸不匹配

**训练脚本修复（train_pct_cls.sh / train_pct_reg.sh / train_pct_all.sh）**
- PCT_D_MODEL/HEDS/BLOCKS 恢复为 256/4/4
- LOG_DIR 统一使用 v2 命名：`pct_cls_v2`、`pct_reg_*_v2`、`pct_reg_*_v2_neighbor`
- 三个脚本均添加 `export PYTHONUNBUFFERED=1`

**数据集生成：追加模式 + 单类替换**
- `generateFullDataset`：检测已有 `sample_params.json` → 显示各类现有数量 → 可选「追加」（只补差额，文件续号，metadata 合并）或「覆盖」（全删重建）
- `generateSinglePrimitiveDataset`：可选「替换」（删旧+重建+合并 metadata）或「追加」（保留旧数据，续号添加）
- 回归只覆盖 13 类：TriPrismPyramid 无需回归（仅分类），`parammodeler_pointnet.cpp` stemNames map 中不含

**TwoGableHouses 扩量 + 增强 + 遮挡修复**
- 单类追加 500 → 1000 样本（train 800 + val 100 + test 100）
- 增强：仅归一化+采样，不加孔洞/噪声（保留顶面完整性）
- 从 `isBoxLike` 移除：6 面 L/V 形墙被 4 面 box 遮挡假设破坏，导出点云严重失真
- ⚠️ LHouse 和 IndentedCuboid 也在 `isBoxLike` 中，可能有类似遮挡问题，待后续验证
- 重新训练 `pct_reg_twogable_v2_neighbor`（100 epoch，neighbor 变体）
- 修复 `QJsonArray::append` 嵌套 bug（val/test metadata 被吞）

### v2.3.0 (2026-07-29) — 坐标系居中 + 微调体验升级

**坐标系**
- `centerMeshOnBaseFace()`：14 类基元统一底面中心原点
- 旋转绕自身中心，tx/ty = 建筑中心世界坐标
- auto-align 代码精简：`alignModelToPointCloud()` 共用函数（90行→30行）

**微调体验**
- Ctrl+滚轮 10x 精调：`FineTuneFilter` 事件过滤器
- DL 预测值锚点 + "↺ Reset to DL prediction" 一键复位按钮
- 参数分组标题：8 类复杂基元的 QFormLayout 加粗分隔线

### v2.2.0 (2026-07-27) — TriPrismPyramid + 纯数据双接口

- 新增 TriPrismPyramid 基元（三棱柱+三棱锥）
- 14 类基元全部支持纯数据接口（`BuildMesh::build*(const XxxParams&)`）
- 姿态归一化闭环：auto-align 从 metadata center 计算 tx/ty/tz

### v2.1.4 — PCT 模型部署

- PCT 分类 98.92% F1
- PCT 回归 neighbor + basic 混合部署
- 3D 预览消失修复 + 底面颜色修复

### v2.3.2 (2026-08-06) — TwoGable 回归增强 + 角度映射修复 + 3D 场景清除

**TwoGableHouses 回归模型重新训练**
- 仅扩充数据量至 1000 样本（train 800 + val 100 + test 100），无额外增强（不删侧面、不加孔洞/噪声）
- 仅重新训练参数回归（分类模型不变）
- 结果：`pct_reg_twogable_v2_neighbor` MAE 3.15→1.70（-46%），R² 0.41→0.81，从「困难」升入「可用」档
- 数据量翻倍有效解决了 500 样本→7 参数回归的过拟合问题
- 其他 12 类回归模型不变（两次训练间仅有随机波动）

**角度映射 Bug 修复**
- **根因**：`applyToUI()` 硬编码 `slider->setValue(v * 100)`，但 `spinBoxTGAngle` 的 slider 通过 `bindSliderSpin` 用了 multiplier=10（因为角度范围 135-180°）
- **Bug 链路**：预测角度 139.40 → slider 获值 13940 → clamp 到上限 1800 → 双向绑定回写 `1800/10=180.0` 覆盖 spinBox
- **修复**：`parammodeler_pointnet.cpp` — `applyToUI()` 中移除所有手动 `slider->setValue()` 调用。`bindSliderSpin` 的双向绑定会在 spinBox 值变更时自动用正确 multiplier 同步 slider
- 影响范围：`set` lambda + `setTotalAndWallRatio` lambda + `setTotalAndCylinderRatio` lambda + IC offset 两处

**3D 场景清除功能**
- `menuLoad3D` 菜单新增 "Clear 3D scene" 选项（`actClear3D`）
- 实现 `ParamModelerScene3D::clearAll3DEntities()`：清除 Qt3D 实时预览实体 + legacy 模型图层
- dock 端直接通过 `m_pointCloudLayer` 指针清除点云：先清 3D Map Settings layers，再从 QgsProject 删除，确保 3D 场景正确刷新
- dock.h 新增 `QgsMapLayer *m_pointCloudLayer` 缓存已加载的点云图层指针

### v2.3.3 (2026-09-10) — 回归模型切换 v3_normals（法向量）+ 点云连续加载崩溃修复

**回归模型接入 v3_normals（basic + PCA 法向量）**
- 阶段 0/1/2 法向量实验全部完成：bulge（CylinderDome）R² -0.686→+0.599 彻底转正；middleBulge（FourStage）-0.851→-0.057 大幅改善但仍≈0
- 整体 mean R²（test，13 类）：v2 (basic) 0.468 → v2_neighbor 0.655 → **v3_normals 0.658**
- 13 类统一 `pct_reg_*_v3_normals`，删掉 `pctBestSuffix` 例外表（原来 CylinderDome/HalfCylinder/LHouse 指 `_v2`）
- 分类保持 `pct_cls_v2`（法向量只加给回归，分类与法向量无关；v2→v3 仅噪音级提升）
- 关键机制：`main_reg.py` predict 从 checkpoint 自动读 `use_normals`，推理时用 PCA 从 XYZ 现算法向量，插件推理命令零改动

**点云连续加载崩溃修复**
- 症状：加载一个点云到 3D 后再加载另一个 → 0xC0000005 读取 0xFFFFFFFFFFFFFFFF
- 根因：`loadExternalPointCloud` 先删旧 layer 再遍历 3D settings，残留悬空指针
- 修复：删除旧 layer 前先清 3D settings，删除后只追加新 layer

### v2.3.4 (2026-09-10) — 对齐修复：对齐目标改为点云 bbox 中心

用户反馈"模型和点云对齐不太好"（上下浮 + 水平错 + 调参往两边长）。定位到两个独立根因并修复前两个，
第三个（旋转）与方案 B（左下角锚点）留待后续。

**根因 1：对齐目标用错了统计量（可量化，必然发生）**
- 点云侧 `pointCloudInfo.center` 是**采样点质心**（`exportpointcloud.cpp` 的 `computeDLPointCloudInfo`），
  采样比例屋顶 60% / 墙 40% 且底面被剔除 → 平屋顶类质心 z ≈ 0.8h
- 模型侧 `alignModelToPointCloud` 用的是 mesh **bbox 中心** z = 0.5h
- 两者相减 → 模型整体抬高 **0.3h**（h=6m 即 1.8m）；非对称底面 X/Y 同样错位
- 修复：新增 `bboxSize` 出参（JSON 里本来就有），对齐统一用 `bboxMin + bboxSize/2`

**根因 2：显示路径和对齐路径各算各的**
- `metadataPointCloudInfoForInput` 三条返回路径的 `center` 语义不同：JSON/PLY → 质心；都没命中 → 归一化后点云的 bbox 中心 ≈ (0,0,0)
- 显示路径在坏记录时改用模型 mesh 估算 center/scale，对齐路径却直接用 ≈0 → 点云画在 A、模型对到 B
- 修复：抽 `pointCloudMetadataLooksBuggy()` 共用判据；坏记录不参与对齐；
  `loadPointCloudToQGIS3D` 对着**真正显示的点集**累积 bbox → `m_displayCloudBBoxCenter`，
  `pointCloudAlignTarget()` 优先用它（且只在显示文件==当前输入文件时）；
  对话框流程改为**先显示点云再对齐**，对齐后 `onUpdatePreview()` 推位姿

**未做（下一步）**
- 旋转：DL 不预测 rz、align 也不估位姿，点云带 rz 时朝向仍是歪的
  → **v2.3.6 已解决**：`applyMetadataRz()` 回填 metadata 的 rz 真值，对齐参考点改在旋转后取
- 方案 B（左下角锚定）：调参对称生长导致已对齐部分被推开（见 `scripts/grow-anchor-design.md`）

**改动文件**：`parammodeler_dlutils.{h,cpp}`（bboxSize 出参）、`parammodeler_dock.{h,cpp}`（对齐目标解析、显示 bbox 累积、对话框顺序）、`README.md`

### v2.3.5 (2026-09-10) — 生长锚点落地（方案 B）：长方体类左下角锚定

用户反馈"高度啥的对齐的也一般"。中心锚定下预测高度偏了会**上下各分一半**（既浮起又扎进地里），
角锚定后误差只往一侧堆 —— 这是方案 B 的对齐侧收益（真正的尺寸误差仍需回归精度解决）。

**锚点判定集中到一处**：`BuildMesh::usesCornerAnchor()`（`buildmesh.cpp/h`）

| 锚点 | 类 |
|---|---|
| 左下角（原点即 (0,0,0)，跳过居中） | Cuboid / GabledRoof / PyramidRoof / TruncatedPyramidRoof / HalfCylinderRoof / IndentedCuboid / AsymmetricGableHouse / LHouse / TwoGableHouses |
| 底面中心（`centerMeshOnBaseFace`） | Cylinder / ConeCylinder / CylinderDome(Hemisphere) / FourStageRoundTower / TriPrismPyramid |

**逐类核实**（跳过居中的前提）：9 个角锚定类的构建代码都以 (0,0,0) 为原点、footprint 全在 +X/+Y 象限、
左下角是真实直角 —— LHouse 缺口在右上 (`buildLHouse`)、HalfCylinderRoof 弧在竖向底部仍是完整矩形、
IndentedCuboid 外底是完整矩形、**TwoGableHouses 从 A(0,0) 起沿 +X/+Y 展开**（`buildTwoGableHouses`：
`dir=(cos(turnRad), sin(turnRad))`，turnRad∈[0°,45°] 故两分量均 ≥0，minX/minY 都在 A）。
→ 上次悬着的 TwoGableHouses 锚点据此定案：**用左下角**（凹角在两屋交接的 B/C 处，不在锚点）。

**对齐侧**：`alignModelToPointCloud(mesh, pcRef, primitiveType, ...)` 按类型取 bbox 左下角或中心；
`pointCloudAlignTarget()` 同步（`m_metadataBBoxMin` / `m_displayCloudBBoxMin` 新增）。
`parammodeler_scene3d.cpp` **不用改** —— 变换是 `T·Rx·Ry·Rz`（先绕自身原点转再平移），
两种锚点都兼容，只是角锚定下旋转轴变成左下角（已确认是期望行为）。

**连带影响（已核对，无破坏）**：导出/采样走同一个 `BuildMesh::build`，所以新导出的合成点云
原点也变成左下角。训练无影响 —— 点云喂网络前按自身质心+最大半径归一化，平移无关；
`bboxSize`/`scale` 也是平移无关量；老数据集（居中坐标系）的 metadata 与显示/对齐自洽读取，照常可用。

**未做**：旋转（rz）。且注意角锚定下"bbox 角对 bbox 角"**不是旋转不变的**（中心对中心在对称底面上是），
所以带 rz 的点云在切换后 X/Y 残余可能更明显 —— 位姿估计要紧接着做。
→ **v2.3.6 已解决**，见上面《朝向 rz 回填》一节：rz 从 metadata 真值回填（不训练），
对齐参考点在**旋转后**的 mesh 上取，两侧恢复同一语义。

**改动文件**：`buildmesh.{h,cpp}`（usesCornerAnchor + 跳过居中）、`parammodeler_dock.{h,cpp}`（对齐参考点按类）、`README.md`

### v2.3.7 (2026-09-11) — 对齐目标改稳健 bbox + datasets_aug 增强破坏坐标系（离群点污染）

用户反馈"参数估计完返回界面微调时，模型和点云的左下角没对齐"，且"最简单的长方体预测也不理想"。
定位到**两个独立根因**，都在点云统计量层面，与对齐公式本身无关。

**先说没问题的**：`alignModelToPointCloud` 的公式是精确的 —— 点云 = `R·M + T`，两侧都取
"旋转后点集的 AABB 极值"，逐分量 min 对常数平移可交换，所以 `pcRef - mRef ≡ T`（导出平移）。
参数正确时角对角必然重合。问题出在 `pcRef` 用的是**被污染的点云 bbox**。

#### 根因 A：显示 bbox 被离群点主导（插件侧）

- `loadPointCloudToQGIS3D` 的 `accumulateDisplayPoint` 对**所有**显示点取硬 min/max
- `datasets_aug` 每朵云含约 1% 离群点（见根因 B），硬 min/max 被它们完全接管
- `pointCloudAlignTarget()` 又**优先**用这个 `m_displayCloudBBoxMin`
- 实测（每朵云 10–14 个离群点，占 0.5–0.7%）：角锚定点被拉偏

| 样本 | rz | 全体 bboxMin（归一化） | 去离群后 bboxMin | 偏移 |
|---|---:|---|---|---:|
| `Cuboid/sample_00487` | 26° | (−1.049, −0.725, −0.987) | (−0.600, −0.725, −0.718) | 3.35 m |
| `Cuboid/sample_00451` | −180° | (−0.754, −1.122, −1.148) | (−0.754, −0.599, −0.529) | 6.82 m |
| `PyramidRoof/sample_00484` | 1° | (−0.961, −0.938, −0.726) | (−0.828, −0.305, −0.726) | 6.59 m |
| `GabledRoof/sample_00467` | 13° | (−1.102, −1.000, −1.080) | (−0.894, −0.802, −0.816) | 4.08 m |

**注意**：这也解释了为什么"理论上该对得很准"的 `sample_00487`（rz=26°，参数误差放大系数很小）同样不对 ——
参考点本身就错了，与参数误差无关。

**修复**：新增 `robustBBoxFromPoints()`，逐轴取 **1% 分位数**代替硬 min/max
（`n<100` 退回硬 min/max）。分位数不会削掉建筑本体：建筑在某轴上的极值是被一整条边/面（长方体）
或平方根聚集的点列（圆柱）逼近的，1% 分位与真实极值几乎重合。
三处 bbox 累积点全部改用它。

#### 根因 B：`augment_dataset.py` 破坏导出坐标系（数据侧，影响训练）

`augment_points()` 里的 `normalize_points(points)` 是**多余的重新归一化**，且**做完不映射回去**。

关键事实：导出的 `.txt` 点云**不是**以自身 mean/半径归一化的。实测 `datasets/test/Cuboid/sample_00487.txt`：
`mean = (−0.049, 0.018, 0.308)`、`max半径 = 1.094` —— 但 `p*scale + center` 能精确还原原始坐标
（bboxMin 的 x/y 分毫不差）。也就是导出时的 `center`/`scale` 是对**另一批点**算的。

所以那次重新归一化让整朵云平移+缩放，**实测漂移 1.6–1.8 m**，插件的 `p*scale+center` 反归一化跟着漂。

另外两个副作用：
- `add_outliers(extent=1.15)` 的离群点撒在归一化空间 `[-1.15,1.15]³`，最远到半径 1.99 ——
  比建筑自身半径（1.0）还远。真实扫描离群点应是建筑跨度的几个百分点，不是 115%
- 加完离群点**不再归一化**，存盘点云 `max|p|` 变成 1.0–2.0 随机
  → `main_reg.py` / `main.py` 的 `normalize_points` 按 max 半径归一化，
  每个样本被**随机缩放了最多 2 倍**，绝对尺度信息被打乱

**可复用的自洽性判据**（本次靠它定位）：
```
归一化点云的 逐轴 range × metadata.scale  应当恒等于  metadata.bboxSize
```
| 数据集 | x 比 | y 比 | z 比 | max\|p\| |
|---|---:|---:|---:|---:|
| `datasets`（原始） | 0.999 | 1.000 | 0.983 | 0.998 ✓ |
| `datasets_aug`（修复前） | 1.240 | 1.246 | **2.754** | 1.526 ✗ |

**修复**（`augment_dataset.py`）：
- `extent` 1.15 → **0.08**，提成 CLI 参数 `--outlier_extent`（占建筑跨度 8%，对 10 m 建筑约 ±1.4 m）
- `add_outliers` 加**半径钳制**（`‖p‖ ≤ 1`）—— 让"存盘云不出建筑半径"这个不变式**结构上成立**，不靠调常数
- `augment_points` 改为：记住输入的 `(m, r)` → 在自归一化坐标系里做增强 →
  **`pts * r + m` 映射回导出坐标系** → 再采样
- 新增坐标系漂移遥测，>5% 告警

**修复效果**（400 个测试样本）：

| 指标 | 修复前 | 修复后 |
|---|---:|---:|
| XY 对齐偏差 | ~1.5–1.8 m | 中位 **0.149** / p90 0.322 / max 2.298 m |
| Z 对齐偏差 | — | 中位 0.227 m（= skipBottom 固有值，非 bug） |
| 坐标系漂移 | — | 中位 0.0087 / p99 0.0223 / max 0.0290（阈值 0.05） |

#### 顺带确认

- `datasets_aug/metadata/sample_params.json` 是 `datasets` 的**逐字节拷贝**（7500/7500 条记录 JSON 全同，
  两文件同为 8,779,879 字节）。`copy_metadata()` 只做 `shutil.copy2`，不重算 ——
  修复后（离群点变小 + 坐标系保住）这份拷贝对 aux 是**正确**的（方案 A：aux 用建筑 bbox，不受噪点影响）
- `pointCloudInfo.skipBottom` 7500 条全为 `true` → C++ 导出已跳过底面，
  Python 的 `drop_bottom_face(0.015)` 是冗余兜底，只会再啃掉墙脚 0.015，
  造成 ~0.2 m 的系统性 Z 偏移。重生成时建议 `--no-drop_bottom`

#### ⚠️ 待办：必须重训

点云变了 → 现有模型作废。**分类和回归都要重训**（`train_pct_cls.sh` 和 `train_pct_reg_normals.sh`
的 `DATA_ROOT` 都是 `datasets_aug`；`main.py` 同样用 max 半径归一化，一样被离群点影响）。

**重训流程**（详见《八、修改指南》）：
```bash
# 1) 先空跑一个小类验证遥测（drift 应全部 < 0.05）
python augment_dataset.py --input /home/xubo/pointnet/datasets \
    --output /home/xubo/pointnet/datasets_aug --classes Cuboid \
    --outlier_extent 0.08 --no-drop_bottom --overwrite
# 2) 确认无误后全量
python augment_dataset.py --input /home/xubo/pointnet/datasets \
    --output /home/xubo/pointnet/datasets_aug \
    --outlier_extent 0.08 --no-drop_bottom --overwrite
# 3) 重训（分类 + 回归）
bash train_pct_cls.sh
bash train_pct_reg_normals.sh
```

**重训后需要复盘的结论**：第七章里"哪些参数学不动（corr≈0）"的分析建立在被污染的归一化上，
需要重做 —— 那几个参数（wingRatio / ridgeRatio / middleBulge / middleTopRadius / offsetX/Y）
未必真的不可辨识。

> ✅ **已在 v2.3.8 完成复盘**：其中 `ridgeRatio` / `middleTopRadius` 确实翻身了，
> 但 `wingRatio` / `wingWidthRatio` / `middleBulge` / `offsetX/Y` 在干净数据上**仍然不可辨识**
> （有些还更差）—— 它们不是被数据质量埋掉的，是输入里真的没信号。详见 v2.3.8 与第七章结论 3。

**改动文件**：`parammodeler_dock.cpp`（`robustBBoxFromPoints` + 三处 bbox 累积）、
`augment_dataset.py`（outlier extent/钳制/坐标系映射/遥测）
（训练侧脚本 `train_pct_simple/augment_dataset.py`，不在插件仓库内）

---

### v2.3.8 (2026-09-14) — 回归 v4 重训完成 + 切默认后缀 + canonical 对齐线索

v2.3.7 的待办（"回归与分类都要重训"）里，**回归这一半已完成**，产物 `logs/pct_reg_*_v4_normals/`（13 类），
插件默认后缀切到 `_v4_normals`。分类那一半**尚未执行**。

#### 改动

| 位置 | 改动 |
|---|---|
| `parammodeler_config.cpp:92` | `pctRegressionSuffix()` 默认值 `_v3_normals` → **`_v4_normals`** |
| `parammodeler_config.cpp:233` | 设置对话框提示文案同步（并说明 v4 用的是修复后数据） |
| `parammodeler_config.cpp:258` | 「恢复默认值」按钮同步 |
| `parammodeler_config.h:32` / `parammodeler_pointnet.cpp:127` | 注释里的版本名同步 |

用户已有的 `QgsSettings` 值不受影响（改的只是**默认值**）；老配置里存着 `_v3_normals` 的
需要在设置里手动改，或点「恢复默认值」。

#### 训练结果

训练脚本 `train_pct_reg_normals_v4.sh`（= v3 脚本换输出目录），超参与 v3 完全一致
（basic + 法向量 / 2048 点 / 100 epoch / batch 4 / lr 3e-4 / jitter 0.003），**唯一变量是数据**。
完整数据、逐类逐参数对比、以及"读 R² 的正确方法"见**第七章《回归 v4_normals》**。

一句话：**13 类 Mean MAE 0.770 → 0.709（−8%），62 个参数平均 R² 0.599 → 0.637；
可用类（avg R²>0.6）从 6 个涨到 9 个；被离群点毁掉的那批参数全部翻身**
（`TruncatedPyramidRoof.bottomWidth` −0.479 → +0.658 是最典型的一个）。

#### 三条要记住的结论

1. **旧数据上"某参数学不动"的判断作废。** `ridgeRatio` / `bottomWidth` / `wallRatio` /
   `middleTopRadius` / `coneHeight` 这批在干净数据上全部转正或大幅改善。
2. **看 R² 会误判。** `pred_std/true_std ≈ 0.3` 时模型基本在输出常数，corr ≈ 0，
   此时 R² 由"常数偏了多少"决定，在 50 个测试样本上偏一点就能变成负数 ——
   负 R² 是"没信号"的签名，不是"比均值还差"。判据用 **corr + pred_std/true_std**。
   `Cylinder.radius` 的 R² 从 0.981 掉到 0.940 看着像退步，实际 corr = 0.990、p/t = 1.07，
   模型完全正常。
3. **有一批参数是"输入里真的没有信号"，扩量和换架构都救不了**：7 个
   （`middleBulge` / `wingWidthRatio` / `offsetX,offsetY` / `ridgeRatio` / `wingRatio` /
   `middleTopRadius`），共同点是**"建筑内部找参照"的相对量/偏移量**，而能读出来的全是绝对尺寸。
   `IndentedCuboid.offsetX/offsetY` 大概率与 rz 同源（偏移方向在导出坐标系里被 rz 混合）。

#### 顺带确认（不是 bug）

- `v4_reg_train.log` 的 test 段打印 `=== PCT Regression (neighbor) | mode=test ===`，
  **实际用的是 basic** —— 那行只打印 `args.pct_variant`（CLI 默认 neighbor），
  建模型走 `load_checkpoint()` 从 checkpoint 读 `pct_variant`。指标可信，日志文案不可信（v3 同）。
- 插件侧 `robustBBoxFromPoints()`（1% 分位）**保持不动**：它防的是实际加载的真实点云里的离群点，
  和训练数据修没修无关。

#### 下一步

**canonical 对齐「整套」重训**是本项目当前最有价值的未知项，详见第九章优先级 2。
要点：aux 的 `bbox_x/bbox_y/aspect_ratio_xy` 是**旋转后**点云的 AABB，被 rz 撑大，
rz≈45° 时接近正方形（实例 `Cuboid/sample_00001`：`14.5×6.8` 的真值对应
`15.128×14.019` 的 AABB）。原先"净效果为零"的 A/B 只测了半套做法（转云不转 aux），
且跑在损坏数据上，不能作为否证。建议先只做 `Cuboid` 一类的 30 分钟最小验证。

---

### v2.3.9 (2026-09-14) — 对齐微调体验：底部截面 footprint + 2D 点选平移

这版不是改 DL 模型，而是解决 QGIS 3D 可视化里"自动对齐大致可以，但角点还是差一截"的问题：
自动部分继续保留 bbox 逻辑，同时给人工校正加一个明确的锚点和一次点击平移。

#### 改动

| 位置 | 改动 |
|---|---|
| `parammodeler_dock.cpp` | 点云显示 bbox 改为硬 bbox + 全点云稳健 bbox + 底部截面 footprint 组合 |
| `parammodeler_dock.cpp/h` | 新增 `Pick target for model anchor`：2D 画布显示红 X 锚点和 +X/+Y 方向线，点击目标后平移 `TX/TY` |
| `buildmesh.cpp` | 移除高频 `[BuildMesh] ...` 输出，保留对齐诊断日志 |
| `README.md` / `dl-pipeline-log.md` | 同步当前对齐策略和人工微调工作流 |

#### 自动对齐的当前口径

- 点云显示仍**不依赖 aux**；显示尺度来自原始点文件 + metadata 的 `center/scale`。
- 模型效果仍**依赖 aux**；PCT 回归推理会传 `bbox_x/y/z`、`scale`、`bbox_volume`、`aspect_ratio_xy`。
- 对齐目标优先用实际显示点云的 bbox，而不是 metadata bbox；显示什么就对什么。
- X/Y 优先用底部截面 footprint；底部截面不可靠时退回全点云稳健 bbox；Z 用硬 `z_min`。

#### 手动平移的当前口径

- 红 X 是模型的语义锚点：局部 `(0,0,0)` 经过当前旋转和平移后的 XY。
- 角锚定类的红 X 是外包络左下角；LHouse 不是内拐角，TwoGableHouses 是第一屋 A 点。
- 圆形类红 X 是底面中心；TriPrismPyramid 暂不作为当前重点。
- 点击目标点后只改 `TX/TY`，不改 `TZ`、`rx/ry/rz`、形状参数；因此适合作为自动对齐后的最后一步人工修正。

#### 未验证

本轮未跑 MSBuild / cl / cmake 编译验证。改动涉及 QGIS UI 类、QgsMapToolEmitPoint、QgsRubberBand
以及若干调试日志，下一次正常编译时重点看 `parammodeler_dock.cpp/h` 的新增成员和 include。

---

### v2.3.10 (2026-09-15) — 回归 target 重参数化：先改最病态的 4 类

按"重新训练也可以"的原则，先把回归标签从 UI 友好参数改成更数据友好的参数；UI 和 BuildMesh
仍保留原来的可编辑语义，`pointNetParamsToUiParams()` 负责把新标签映射回 UI。

#### 为什么用比例

比例参数通常比绝对参数更适合回归，原因不是"比例一定更准"，而是它解决了三件事：

1. **尺度解耦**：`topLength` 同时受建筑大小和屋顶收缩影响；`topLengthRatio` 只表达收缩形态。
2. **范围有界**：ratio 天然落在 0-1 附近，标准化后比多个大尺度绝对值更稳定。
3. **几何约束更容易满足**：`topLength = bottomLength * topLengthRatio`、`innerLength = outerLength * innerLengthRatio`，
   不容易生成"顶面比底面还大"或"内凹超出外包络"这种不合法组合。

#### 改动表

| 类 | 旧 target | 新 target |
|---|---|---|
| `HalfCylinderRoof` | `length width wallHeight radius` | `length width wallHeight`，`radius = width/2` 派生 |
| `TruncatedPyramidRoof` | `bottomLength bottomWidth topLength topWidth totalHeight wallRatio` | `bottomLength bottomWidth topLengthRatio topWidthRatio totalHeight wallRatio` |
| `LHouse` | `totalLength wingRatio totalWidth wingWidthRatio height` | `outerLength outerWidth cutoutLengthRatio cutoutWidthRatio height` |
| `IndentedCuboid` | `outerLength outerWidth outerHeight innerLength innerWidth innerHeight offsetX offsetY` | `outerLength outerWidth outerHeight innerLengthRatio innerWidthRatio innerHeight innerMinXRatio innerMinYRatio` |

#### 兼容策略

- 新导出的 metadata 使用新 key。
- 新训练脚本 target 列表使用新 key。
- 插件回填同时兼容旧 key 和新 key：旧 v4 模型仍可把旧输出映射到 UI；新模型输出比例 key 时也能正确映射。
- `FourStageRoundTower` 和 `TwoGableHouses` 暂不调整，避免一次改变太多变量。

#### 改动文件

| 文件 | 内容 |
|---|---|
| `parammodeler_dlutils.cpp` | metadata 导出新 target；DL 回填支持新旧两套 key |
| `scripts/train_pct_reg.sh` | PCT target 列表同步 |
| `scripts/train_reg_with_rot.sh` | 旧 rot 脚本 target 列表同步，虽然该路线仍不推荐 |
| `README.md` / `dl-pipeline-log.md` | 参数设计说明同步 |

#### 未验证

未跑 MSBuild / cl / cmake，也未重训。下一步需要重新生成 metadata / 数据集或至少确认
`sample_params.json` 里的新 key 被训练脚本正确读取，然后从这 4 类开始重训对比。

---

### v2.3.11 (2026-09-15) — PCT + 数据驱动参数校正：最小闭环

先不做 13 类，最小闭环先接 3 类；2026-09-21 已在同一框架上扩展第一批 v4-1 四类：

| 类 | 校正内容 | 目的 |
|---|---|---|
| `Cuboid` | 底部 footprint 修 `length/width`，Z range 修 `height` | 验证长宽高强几何参数是否比 PCT 更稳 |
| `Cylinder` | 稳健 XY 半径分位数修 `radius`，Z range 修 `height` | 验证半径/高度这类直接可见量 |
| `GabledRoof` | 底部 footprint 修 `length/width`，高度剖面估 `wallRatio` | 验证 `wallRatio` 这类弱几何参数是否可被点云剖面辅助 |
| `HalfCylinderRoof` | 底部 footprint 修 `length/width`，按 `height - width/2` 修 `wallHeight` | 半圆屋顶半径由宽度派生，不再单独回归 |
| `TruncatedPyramidRoof` | 底面 footprint 修底长/宽，顶部切片估顶长/宽，高度剖面估墙/屋顶分段 | 利用 v4-1 的比例 target，让可见截面约束弱参数 |
| `LHouse` | 外包络修 `outerLength/outerWidth/height`，底部占据区估缺口比例 | 外框强约束，缺口比例估不稳则保留 PCT |
| `IndentedCuboid` | 外框修 `outerLength/outerWidth/outerHeight`，内部点集估内凹尺寸/深度/偏移 | 内凹位置仍弱，只有候选稳定时才融合 |

#### 当前对应 A/B/C 实验里的哪一步

| 实验 | 状态 |
|---|---|
| A: PCT v4 原始回归 | 已有 baseline |
| B: PCT + 几何强修正 | ✅ 本版已接入插件 |
| C: PCT + 几何强修正 + 残差校正 | 未做，需要先导出 A/B 误差后训练传统残差模型 |

#### 实现口径

- 入口：`ParamModelerDock::applyDataDrivenParamCorrections()`。
- UI 开关：`Enable geometry correction`，默认关闭；主面板和分类/参数估计弹窗里同步显示，关闭时就是纯 PCT 回填。
- 调用点：两个回归入口都走，分别是估计弹窗流程和主面板 `onInverseParams()`。
- 时机：`pointNetParamsToUiParams()` 后、`PointNetRunner::applyToUI()` 前。
- 点云：读取当前 `m_inputDataPath`，如果看起来是 DL 归一化点云，则用 metadata `center/scale` 反归一化。
- 朝向：优先用 metadata `rz` 把点云逆旋回 canonical，再量 footprint；没有 rz 时按当前坐标直接量。
- 失败策略：点云不可读、bbox 无效、剖面/切片/缺口估不出来时跳过对应项，保留 PCT 输出。
- 日志：`[ParamCorrection] ...`，用于对比修正值和 PCT 原值。

#### 注意

这只是 B 档几何强修正，不是残差校正模型。它有意保守：优先改能从点云直接看见的强几何量；
`GabledRoof.wallRatio`、`TruncatedPyramidRoof` 顶面/墙屋顶分段、`LHouse` 缺口比例和 `IndentedCuboid` 内凹参数如果信号不足会保留 PCT 值。

---

### v2.3.12 (2026-09-16) — v4-1 四类模型验证 + 3D 拾取对齐技术检查

#### 1. v4-1 四类重参数化模型

已完成 v2.3.10 中 4 类新 target 的最小重训闭环：

| 类 | 目录 |
|---|---|
| `LHouse` | `E:/pointnet/pct_simple/logs/pct_reg_lhouse_v4-1_normals` |
| `TruncatedPyramidRoof` | `E:/pointnet/pct_simple/logs/pct_reg_truncatedpyramid_v4-1_normals` |
| `HalfCylinderRoof` | `E:/pointnet/pct_simple/logs/pct_reg_halfcylinder_v4-1_normals` |
| `IndentedCuboid` | `E:/pointnet/pct_simple/logs/pct_reg_indentedcuboid_v4-1_normals` |

训练日志：`E:/pointnet/pct_simple/logs/v4_1_reg_train.log`。完整指标已同步到第七章
《回归 v4-1_normals — 四类重参数化验证》。

结论简述：

- `HalfCylinderRoof`：明显可用，`radius=width/2` 派生是正确方向。
- `TruncatedPyramidRoof`：底面尺寸/高度/墙高比例可用，顶部比例仍一般。
- `LHouse`：外包络和高度很好，缺口比例仍弱。
- `IndentedCuboid`：外框和高度很好，内凹比例一般，内凹位置仍不适合纯 PCT 回归。

#### 2. 一步式 2D 锚点平移保持

手动平移功能最终仍保持一步式：

1. 按 `Pick target for model anchor`。
2. 2D 地图画布显示当前模型 source 红 X。
3. 用户点击一个 2D target。
4. 插件按 `target - source` 更新 `TX/TY`，不改 `TZ`、旋转和形状参数。

曾短暂试过“两步式 source → target”，但实际使用更绕，已改回一步式。

#### 3. 真 3D 拾取对齐检查结论

目标是后续做“在 QGIS 3D 视图里直接点点云目标”。本轮只检查可行性，未实现。

**能用的基础设施：**

- QGIS 3D 有原生工具接口：`Qgs3DMapTool`。
- `Qgs3DMapCanvas::setMapTool()` 会把 3D 视图鼠标事件转发给 map tool。
- QGIS 3D 有屏幕点转射线与场景 raycast：
  - `Qgs3DUtils::rayFromScreenPoint(...)`
  - `Qgs3DUtils::castRay(...)`
- 插件 `CMakeLists.txt` 已链接 `qgis_3d`，构建层面不需要大改。

**当前坑点：**

- 插件加载外部 txt 点云时，不是用原生 `QgsPointCloudLayer`，而是转成
  `QgsVectorLayer("PointZ?crs=EPSG:3857", ..., "memory")`，再用 `QgsPoint3DSymbol` 画球。
- QGIS 当前的 vector 3D raycast 只支持 `QgsTessellatedPolygonGeometry` 一类三角面，
  对 PointZ 点要素会跳过；因此直接 `Qgs3DUtils::castRay()` 点这个 memory 点云，大概率拿不到 hit。
- 原生 `QgsPointCloudLayer` 的 chunk entity 有 `rayIntersection()`，但这不是我们当前显示路径。

**推荐实现路线：**

第一版不强依赖 QGIS 的点云 raycast，而是自己做插件级点云拾取：

```text
激活 3D map tool
-> 鼠标点击 3D 视图
-> 用 Qgs3DUtils::rayFromScreenPoint 生成射线
-> 将当前显示点云缓存逐点投影到屏幕，或算点到射线距离
-> 找离鼠标最近且在阈值内的点云点
-> target = 该点真实 XYZ
-> source = 当前模型红 X
-> 只平移 TX/TY
```

因为当前 DL 点云通常只有 2048 点，逐点投影/最近点搜索成本很低；这比先把显示路径改成
`QgsPointCloudLayer` 更稳，也更贴合当前 txt 工作流。

第二版再考虑两点式 3D 拾取：第一下点模型 source，第二下点点云 target。

### 未发布工作区 (2026-09-16) — 第一版点云 3D 拾取对齐

在 v2.3.12 基础上实现 `Pick 3D target for model anchor`，尚未发布新版本。

- 从实际显示的 PointZ 图层读取 XYZ。使用当前相机 view/projection 矩阵和当前场景 origin 投影到屏幕，不重新读取归一化输入，不使用 aux。
- 鼠标附近 12 个逻辑像素内选点；同一像素距离档优先相机前方较近点，拒绝背后、视锥外、非有限坐标和空白点击。
- 激活时显示上部参考点红 X，悬停显示黄色候选框。按后续反馈，上部参考点改取原锚点正上方的实际网格顶点：长方体/L 型/凹槽体的外侧顶角、屋顶类檐口、圆柱顶面中心、圆顶/锥顶/塔顶点；再施加完整旋转和平移。TriPrismPyramid 不调整。原局部 `(0,0,0)` 生长锚点与旋转轴保持不变。
- 按本次要求，命中后同时更新 **TX/TY/TZ**，将源点移到真实目标 XYZ；这与上一节计划中只改 TX/TY 的范围不同。旋转和尺寸不变。
- 拾取时暂停相机导航；成功、右键、Esc、再次点按钮后退出并恢复原工具。切换模型、重载点云、清空场景、卸载插件时清理拾取状态；点云指针改为 QPointer，支持外部删除图层。
- `[ManualAlign3D]` 输出 source / target / translation 到 VS 和 QGIS 日志消息面板的 `ParamModeler` 页。
- 保留原有 bbox + 底部截面自动对齐和一步式 2D 点选平移。

**第一版范围与限制：** 当前插件创建的 PointZ 点云、局部 3D 场景、与点云相同的 CRS；使用实时模型所在的第一个已初始化 3D 画布。拾取的是采样点，不拟合缺失角点或圆柱中心；屏幕深度择近不是完整渲染深度遮挡测试，模型或其他图层遮挡点云时可开启线框模式或换视角后再拾取。建议先调整视角再点按钮。

**验证：** MSVC C++17 语法检查通过（`parammodeler_dock.cpp` / `parammodeler_pick3d.cpp`）；`tests/test_pick3d_math.cpp` 的 15 项测试通过，覆盖透视/正交、旋转、浮动原点、视锥裁剪、屏幕 Y、视口缩放、空白拒绝及重叠点深度选择。插件增量构建请求未获批准，未生成新 DLL，未做 QGIS 实机交互验证。

#### 后续反馈：红 X 不可见 + 底部缺点云

- 原红 X 由世界空间短线通过 QgsRubberBand3D 绘制。用户反馈不可见；当前尚未实机复现具体原因，改用屏幕空间三角形，在 QGIS 的置顶 rubber-band pass 中绘制白描边红 X 和黄框，取消对线几何着色器、世界空间线长和地形高度缩放的依赖。
- 红 X 固定屏幕大小；按实际 3D 坐标投影，参数、场景原点、窗口尺寸变化后刷新。标记不写深度，避免改变场景深度数据。
- 上角通过网格中位于本地锚点竖线上的最高实际顶点确定，不使用整体 bbox 最高 Z；例如人字屋顶选檐口，不把参考点悬在墙角上方的屋脊高度。
- 本轮 MSVC 语法检查通过；22 项投影/选点/上角测试通过；OpenGL 离屏测试在 400x300、800x600、1600x1200 下均检测到红 X、白色描边和黄色候选框，已查看输出图像。未执行完整插件构建或 QGIS 实机回归，需用户编译后试用。

#### 主面板整理

- 基元类型区只保留类型选择；估计入口、3D/2D 对齐与线框开关移到独立的点云与对齐区。
- 对齐按钮缩短为 `Align in 3D` / `Align in 2D`，3D 在前；恢复预测改名 `Reset prediction`，与随机参数一同放在模型参数区。
- 形状参数放在位姿参数之前；参数页按当前基元内容确定高度，避免简单模型继承复杂模型的大块空白。
- 几何校正只在估计对话框显示，状态改存为成员布尔值，默认关闭、会话内保留，原校正算法与启用条件不变。
- MSVC 语法检查通过；用原始 .ui 加对应动态布局制作的 Qt 离屏预览，在 360/640 宽度检查按钮完整显示和页面切换高度，并查看截图。该预览不替代 QGIS 实机验证；未执行完整插件构建。

#### 高度调整方向 (2026-09-17)

- 13 类的 16 个实际高度/深度参数行增加 24px 上下箭头；TriPrismPyramid 和无量纲比例不加开关。每行独立记住本次会话的模式，切换本身不修改参数。
- 普通高度默认 ↑（固定下端）；↓ 时用 `R * (0,0,oldHeight-newHeight)` 补偿整栋模型的平移。总高度锁最高面/屋脊，HalfCylinderRoof 墙高锁檐口及屋顶，塔楼分段锁该段上端及以上结构。高度引起的内部比例缩放仍保持原模型定义，锁屋脊不等于整个斜屋顶形状不变。
- IndentedCuboid 的 innerHeight 是从顶面向下的凹槽深度：默认 ↓ 固定上沿，与原行为一致；↑ 时反向补偿整栋平移以固定凹槽底面。这不是只移动局部凹槽的独立编辑。
- 人工补偿独立于 3D 拾取参考点和模型原点。推理回填/恢复预测与随机生成使用作用域保护；批量数据生成由已有更新标志保护。被跳过的更新仍刷新高度基线，避免下一次手动编辑跳变。
- 平移超出允许范围时同时撤回高度修改。旋转模型沿本地高度方向补偿 XYZ，精度受现有位姿输入框小数位限制。
- 修正滑块反向联动：spin 更新 slider 时阻断回传，并改用四舍五入，防止 0.01 高度补偿被 0.1 位姿滑块吞掉；形状输入框直接连接预览调度，保留键盘和精调刷新。
- MSVC 语法检查通过（dock / pointnet / randomizer）；`tests/test_heightcontrol.cpp` 的 11 项交互与几何测试通过，覆盖增高、缩短、滑块、步进、模式切换、批量回填基线、边界撤回、凹槽深度和倾斜补偿。未执行插件 DLL 完整构建或 QGIS 实机验证。

#### QGIS 核心实验的备份与回退 (2026-09-17)

- **原则：只改自己的插件。** 本次近距离缩放方案修改了宿主 QGIS 核心，属于实验性额外依赖，不能作为标准 QGIS 安装上直接可用的插件功能。以后优先插件内方案；必须改核心时，先单独说明影响、取得确认并提前备份。
- **实验内容**：用模型尺寸决定缩放下限，将实时模型包围盒纳入动态裁剪，取消插件固定 `near=0.001, far=1e9` 回调，增加聚焦模型按钮。不改变模型/点云坐标或对齐算法。部署需要同时编译并使用 `qgis_3d` 和 `plugin_parammodeler`。上一轮完成语法与相机相关测试，但未完整构建 DLL 或做 QGIS 实机验证。
- **核心范围**：QGIS 根目录下 `src/3d/qgscamerapose.h`、`qgscamerapose.cpp`、`qgscameracontroller.cpp`、`qgs3dmapscene.cpp`。这些文件不在插件 Git 仓库内，不能只靠插件 Git 回退。
- **配套插件范围**：`parammodeler_scene3d.cpp/.h`、`parammodeler_dock.cpp`。回退必须同时还原核心与这些配套修改，否则旧核心和新插件裁剪逻辑不匹配。恢复后返回原缩放限制和旧裁剪方案，移除本轮聚焦按钮，但保留之前的高度箭头、上部红 X、3D 拾取及界面整理。
- **备份位置**：插件目录 `archive/2026-09-17-before-qgis-close-zoom/`。`before/` 保存 7 个文件的修改前源码，`after/` 保存实验版快照，`manifest.json` 保存来源和 SHA-256 校验值。核心修改前源码由已记录补丁反向重建，并正向重放核验；这是事后重建备份，不是事前快照，也不声称保留未知的原始换行格式。scene3d 两文件使用已检查为仅含本轮修改的 HEAD 基线；dock 只反向移除本轮改动，保留之前未提交的功能。
- **校验/回退**：在插件目录执行 `python archive/patches/restore_close_zoom_backup.py` 只校验，不改源码。用户决定回退后，关闭 QGIS，在具备核心目录写权限的环境执行同一命令加 `--apply`，再重新编译并部署 `qgis_3d` 和 `plugin_parammodeler`。没有修改前 DLL 备份，源码恢复不等于运行中的二进制已回退。
- **防覆盖**：脚本先检查所有备份校验值和目标源码，发现后续修改时在写入前拒绝直接恢复，届时根据 before/after 差异手动合并撤回本次实验。禁止用整仓重置覆盖其他功能。恢复期间不得并发编辑；磁盘/权限错误可能导致部分完成，排查后可重新校验，已恢复文件会跳过。
- 实验专用 `parammodeler_camera_math.h` 和 `test_camera_math.cpp` 已移入备份目录的 `experimental-only/`，不再置于插件源码/活动测试目录。
- **当前状态（已回退）**：按用户明确要求，已恢复 4 个 QGIS 核心文件和 3 个配套插件文件；7 个文件与 before 备份 SHA-256 一致。撤销自适应缩放下限、动态裁剪接入和聚焦按钮，恢复修改前的缩放/裁剪方案。此前高度箭头、3D 拾取、上部红 X 和界面整理保留。没有执行整仓重置，没有替换 DLL，也没有启动完整编译。若用户曾自行编译过实验版，需要重新编译并部署恢复后的 `qgis_3d` 和插件，源码回退不会自动改变现有 DLL。

### 未发布工作区 (2026-10-02) — PTv3 远程推理与 v2 模型接入

- 点云分类与参数估计窗口的模型下拉框收敛为 `PTv3` / `PCT`，默认走 PTv3；旧 PointNet/PointNet++/PointNeXt 不再作为用户可选入口显示。
- 插件新增 PTv3 远程推理路径：通过 Qt Network 调用 `/classify` 和 `/regress`，把当前点云文本、metadata 中的 `bboxSize/scale` 等 aux 发送到 Ubuntu/GPU 机器。远程地址为空时仍保留本地脚本回退；本地 PTv3 缺 CUDA/spconv 时给出更明确的错误提示。
- 路径设置整理为：通用 Python、PTv3 Python、PointNet 根目录、数据集根目录、PCT 分类/回归设置、PTv3 分类/回归设置。移除 PointNeXt 路径暴露项。
- PTv3 远程服务地址拆成两套配置：实验室局域网地址与 Tailscale 地址，并增加“PTv3 服务选择”下拉框。实验室可选局域网 `192.168...`，宿舍可选 Tailscale `100.x...`；保存后下次推理按所选地址请求。
- 回归训练侧明确 Cuboid 等矩形外框类的长短边语义：Cuboid、PyramidRoof、TruncatedPyramidRoof、IndentedCuboid 使用稳定 `geom_footprint_long/short/total_height` 目标，再映射回插件原参数名，降低 length/width 交换造成的表面误差。
- HalfCylinderRoof 已从长短边稳定方案撤回，保持原语义：`length` 为半圆柱轴向长度，`width` 为半圆直径，`wallHeight` 为墙高；避免把屋顶轴线和直径方向互换。
- GabledRoof、AsymmetricGableHouse、TwoGableHouses、LHouse 暂不做简单 long/short 重映射：这些类的参数含屋脊方向、组合房体身份或切角方向语义，后续需要单独的方向规范化方案。
- 训练/服务约定：PTv3 服务需在 Ubuntu/GPU 环境中保持 `uvicorn ptv3_server:app --host 0.0.0.0 --port 8008` 运行；插件侧只切换访问地址，不改变服务监听方式。
- 验证：插件语法检查脚本通过；`git diff --check` 通过。远程服务已通过 `/health`、`/classify`、`/regress` 基本连通性测试。完整 QGIS 实机回归仍需在新 DLL 部署后测试。
