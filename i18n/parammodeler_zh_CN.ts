<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>ParamModeler</name>
    <message>
        <location filename="../parammodeler.cpp" line="65"/>
        <source>Open ParamModeler</source>
        <translation>打开参数化建模器</translation>
    </message>
    <message>
        <location filename="../parammodeler.cpp" line="72"/>
        <location filename="../parammodeler.cpp" line="79"/>
        <source>Parametric Modeler</source>
        <translation>参数化建模器</translation>
    </message>
</context>
<context>
    <name>ParamModelerDock</name>
    <message>
        <source>the local %1 side</source>
        <translation>模型局部 %1 侧</translation>
    </message>
    <message><source>FlatRoofHouse</source><translation>矩形平顶房屋</translation></message>
    <message><source>RoundFlatRoofHouse</source><translation>圆形平顶房屋</translation></message>
    <message><source>LShapedHouse</source><translation>L形平顶房屋</translation></message>
    <message><source>ConicalRoofHouse</source><translation>圆锥顶圆屋</translation></message>
    <message><source>GableRoofHouse</source><translation>双坡顶房屋</translation></message>
    <message><source>PyramidalRoofHouse</source><translation>四坡尖顶房屋</translation></message>
    <message><source>FlatTopHipRoofHouse</source><translation>平顶四坡房屋</translation></message>
    <message><source>BarrelRoofHouse</source><translation>筒拱顶房屋</translation></message>
    <message><source>DomeRoofHouse</source><translation>穹顶圆屋</translation></message>
    <message><source>RecessedRoofHouse</source><translation>内凹式平顶房屋</translation></message>
    <message><source>ShortRidgeHipRoofHouse</source><translation>短脊四坡顶房屋</translation></message>
    <message><source>CurvedRoofRoundHouse</source><translation>带檐曲面顶圆屋</translation></message>
    <message><source>AngledGableHouse</source><translation>转折式双坡顶房屋</translation></message>
    <message><source>Fit RMSE: %1
Surface fit: %2%
%3
Tolerance: %4 | N: %5
Scene units</source><translation>拟合残差 RMSE：%1
表面贴合：%2%
%3
容差：%4 | 样本：%5
单位：场景坐标单位</translation></message>
    <message><source>Initial → Current (scene units)
RMSE %1 → %2
Surface fit: %3% → %4%
%5
Tolerance: %6 | N: %7</source><translation>初始 → 当前（场景坐标单位）
拟合残差 RMSE：%1 → %2
表面贴合：%3% → %4%
%5
容差：%6 | 样本：%7</translation></message>
    <message><source>Current outside: %1% | inside: %2%</source><translation>当前外侧：%1% | 内侧：%2%</translation></message>
    <message><source>Outside: %1% | Inside: %2%</source><translation>外侧：%1% | 内侧：%2%</translation></message>
    <message><source>Inside/outside unavailable: open mesh</source><translation>内外比例不可用：模型未封闭</translation></message>
    <message><source>Fit statistics and tolerance...</source><translation>拟合统计与容差...</translation></message>
    <message><source>Fit statistics</source><translation>拟合统计</translation></message>
    <message><source>Align and Fine-tune</source><translation>对齐与微调</translation></message>
    <message><source>Pick point to align</source><translation>3D 点选对齐</translation></message>
    <message><source>Fine-tune</source><translation>微调</translation></message>
    <message><source>2D face fit</source><translation>二维微调</translation></message>
    <message><source>3D fine-tune</source><translation>三维微调</translation></message>
    <message><source>Auto fine-tune</source><translation>自动微调</translation></message>
    <message><source>Auto fine-tune (Simulated Annealing)...</source><translation>自动微调（模拟退火）...</translation></message>
    <message><source>Auto fine-tune (Simulated Annealing)</source><translation>自动微调（模拟退火）</translation></message>
    <message><source>Select one parameter of the current model and optimize it using Simulated Annealing while keeping other parameters fixed.</source><translation>选定当前模型的某个参数，固定其他参数不变，使用模拟退火算法自动搜索最优拟合值。</translation></message>
    <message><source>Load a model and its point cloud into the 3D view first.</source><translation>请先将模型及其点云加载到三维视图中。</translation></message>
    <message><source>Target parameter:</source><translation>微调参数：</translation></message>
    <message><source>Fixed end:</source><translation>固定端选择：</translation></message>
    <message><source>Alternate both ends (calibrate both ends &amp; size, Recommended)</source><translation>两端交替退火（同时校准两端与尺寸，推荐）</translation></message>
    <message><source>Auto-select single fixed end</source><translation>自动探测单侧固定端</translation></message>
    <message><source>Auto-select best fixed end (Recommended)</source><translation>自动探测最优固定端（推荐）</translation></message>
    <message><source>Keep lower/left/bottom end fixed</source><translation>保持下端 / 左端 / 底端不动</translation></message>
    <message><source>Keep upper/right/top end fixed</source><translation>保持上端 / 右端 / 顶端不动</translation></message>
    <message><source>Keep center fixed (symmetric resize)</source><translation>保持中心不动（双向对称伸缩）</translation></message>
    <message><source>Symmetric / local parameter (keep center or base fixed)</source><translation>对称 / 局部参数（保持中心或基准不变）</translation></message>
    <message><source>RMSE convergence curve (shown during annealing)</source><translation>RMSE 退火收敛曲线（点击“开始退火微调”后实时绘制）</translation></message>
    <message><source>Green: Best RMSE</source><translation>绿线：当前最优 RMSE</translation></message>
    <message><source>Orange: Trial RMSE</source><translation>橙线：退火试探 RMSE</translation></message>
    <message><source>Search range (±):</source><translation>搜索范围（±）：</translation></message>
    <message><source>Objective:</source><translation>优化目标：</translation></message>
    <message><source>Hybrid (minimize RMSE + maximize surface fit)</source><translation>综合最优（兼顾三维 RMSE 与表面贴合率）</translation></message>
    <message><source>Minimize 3D RMSE</source><translation>最小化三维残差（RMSE）</translation></message>
    <message><source>Maximize surface fit rate</source><translation>最大化表面贴合率</translation></message>
    <message><source>Iterations:</source><translation>退火迭代步数：</translation></message>
    <message><source>Initial temperature:</source><translation>初始温度：</translation></message>
    <message><source>Start annealing</source><translation>开始退火微调</translation></message>
    <message><source>Restore before tune</source><translation>恢复微调前</translation></message>
    <message><source>Close</source><translation>关闭</translation></message>
    <message><source>Current %1 = %2 | 3D RMSE: %3 | Surface fit: %4%</source><translation>当前 %1 = %2 | 三维 RMSE：%3 | 表面贴合率：%4%</translation></message>
    <message><source>[1/3 Fix first end] </source><translation>[1/3 固定首端退火] </translation></message>
    <message><source>[2/3 Switch fixed end] </source><translation>[2/3 反转固定端退火] </translation></message>
    <message><source>[3/3 Bidirectional polish] </source><translation>[3/3 双向精细抛光] </translation></message>
    <message><source>Annealing step %1/%2 (T = %3)</source><translation>正在退火迭代 %1/%2（温度 T = %3）</translation></message>
    <message><source>Simulated annealing finished (%1/%2 steps) — applied best value</source><translation>模拟退火完成（%1/%2 步）—— 已自动应用最优参数</translation></message>
    <message><source>Simulated annealing stopped at step %1/%2 — applied best value so far</source><translation>模拟退火已在第 %1/%2 步停止 —— 已应用当前最优参数</translation></message>
    <message><source>Restored to value before annealing</source><translation>已恢复至本次退火微调前的参数值</translation></message>
    <message><source>%1
Value: %2 → Best %3 (Current %4)
RMSE: %5 → Best %6 (Current %7)
Surface fit: %8% → Best %9% (Current %10%)</source><translation>%1
参数值：%2 → 最优 %3（当前试探 %4）
三维 RMSE：%5 → 最优 %6（当前 %7）
表面贴合率：%8% → 最优 %9%（当前 %10%）</translation></message>
    <message><source>Drag or scroll on 3D orange handles in the 3D view to adjust model dimensions. Press Ctrl+Z to undo or Esc to exit.</source><translation>在三维视图中拖动橙色控制点或在其上滚动鼠标滚轮来调整模型尺寸。按 Ctrl+Z 撤销，按 Esc 退出。</translation></message>
    <message><source>%1
Drag or scroll wheel to adjust. Orange moves, purple stays fixed. Ctrl+Z to undo.</source><translation>%1
拖动或滚动鼠标滚轮调整。橙色移动，紫色固定。按 Ctrl+Z 撤销。</translation></message>
    <message><source>Load a model into a valid 3D view first.</source><translation>请先将模型加载到有效的三维视图中。</translation></message>
    <message><source>Face:</source><translation>视图：</translation></message>
    <message><source>Top (X / Y)</source><translation>顶面（X / Y）</translation></message>
    <message><source>Length side (X / Z)</source><translation>长度侧面（X / Z）</translation></message>
    <message><source>Width side (Y / Z)</source><translation>宽度侧面（Y / Z）</translation></message>
    <message><source>Radius layer</source><translation>半径分层</translation></message>
    <message><source>Cylinder radius</source><translation>圆柱半径</translation></message>
    <message><source>Eave outer radius</source><translation>檐口外半径</translation></message>
    <message><source>Cone base radius</source><translation>顶锥底圈半径</translation></message>
    <message><source>%L1 (scene units)</source><translation>%L1（场景单位）</translation></message>
    <message><source>Drag or scroll on the orange handle to adjust this radius. The center stays fixed.</source><translation>拖橙色控制点或在其上滚动鼠标滚轮调整当前半径，圆心固定。</translation></message>
    <message><source>Too few points in this height layer (%1).</source><translation>本层点云不足（%1 个点）。</translation></message>
    <message><source>Slice range (± scene units):</source><translation>切片取点范围（± 场景单位）：</translation></message>
    <message><source>Fit face outline</source><translation>缩放至边框</translation></message>
    <message><source>Undo last resize</source><translation>撤销上一步</translation></message>
    <message><source>Drag an edge or corner to resize, or scroll over it for small steps. Scroll over empty space to zoom.</source><translation>拖边或角点调整尺寸，悬停滚轮小步微调，空白处滚轮缩放。</translation></message>
    <message><source>Drag an orange handle or scroll over it to adjust a dimension. Scroll over empty space to zoom.</source><translation>拖动橙色控制点或在其上滚动鼠标滚轮来调整尺寸，空白处滚轮缩放。</translation></message>
    <message><source>Orange moves. Purple stays fixed.</source><translation>橙色标记会移动，紫色标记保持固定。</translation></message>
    <message><source>Dimension limit reached.</source><translation>已到尺寸调整范围。</translation></message>
    <message><source>The fixed height limits this adjustment.</source><translation>已到固定高度允许的调整范围。</translation></message>
    <message><source>The adjacent radius limits this adjustment.</source><translation>相邻圆环的半径限制了这一调整。</translation></message>
    <message><source>The outer frame limits this adjustment.</source><translation>已到外框允许的调整范围。</translation></message>
    <message><source>The fixed recess limits this adjustment.</source><translation>固定的凹槽限制了外框移动。</translation></message>
    <message><source>The fixed roof platform limits this adjustment.</source><translation>固定的屋顶平台限制了外框移动。</translation></message>
    <message><source>The fixed notch limits this adjustment.</source><translation>固定的凹边限制了外框移动。</translation></message>
    <message><source>The fixed recess floor limits this adjustment.</source><translation>固定的槽底限制了高度调整。</translation></message>
    <message><source>The fixed eaves limit this adjustment.</source><translation>固定的檐口限制了高度调整。</translation></message>
    <message><source>Move this edge with the opposite edge fixed</source><translation>移动这条边，固定对边</translation></message>
    <message><source>Roof height with eaves fixed</source><translation>固定檐口，调整屋顶高度</translation></message>
    <message><source>Move lower eave edge with upper edge fixed</source><translation>固定檐口上沿，移动下沿</translation></message>
    <message><source>Move cone base with tower apex fixed</source><translation>固定塔尖，移动顶锥底圈</translation></message>
    <message><source>Move first end with second house fixed</source><translation>固定第二段，移动第一段外端</translation></message>
    <message><source>Cylinder height at fixed total height</source><translation>圆柱高度（总高固定）</translation></message>
    <message><source>Wall height at fixed total height</source><translation>墙体高度（总高固定）</translation></message>
    <message><source>Drag the orange handle to adjust the eaves at fixed total height. Drag the top edge to adjust roof height at fixed eaves.</source><translation>拖檐口橙点时总高固定。拖顶部边时檐口固定，只调整屋顶高度。</translation></message>
    <message><source>Drag a platform edge with its opposite edge fixed, or the center to move the platform. Hold Ctrl to pick the outer frame where edges overlap.</source><translation>拖平台边时固定对边，拖中心点可平移平台。内外边重合时，按住 Ctrl 可选外边。</translation></message>
    <message><source>Drag an endpoint to resize the ridge or the ridge line to move it sideways. Shift-drag the line to slide it lengthwise.</source><translation>拖端点调整屋脊长度，拖屋脊线可横移。按住 Shift 拖屋脊线可沿长向平移。</translation></message>
    <message><source>Drag or scroll on the orange ridge to move it sideways while both eaves stay fixed.</source><translation>拖橙色屋脊线或在其上滚轮可横移屋脊，两侧檐口保持固定。</translation></message>
    <message><source>Drag an orange edge to adjust the notch. Resizing the outer frame keeps both inner edges fixed.</source><translation>拖橙色边调整凹口。拖外框时两条内凹边留在原位。</translation></message>
    <message><source>Drag an inner edge to resize the recess or its center to move it. Hold Ctrl to pick the outer frame where edges overlap.</source><translation>拖内框边调整槽口尺寸，拖中心点可平移凹槽。内外边重合时，按住 Ctrl 可选外边。</translation></message>
    <message><source>Drag the recess floor to change depth, or the top edge to adjust the rim with the floor fixed.</source><translation>拖槽底点可调深度。拖顶部边可升降槽口，槽底保持固定。</translation></message>
    <message><source>Resize exceeds the model translation range.</source><translation>此次调整超出模型的平移范围。</translation></message>
    <message><source>Load a supported model and its point cloud to fine-tune in 2D.</source><translation>请加载支持二维微调的模型及其点云。</translation></message>
    <message><source>Green within 3D fit tolerance, red outside. Face slice: %1 points.</source><translation>绿→黄（三维贴合容差内），橙→红（超出容差）。当前面共 %1 个点。</translation></message>
    <message><source>Viewing side: %1.</source><translation>当前侧面：%1。</translation></message>
    <message><source>Local fit (initial → current, %1 fixed points)
RMSE %2 → %3 | Within tolerance %4% → %5%</source><translation>当前视图贴合（初始 → 当前，固定样本 %1 点）
RMSE %2 → %3 | 贴合率 %4% → %5%</translation></message>
    <message><source>Distance tolerance (scene units):</source><translation>距离容差（场景坐标单位）：</translation></message>
    <message><source>Point colors: green within tolerance, red outside tolerance</source><translation>点云颜色：绿→黄（容差内），橙→红（超出容差）</translation></message>
    <message><source>Load a model and point cloud to evaluate.</source><translation>加载模型和点云后显示统计。</translation></message>
    <message><source>Surface fit: points within the distance tolerance. Outside/inside: points farther from the actual model surface. The same tolerance is used while adjusting the model. Percentages use a fixed point sample and are not parameter accuracy.</source><translation>表面贴合：距模型实际表面不超过容差的点。外侧/内侧：超出容差且位于模型实体外/内的点。微调过程中容差保持固定。百分比基于固定点样本，不表示参数预测准确率。</translation></message>
    <message><source>Initial values use the model before fine tuning and remain fixed while editing. Changing tolerance recalculates both initial and current values with the same point sample. Loading a point cloud or a model, changing primitive type, or applying a new prediction starts a new comparison. Surface fit: points within the distance tolerance. Outside/inside describe the current model. These percentages are not parameter accuracy.</source><translation>初始值取自微调前的模型，编辑时保持该模型和位置不变作为基准。修改容差会用同一批点重新计算初始值和当前值。加载点云或模型、切换基元或应用新的预测后重新开始比较。表面贴合：距模型表面不超过容差的点。外侧/内侧描述当前模型。以上百分比不表示参数预测准确率。</translation></message>
    <message><source>
Current P95: %1
Current surface fit points: %2
Current outside points: %3
Current inside points: %4</source><translation>
当前 P95：%1
当前贴合点数：%2
当前外侧点数：%3
当前内侧点数：%4</translation></message>
    <message><source>
P95: %1
Surface fit points: %2
Outside points: %3
Inside points: %4</source><translation>
P95：%1
贴合点数：%2
外侧点数：%3
内侧点数：%4</translation></message>
    <message><source>N/A</source><translation>不适用</translation></message>
    <message><source>Result: %1
Confidence: %2%</source><translation>识别类别：%1
置信度：%2%</translation></message>
    <message><source>Classification model: %1
Regression model: %2
Direction preprocessing: %3</source><translation>分类模型：%1
参数回归模型：%2
方向处理：%3</translation></message>
    <message><source>Pending parameter fitting</source><translation>待参数拟合</translation></message>
    <message><source>Parameter fitting</source><translation>参数拟合</translation></message>
    <message><source>Not returned</source><translation>未返回</translation></message>
    <message><source>Last result: %1</source><translation>最近识别结果：%1</translation></message>
    <message><source>The service did not report the actual model path. Update ptv3_server.py and restart the service to confirm its version.</source><translation>服务未返回实际权重路径。请更新 ptv3_server.py 并重启服务后确认版本。</translation></message>
    <message><source>Classification checkpoint: %1
Regression checkpoint: %2
Direction preprocessing concerns the regression input; it does not confirm position alignment or parameter accuracy.</source><translation>分类权重：%1
回归权重：%2
方向处理描述回归输入的规范化状态，不代表位置已经对齐或参数预测准确。</translation></message>
    <message><source>Eave</source><translation>檐口</translation></message>
    <message><source>Eave outer radius:</source><translation>檐口外半径：</translation></message>
    <message><source>Eave thickness:</source><translation>檐口厚度：</translation></message>
    <message>
        <location filename="../parammodeler_dock.ui" line="14"/>
        <location filename="../parammodeler_dock.cpp" line="477"/>
        <source>Parametric Modeler</source>
        <translation>参数化建模器</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="46"/>
        <source>Export</source>
        <translation>导出</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="50"/>
        <source>Model mesh</source>
        <translation>模型网格</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="57"/>
        <source>Model-sampled point cloud</source>
        <translation>模型采样点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="70"/>
        <source>Scene</source>
        <translation>场景</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="79"/>
        <source>Dataset</source>
        <translation>数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="88"/>
        <source>Current evaluation CSV...</source>
        <translation>当前评估 CSV...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="93"/>
        <source>OBJ...</source>
        <translation>OBJ...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="98"/>
        <source>Model parameters JSON...</source>
        <translation>模型参数 JSON...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="103"/>
        <source>PLY...</source>
        <translation>PLY...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="108"/>
        <source>Training TXT...</source>
        <translation>训练 TXT...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="113"/>
        <source>Convert input point cloud to training TXT...</source>
        <translation>将输入点云转换为训练 TXT...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="118"/>
        <source>Generate all primitive datasets...</source>
        <translation>生成全部基元数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="123"/>
        <source>Generate current primitive dataset...</source>
        <translation>生成当前基元数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="128"/>
        <source>STL...</source>
        <translation>STL...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="133"/>
        <source>Load current model to 3D</source>
        <translation>加载当前模型到 3D</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="138"/>
        <source>Load external point cloud...</source>
        <translation>加载外部点云...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="143"/>
        <source>Clear plugin models and point clouds</source>
        <translation>清除插件模型与点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="169"/>
        <source>Primitive Type</source>
        <translation>基元类型</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="175"/>
        <source>Primitive:</source>
        <translation>基元：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="576"/>
        <source>Cylinder</source>
        <translation>圆柱</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="256"/>
        <source>Random Parameters</source>
        <translation>随机参数</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="304"/>
        <location filename="../parammodeler_dock.cpp" line="1049"/>
        <source>Point Cloud Tools</source>
        <translation>点云工具</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="363"/>
        <source>...</source>
        <translation>...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="392"/>
        <source>Pose Transform</source>
        <translation>位姿变换</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="406"/>
        <source>Translate X:</source>
        <translation>X 平移：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="446"/>
        <source>Translate Y:</source>
        <translation>Y 平移：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="486"/>
        <source>Translate Z:</source>
        <translation>Z 平移：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="528"/>
        <source>Rotate X:</source>
        <translation>X 旋转：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="571"/>
        <source>Rotate Y:</source>
        <translation>Y 旋转：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="614"/>
        <source>Rotate Z:</source>
        <translation>Z 旋转：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="661"/>
        <source>Model Parameters</source>
        <translation>模型参数</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="692"/>
        <location filename="../parammodeler_dock.ui" line="1024"/>
        <location filename="../parammodeler_dock.ui" line="1128"/>
        <location filename="../parammodeler_dock.ui" line="1386"/>
        <location filename="../parammodeler_dock.ui" line="1810"/>
        <location filename="../parammodeler_dock.ui" line="2167"/>
        <location filename="../parammodeler_dock.cpp" line="712"/>
        <location filename="../parammodeler_dock.cpp" line="726"/>
        <location filename="../parammodeler_dock.cpp" line="730"/>
        <location filename="../parammodeler_dock.cpp" line="740"/>
        <location filename="../parammodeler_dock.cpp" line="756"/>
        <location filename="../parammodeler_dock.cpp" line="769"/>
        <source>Width:</source>
        <translation>宽度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="713"/>
        <location filename="../parammodeler_dock.ui" line="773"/>
        <location filename="../parammodeler_dock.ui" line="907"/>
        <location filename="../parammodeler_dock.cpp" line="713"/>
        <location filename="../parammodeler_dock.cpp" line="716"/>
        <location filename="../parammodeler_dock.cpp" line="721"/>
        <source>Height:</source>
        <translation>高度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="734"/>
        <location filename="../parammodeler_dock.ui" line="999"/>
        <location filename="../parammodeler_dock.ui" line="1103"/>
        <location filename="../parammodeler_dock.ui" line="1361"/>
        <location filename="../parammodeler_dock.ui" line="1785"/>
        <location filename="../parammodeler_dock.cpp" line="714"/>
        <location filename="../parammodeler_dock.cpp" line="725"/>
        <location filename="../parammodeler_dock.cpp" line="729"/>
        <location filename="../parammodeler_dock.cpp" line="739"/>
        <location filename="../parammodeler_dock.cpp" line="755"/>
        <source>Length:</source>
        <translation>长度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="745"/>
        <location filename="../parammodeler_dock.ui" line="932"/>
        <location filename="../parammodeler_dock.ui" line="1465"/>
        <location filename="../parammodeler_dock.cpp" line="715"/>
        <location filename="../parammodeler_dock.cpp" line="722"/>
        <location filename="../parammodeler_dock.cpp" line="743"/>
        <source>Radius:</source>
        <translation>半径：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="805"/>
        <location filename="../parammodeler_dock.cpp" line="717"/>
        <source>Total length:</source>
        <translation>总长度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="830"/>
        <location filename="../parammodeler_dock.cpp" line="718"/>
        <source>Total width:</source>
        <translation>总宽度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="851"/>
        <location filename="../parammodeler_dock.cpp" line="719"/>
        <source>Wing length ratio:</source>
        <translation>翼部长比：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="879"/>
        <location filename="../parammodeler_dock.cpp" line="720"/>
        <source>Wing width ratio:</source>
        <translation>翼部宽比：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="953"/>
        <location filename="../parammodeler_dock.ui" line="1049"/>
        <location filename="../parammodeler_dock.ui" line="1153"/>
        <location filename="../parammodeler_dock.ui" line="1307"/>
        <location filename="../parammodeler_dock.ui" line="1490"/>
        <location filename="../parammodeler_dock.ui" line="1835"/>
        <location filename="../parammodeler_dock.ui" line="2192"/>
        <location filename="../parammodeler_dock.ui" line="2382"/>
        <location filename="../parammodeler_dock.cpp" line="652"/>
        <location filename="../parammodeler_dock.cpp" line="723"/>
        <location filename="../parammodeler_dock.cpp" line="727"/>
        <location filename="../parammodeler_dock.cpp" line="731"/>
        <location filename="../parammodeler_dock.cpp" line="737"/>
        <location filename="../parammodeler_dock.cpp" line="744"/>
        <location filename="../parammodeler_dock.cpp" line="757"/>
        <location filename="../parammodeler_dock.cpp" line="770"/>
        <location filename="../parammodeler_dock.cpp" line="777"/>
        <source>Total height:</source>
        <translation>总高度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="974"/>
        <location filename="../parammodeler_dock.ui" line="1515"/>
        <location filename="../parammodeler_dock.cpp" line="724"/>
        <location filename="../parammodeler_dock.cpp" line="745"/>
        <source>Cylinder ratio:</source>
        <translation>圆柱高度比例：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1074"/>
        <location filename="../parammodeler_dock.ui" line="1178"/>
        <location filename="../parammodeler_dock.ui" line="1332"/>
        <location filename="../parammodeler_dock.ui" line="1860"/>
        <location filename="../parammodeler_dock.ui" line="2217"/>
        <location filename="../parammodeler_dock.cpp" line="653"/>
        <location filename="../parammodeler_dock.cpp" line="728"/>
        <location filename="../parammodeler_dock.cpp" line="732"/>
        <location filename="../parammodeler_dock.cpp" line="738"/>
        <location filename="../parammodeler_dock.cpp" line="758"/>
        <location filename="../parammodeler_dock.cpp" line="771"/>
        <source>Wall ratio:</source>
        <translation>墙高比例：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1207"/>
        <location filename="../parammodeler_dock.cpp" line="733"/>
        <source>Bottom length:</source>
        <translation>底部长：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1232"/>
        <location filename="../parammodeler_dock.cpp" line="734"/>
        <source>Bottom width:</source>
        <translation>底部宽：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1257"/>
        <location filename="../parammodeler_dock.cpp" line="735"/>
        <source>Top length:</source>
        <translation>顶部长：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1282"/>
        <location filename="../parammodeler_dock.cpp" line="736"/>
        <source>Top width:</source>
        <translation>顶部宽：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1411"/>
        <location filename="../parammodeler_dock.cpp" line="741"/>
        <source>Wall height:</source>
        <translation>墙体高度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1436"/>
        <location filename="../parammodeler_dock.cpp" line="742"/>
        <source>Roof radius:</source>
        <translation>屋顶半径：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1540"/>
        <location filename="../parammodeler_dock.cpp" line="746"/>
        <source>Bulge:</source>
        <translation>鼓出系数：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1575"/>
        <location filename="../parammodeler_dock.cpp" line="747"/>
        <source>Outer length:</source>
        <translation>外部长：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1600"/>
        <location filename="../parammodeler_dock.cpp" line="748"/>
        <source>Outer width:</source>
        <translation>外部宽：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1625"/>
        <location filename="../parammodeler_dock.cpp" line="749"/>
        <source>Outer height:</source>
        <translation>外部高：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1650"/>
        <location filename="../parammodeler_dock.cpp" line="750"/>
        <source>Inner length:</source>
        <translation>内部长：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1675"/>
        <location filename="../parammodeler_dock.cpp" line="751"/>
        <source>Inner width:</source>
        <translation>内部宽：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1700"/>
        <location filename="../parammodeler_dock.cpp" line="752"/>
        <source>Inner height:</source>
        <translation>内部高：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1725"/>
        <location filename="../parammodeler_dock.cpp" line="753"/>
        <source>Offset X ratio:</source>
        <translation>X 偏移比例：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1753"/>
        <location filename="../parammodeler_dock.cpp" line="754"/>
        <source>Offset Y ratio:</source>
        <translation>Y 偏移比例：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1885"/>
        <location filename="../parammodeler_dock.cpp" line="759"/>
        <source>Ridge length:</source>
        <translation>屋脊长度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1913"/>
        <location filename="../parammodeler_dock.ui" line="2282"/>
        <location filename="../parammodeler_dock.cpp" line="760"/>
        <location filename="../parammodeler_dock.cpp" line="773"/>
        <source>Ridge ratio:</source>
        <translation>屋脊比例：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="1957"/>
        <location filename="../parammodeler_dock.cpp" line="761"/>
        <source>Base radius:</source>
        <translation>底座半径：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2028"/>
        <source>Clear cylinder height:</source>
        <translation>圆柱净高：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2007"/>
        <location filename="../parammodeler_dock.cpp" line="763"/>
        <source>Middle height:</source>
        <translation>中段高度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2032"/>
        <location filename="../parammodeler_dock.cpp" line="764"/>
        <source>Middle top radius:</source>
        <translation>中段顶部半径：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2057"/>
        <location filename="../parammodeler_dock.cpp" line="765"/>
        <source>Middle rise (m):</source>
        <translation>中段隆起高度（米）：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2088"/>
        <location filename="../parammodeler_dock.cpp" line="766"/>
        <source>Cone height:</source>
        <translation>圆锥高度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2117"/>
        <location filename="../parammodeler_dock.cpp" line="767"/>
        <source>House 1 length:</source>
        <translation>房屋 1 长度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2142"/>
        <location filename="../parammodeler_dock.cpp" line="768"/>
        <source>House 2 length:</source>
        <translation>房屋 2 长度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2242"/>
        <location filename="../parammodeler_dock.cpp" line="772"/>
        <source>Angle:</source>
        <translation>角度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2473"/>
        <source>QPushButton { text-align: left; font-weight: bold; padding: 4px; border-bottom: 1px solid #aaa; }</source>
        <translation>QPushButton { text-align: left; font-weight: bold; padding: 4px; border-bottom: 1px solid #aaa; }</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="315"/>
        <location filename="../parammodeler_dock.ui" line="2409"/>
        <location filename="../parammodeler_dock.cpp" line="898"/>
        <location filename="../parammodeler_dock_estimation.cpp"/>
        <source>Model classification and parameter fitting</source>
        <translation>模型分类与参数拟合</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2516"/>
        <location filename="../parammodeler_dock.cpp" line="1592"/>
        <location filename="../parammodeler_dock.cpp" line="1764"/>
        <location filename="../parammodeler_dock.cpp" line="3538"/>
        <source>Load point cloud</source>
        <translation>加载点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2523"/>
        <source>color: #666; font-size: 11px;</source>
        <translation>color: #666; font-size: 11px;</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2526"/>
        <location filename="../parammodeler_dock.cpp" line="1726"/>
        <source>No point cloud loaded</source>
        <translation>尚未加载点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2536"/>
        <source>font-weight: bold;</source>
        <translation>font-weight: bold;</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2539"/>
        <location filename="../parammodeler_dock.cpp" line="1644"/>
        <location filename="../parammodeler_dock.cpp" line="1722"/>
        <location filename="../parammodeler_dock.cpp" line="1757"/>
        <location filename="../parammodeler_dock.cpp" line="1801"/>
        <location filename="../parammodeler_dock.cpp" line="1807"/>
        <location filename="../parammodeler_dock.cpp" line="1815"/>
        <location filename="../parammodeler_dock.cpp" line="3553"/>
        <source>Result: -</source>
        <translation>结果：-</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2570"/>
        <location filename="../parammodeler_dock.cpp" line="1047"/>
        <location filename="../parammodeler_dock.cpp" line="1653"/>
        <source>Classify model</source>
        <translation>模型分类</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2580"/>
        <location filename="../parammodeler_dock.cpp" line="1048"/>
        <location filename="../parammodeler_dock.cpp" line="1654"/>
        <source>Fit parameters</source>
        <translation>拟合参数</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2605"/>
        <location filename="../parammodeler_dock.cpp" line="1669"/>
        <source>Parameter</source>
        <translation>参数</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2610"/>
        <location filename="../parammodeler_dock.cpp" line="1669"/>
        <source>Value</source>
        <translation>数值</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2638"/>
        <source>Automatically sync model updates to QGIS 3D scene</source>
        <translation>模型修改后自动同步到 QGIS 3D 场景</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="2641"/>
        <source>Auto sync to 3D</source>
        <translation>自动同步到 3D</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="561"/>
        <location filename="../parammodeler_dock.cpp" line="568"/>
        <source>Roof / Height</source>
        <translation>屋顶 / 高度</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="562"/>
        <location filename="../parammodeler_dock.cpp" line="569"/>
        <location filename="../parammodeler_dock.cpp" line="601"/>
        <location filename="../parammodeler_dock.cpp" line="617"/>
        <source>Body</source>
        <translation>主体</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="575"/>
        <source>Dome</source>
        <translation>穹顶</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="591"/>
        <source>Height</source>
        <translation>高度</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="592"/>
        <location filename="../parammodeler_dock.cpp" line="607"/>
        <source>Top</source>
        <translation>顶部</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="593"/>
        <source>Bottom</source>
        <translation>底部</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="599"/>
        <source>Ridge</source>
        <translation>屋脊</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="600"/>
        <location filename="../parammodeler_dock.cpp" line="616"/>
        <source>Roof</source>
        <translation>屋顶</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="608"/>
        <source>Middle</source>
        <translation>中段</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="609"/>
        <source>Base</source>
        <translation>底座</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="615"/>
        <source>Orientation</source>
        <translation>朝向</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="623"/>
        <source>Offset</source>
        <translation>偏移</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="624"/>
        <source>Inner</source>
        <translation>内部</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="625"/>
        <source>Outer</source>
        <translation>外部</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="793"/>
        <source>recess floor</source>
        <translation>凹槽底面</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="793"/>
        <source>lower end</source>
        <translation>下端</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="810"/>
        <location filename="../parammodeler_dock.cpp" line="811"/>
        <location filename="../parammodeler_dock.cpp" line="812"/>
        <source>top face</source>
        <translation>顶面</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="813"/>
        <location filename="../parammodeler_dock.cpp" line="824"/>
        <source>cone apex</source>
        <translation>圆锥顶点</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="814"/>
        <location filename="../parammodeler_dock.cpp" line="820"/>
        <source>roof ridge</source>
        <translation>屋脊</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="815"/>
        <source>roof apex</source>
        <translation>屋顶顶点</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="816"/>
        <source>roof top face</source>
        <translation>屋顶顶面</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="817"/>
        <source>eaves and roof</source>
        <translation>屋檐及屋顶</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="818"/>
        <source>outer top face</source>
        <translation>外部顶面</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="819"/>
        <source>recess rim</source>
        <translation>凹槽上沿</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="821"/>
        <source>dome apex</source>
        <translation>穹顶顶点</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="823"/>
        <source>middle section top</source>
        <translation>中段顶面</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="825"/>
        <source>roof ridges</source>
        <translation>屋脊</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="380"/>
        <location filename="../parammodeler_dock.cpp" line="1053"/>
        <source>Wireframe</source>
        <translation>线框</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1055"/>
        <source>Show only model edges so the point cloud is fully visible during fine-tuning.</source>
        <translation>仅显示模型边线，便于微调时观察点云。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1063"/>
        <source>Reset prediction</source>
        <translation>恢复预测值</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1065"/>
        <source>Restore all shape parameters to the last deep-learning inference result.</source>
        <translation>将形状参数恢复为上次深度学习估计后的结果。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1070"/>
        <source>Randomize</source>
        <translation>随机生成</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1081"/>
        <source>Position and Rotation</source>
        <translation>位置与旋转</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="344"/>
        <location filename="../parammodeler_dock.cpp" line="1105"/>
        <location filename="../parammodeler_dock.cpp" line="1171"/>
        <location filename="../parammodeler_dock.cpp" line="1284"/>
        <source>Align in 3D</source>
        <translation>3D 对齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1138"/>
        <source>Fit corner from three faces...</source>
        <translation>三面拟合角点...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1154"/>
        <source>Move the upper-corner red X (top center for round models) to a 3D cloud point. Right-click or Esc cancels.</source>
        <translation>将上部角点红叉（圆形模型为顶部中心）移至 3D 点云目标点。右键或 Esc 取消。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1189"/>
        <location filename="../parammodeler_dock.cpp" line="1203"/>
        <location filename="../parammodeler_dock.cpp" line="1209"/>
        <location filename="../parammodeler_dock.cpp" line="1221"/>
        <location filename="../parammodeler_dock.cpp" line="1265"/>
        <source>3D align</source>
        <translation>3D 对齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1189"/>
        <source>Load a point cloud into the 3D view first.</source>
        <translation>请先在 3D 视图中加载点云。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1209"/>
        <source>3D picking requires a local scene using the point cloud's CRS.</source>
        <translation>3D 拾取需要使用点云坐标参考系的局部场景。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1265"/>
        <source>Target exceeds the model translation range.</source>
        <translation>目标超出模型的平移范围。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1288"/>
        <source>Cancel 3D</source>
        <translation>取消 3D 对齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1304"/>
        <location filename="../parammodeler_dock.cpp" line="2297"/>
        <source>Current model has no geometry data.</source>
        <translation>当前模型没有几何数据。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1587"/>
        <source>1. Input point cloud</source>
        <translation>1. 输入点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1594"/>
        <source>2. Model classification and parameter fitting</source>
        <translation>2. 模型分类与参数拟合</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1597"/>
        <source>Model:</source>
        <translation>模型：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1607"/>
        <source>⚙</source>
        <translation>⚙</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1609"/>
        <source>PointNet path settings</source>
        <translation>PointNet 路径设置</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1618"/>
        <source>Enable geometry correction</source>
        <translation>启用几何校正</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1627"/>
        <source>Geometry correction strength:</source>
        <translation>几何校正强度：</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1630"/>
        <source>%</source>
        <translation>%</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1633"/>
        <source>0% keeps the PCT prediction; 100% uses the measured point-cloud geometry. Intermediate values blend both.</source>
        <translation>0% 保持 PCT 预测值；100% 使用点云几何测量值；中间值会融合两者。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1655"/>
        <source>Complete all</source>
        <translation>一键完成</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock_estimation.cpp"/>
        <source>Fit and align</source>
        <translation>拟合并对齐</translation>
    </message>
    <message><source>Stop</source><translation>终止</translation></message>
    <message><source>Stopping...</source><translation>正在终止…</translation></message>
    <message><source>Stopped. Completed steps are kept. You can retry or return to fine tuning.</source><translation>已终止。已完成的步骤予以保留，可重新执行或返回微调。</translation></message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1657"/>
        <source>Return to fine tuning</source>
        <translation>返回微调</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1736"/>
        <source>Selected: %1
Failed to read point cloud or point count is 0.</source>
        <translation>已选择：%1
无法读取点云或点数为 0。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1743"/>
        <source>Loaded: %1
Points: %2
X: [%3, %4]
Y: [%5, %6]
Z: [%7, %8]</source>
        <translation>已加载：%1
点数：%2
X：[%3, %4]
Y：[%5, %6]
Z：[%7, %8]</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1765"/>
        <location filename="../parammodeler_dock.cpp" line="3539"/>
        <source>Point cloud files (*.ply *.las *.laz *.xyz *.txt)</source>
        <translation>点云文件 (*.ply *.las *.laz *.xyz *.txt)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1793"/>
        <location filename="../parammodeler_dock.cpp" line="3568"/>
        <source>Classifying...</source>
        <translation>正在分类...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1800"/>
        <location filename="../parammodeler_dock.cpp" line="1806"/>
        <location filename="../parammodeler_dock.cpp" line="1814"/>
        <location filename="../parammodeler_dock.cpp" line="3582"/>
        <location filename="../parammodeler_dock.cpp" line="3587"/>
        <source>Classification failed</source>
        <translation>分类失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1806"/>
        <location filename="../parammodeler_dock.cpp" line="3587"/>
        <source>No prediction returned.</source>
        <translation>未返回预测结果。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock_estimation.cpp"/>
        <source>Classification candidates</source>
        <translation>分类候选</translation>
    </message>
    <message>
        <source>Using the first candidate in %1 s. Click a candidate to continue now.</source>
        <translation>还有 %1 秒自动选用第一名。点击任一候选可立即继续。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1814"/>
        <source>Unsupported primitive: %1</source>
        <translation>不支持的基元类型：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1819"/>
        <source>Result: %1
Confidence: %2%
Switched to corresponding primitive. You can estimate parameters and return to fine tuning.</source>
        <translation>结果：%1
置信度：%2%
已切换到对应基元，可继续估计参数并返回微调。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1834"/>
        <source>Fitting parameters...</source>
        <translation>正在拟合参数…</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1842"/>
        <location filename="../parammodeler_dock.cpp" line="1843"/>
        <location filename="../parammodeler_dock.cpp" line="1852"/>
        <location filename="../parammodeler_dock.cpp" line="1853"/>
        <location filename="../parammodeler_dock.cpp" line="3625"/>
        <source>Parameter fitting failed</source>
        <translation>参数拟合失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1853"/>
        <source>No parameters returned.</source>
        <translation>未返回参数。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1882"/>
        <source>
Parameters applied to main panel.</source>
        <translation>
参数已应用到主面板。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1887"/>
        <source>Loading and aligning...</source>
        <translation>正在加载并对齐...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1896"/>
        <source>Could not load the model into QGIS 3D.</source>
        <translation>无法将模型加载到 QGIS 3D。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1909"/>
        <source>Alignment unavailable</source>
        <translation>无法自动对齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1909"/>
        <source>No point-cloud alignment reference is available. Use manual alignment.</source>
        <translation>没有可用的点云对齐参考，请使用手动对齐。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1923"/>
        <source>Loading or alignment failed. You can retry or return to fine tuning.</source>
        <translation>加载或对齐失败，可重试或返回微调。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1938"/>
        <source>Load to QGIS 3D</source>
        <translation>加载到 QGIS 3D</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1939"/>
        <source>Load the input point cloud and the estimated model into the QGIS 3D scene now?</source>
        <translation>现在将输入点云和估计模型加载到 QGIS 3D 场景吗？</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1901"/>
        <source>Point cloud load failed</source>
        <translation>点云加载失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="859"/>
        <source>Help</source>
        <translation>帮助</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="860"/>
        <source>Plugin usage...</source>
        <translation>插件使用说明...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="865"/>
        <source>Plugin usage</source>
        <translation>插件使用说明</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="866"/>
        <source>Basic workflow:
1. Load an input point cloud.
2. Open Model classification and parameter fitting (PTv3) and classify the point cloud. Choose a building type from the candidates.
3. Use Fit and align to load the model and point cloud into 3D and apply automatic alignment.
4. Refine placement with Align in 3D (point picking, anchor selection, or Fit corner from three faces...) if needed.
5. Fine-tune dimensions and pose in the main panel or via 2D face fit, 3D fine-tune, and Auto fine-tune.
6. Export model files or Current evaluation CSV... from the Export menu.

Fine-tuning tools:
- Main panel: Adjust sliders/spinboxes; arrows on dimension rows select the fixed end. RecessedRoofHouse aligns the inner top-left corner independently and keeps it fixed during inner length/width edits (recess depth defaults to keeping its top rim fixed). Reset prediction restores the last DL result.
- 2D face fit: View top and two orthogonal side slices, drag edges/handles, scroll to nudge, and undo step by step.
- 3D fine-tune: Drag or hover-scroll orange 3D handles directly in the 3D view (the opposite purple anchor edge stays fixed); press Ctrl+Z to undo or Esc to exit.
- Auto fine-tune (Simulated Annealing): Optimize one selected parameter with automatic fixed-end selection and a live RMSE convergence curve.

Menu overview:
- Scene: Load current model/point cloud, toggle Wireframe, open Fit statistics and tolerance..., or clear plugin layers.
- Align and Fine-tune: Align in 3D submenu (Pick point to align, Fit corner from three faces..., Anchor point; also on right-click of the Align in 3D button) and Fine-tune submenu (2D face fit, 3D fine-tune, Auto fine-tune).
- Export / Dataset / Help: Export meshes (OBJ/STL), sampled point clouds (PLY/TXT), JSON or evaluation CSV, manage training datasets, and open this guide.

Notes:
- During fine-tuning, point-cloud colors use an 8-level gradient (green -&gt; yellow -&gt; orange -&gt; red) based on distance relative to tolerance.
- Three-face fitting moves the model only; it does not resize or rotate it.
- CurvedRoofRoundHouse estimates its horizontal center from full extent, and middle rise is measured in metres above the straight slope at the radial midpoint (up to 1/4 of middle height).</source>
        <translation>基本流程：
1. 加载输入点云。
2. 打开“模型分类与参数拟合”（PTv3），对点云分类并从候选中选择建筑类型。
3. 点击“拟合并对齐”，将模型和点云加载到 3D 场景并自动对齐。
4. 如有需要，使用“3D 对齐”（点选对齐、锚点设置或“三面拟合角点...”）调整模型位置。
5. 在主面板中调整尺寸与位姿，或使用二维微调、三维微调、自动微调精细贴合。
6. 从“导出”菜单导出模型成果或“当前评估 CSV...”。

微调工具：
- 主面板微调：通过滑条与数值框调参，行尾方向箭头用于选择固定端；内凹式平顶房屋会独立对齐内槽顶面左上角并在调整内槽长宽时固定该角点（内槽深度默认固定顶面开口边缘）；点击“恢复预测”可还原最近一次深度学习结果。
- 二维微调：提供顶视与两个正交侧视切片，可直接拖拽边线/控制柄、悬停滚轮微调并支持撤销。
- 三维微调：在三维视图中直接拖拽或悬停滚轮调节橙色控制柄（对侧紫色锚定边保持不动），支持 Ctrl+Z 撤销与 Esc 退出。
- 自动微调（模拟退火）：选定单个参数自动搜索最优拟合值，自动优选固定端并实时绘制 RMSE 收敛曲线。

菜单结构：
- 场景：加载当前模型与外部点云、切换“线框”、打开“拟合统计与容差...”或清除插件图层。
- 对齐与微调：包含“3D 对齐”子菜单（3D 点选对齐、三面拟合角点...、锚点；也可右键点击主面板“3D 对齐”按钮呼出）与“微调”子菜单（二维微调、三维微调、自动微调）。
- 导出 / 数据集 / 帮助：导出模型网格（OBJ/STL）、采样点云（PLY/TXT）、JSON 与评估 CSV，管理训练数据集以及查看本说明。

说明：
- 微调期间点云采用绿 → 黄 → 橙 → 红 8 档渐变色直观反映相对容差的距离误差。
- 三面拟合角点只平移模型，不会缩放或旋转模型。
- 带檐曲面顶圆屋使用点云完整轮廓估计水平中心；中段隆起高度以米计，指径向中点处高出直线坡面的高度（上限为中段高度的 1/4）。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1112"/>
        <source>More 3D alignment options</source>
        <translation>更多 3D 对齐选项</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1114"/>
        <source>Anchor point</source>
        <translation>锚点</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1131"/>
        <source>Upper current anchor</source>
        <translation>当前锚点上方</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1132"/>
        <source>Top min X / min Y</source>
        <translation>顶面 min X / min Y</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1133"/>
        <source>Top max X / min Y</source>
        <translation>顶面 max X / min Y</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1134"/>
        <source>Top min X / max Y</source>
        <translation>顶面 min X / max Y</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1135"/>
        <source>Top max X / max Y</source>
        <translation>顶面 max X / max Y</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1136"/>
        <source>Top center</source>
        <translation>顶面中心</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1139"/>
        <source>Available for Cuboid, TruncatedPyramidRoof, LHouse and IndentedCuboid. Select two walls and the flat top, then confirm the virtual corner.</source>
        <translation>适用于 Cuboid、TruncatedPyramidRoof、LHouse 和 IndentedCuboid。选择两面墙和顶面后，确认虚拟角点。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1203"/>
        <source>The model and point cloud must be loaded into a valid 3D view first.</source>
        <translation>请先将模型和点云加载到有效的 3D 视图中。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1221"/>
        <source>The model has no valid alignment anchor.</source>
        <translation>当前模型没有有效的对齐锚点。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1620"/>
        <source>Experimental: after PCT regression, blend supported parameters with geometry measured from the current point cloud.</source>
        <translation>实验功能：PCT 回归后，将支持的参数与当前点云测得的几何量融合。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1901"/>
        <source>The model was loaded, but the point cloud was not loaded into QGIS 3D.</source>
        <translation>模型已加载，但点云未能加载到 QGIS 3D。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1973"/>
        <source>Save OBJ file</source>
        <translation>保存 OBJ 文件</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1975"/>
        <source>OBJ Files (*.obj)</source>
        <translation>OBJ 文件 (*.obj)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1987"/>
        <location filename="../parammodeler_dock.cpp" line="2129"/>
        <location filename="../parammodeler_dock.cpp" line="2176"/>
        <location filename="../parammodeler_dock.cpp" line="2332"/>
        <source>Export succeeded</source>
        <translation>导出成功</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1988"/>
        <source>OBJ file exported to:
%1</source>
        <translation>OBJ 文件已导出到：
%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1995"/>
        <location filename="../parammodeler_dock.cpp" line="2034"/>
        <location filename="../parammodeler_dock.cpp" line="2127"/>
        <location filename="../parammodeler_dock.cpp" line="2237"/>
        <location filename="../parammodeler_dock.cpp" line="2250"/>
        <location filename="../parammodeler_dock.cpp" line="2258"/>
        <location filename="../parammodeler_dock.cpp" line="2297"/>
        <source>Export failed</source>
        <translation>导出失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1996"/>
        <source>OBJ file could not be exported. Please check parameters or output path.</source>
        <translation>无法导出 OBJ 文件，请检查参数或输出路径。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2009"/>
        <source>Export evaluation CSV</source>
        <translation>导出评估 CSV</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2011"/>
        <source>CSV files (*.csv)</source>
        <translation>CSV 文件 (*.csv)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2129"/>
        <source>Evaluation CSV saved to:
%1</source>
        <translation>评估 CSV 已保存到：
%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2150"/>
        <source>Save point cloud file</source>
        <translation>保存点云文件</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2150"/>
        <source>PLY Files (*.ply)</source>
        <translation>PLY 文件 (*.ply)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2166"/>
        <source>Save deep learning input point cloud</source>
        <translation>保存深度学习输入点云</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2166"/>
        <location filename="../parammodeler_dock.cpp" line="2242"/>
        <source>TXT Files (*.txt)</source>
        <translation>TXT 文件 (*.txt)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2177"/>
        <source>Deep learning input point cloud saved to:
%1</source>
        <translation>深度学习输入点云已保存到：
%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2237"/>
        <source>Please load an input point cloud first.</source>
        <translation>请先加载输入点云。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2242"/>
        <source>Save PointNet Input TXT</source>
        <translation>保存 PointNet 输入 TXT</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2250"/>
        <source>Cannot read points from the loaded input file.</source>
        <translation>无法从输入文件读取点云。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2258"/>
        <source>Cannot write PointNet input TXT file.</source>
        <translation>无法写入 PointNet 输入 TXT 文件。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2264"/>
        <source>Export complete</source>
        <translation>导出完成</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2265"/>
        <source>PointNet input TXT saved.
Source points: %1
Exported points: %2
File: %3</source>
        <translation>PointNet 输入 TXT 已保存。
原始点数：%1
导出点数：%2
文件：%3</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2287"/>
        <source>Save Mesh file</source>
        <translation>保存网格文件</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2287"/>
        <source>STL Files (*.stl)</source>
        <translation>STL 文件 (*.stl)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2332"/>
        <source>Mesh has been exported as STL.</source>
        <translation>网格已导出为 STL。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1890"/>
        <location filename="../parammodeler_dock.cpp" line="1896"/>
        <location filename="../parammodeler_dock.cpp" line="2350"/>
        <location filename="../parammodeler_dock.cpp" line="2387"/>
        <location filename="../parammodeler_dock.cpp" line="3295"/>
        <source>Load failed</source>
        <translation>加载失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1890"/>
        <location filename="../parammodeler_dock.cpp" line="2350"/>
        <source>Current parameters cannot generate a valid model.</source>
        <translation>当前参数无法生成有效模型。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2396"/>
        <source>Loaded to QGIS 3D</source>
        <translation>已加载到 QGIS 3D</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="2396"/>
        <source>Realtime model loaded successfully.
Triangles: %1</source>
        <translation>实时模型加载成功。
三角面数：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3303"/>
        <source>Load succeeded</source>
        <translation>加载成功</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3303"/>
        <source>Point cloud loaded successfully.
Layer: %1

You can view and adjust it in the 3D scene.</source>
        <translation>点云加载成功。
图层：%1

可在 3D 场景中查看和调整。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3312"/>
        <source>Select point cloud file</source>
        <translation>选择点云文件</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3312"/>
        <source>Point Cloud Files (*.ply *.las *.laz *.xyz *.txt *.pts)</source>
        <translation>点云文件 (*.ply *.las *.laz *.xyz *.txt *.pts)</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3552"/>
        <source>Loaded: %1</source>
        <translation>已加载：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="3593"/>
        <source>Result: %1 (%2%)</source>
        <translation>结果：%1（%2%）</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.ui" line="129"/>
        <source>Complete selected primitive datasets...</source>
        <translation>补齐所选基元数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock_estimation.cpp" line="82"/>
        <source>Experimental: after model regression, blend supported parameters with geometry measured from the current point cloud.</source>
        <translation>实验功能：模型回归后，将支持的参数与当前点云测得的几何值混合。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock_estimation.cpp" line="95"/>
        <source>0% keeps the model prediction; 100% uses the measured point-cloud geometry. Intermediate values blend both.</source>
        <translation>0% 保留模型预测值；100% 使用点云测得的几何值；中间值按比例混合。</translation>
    </message>
</context>
<context>
    <name>ParamModelerHeightControl</name>
    <message>
        <source>Keep %1 fixed; increasing the dimension moves %2 outward.</source>
        <translation>固定%1。增大尺寸时，%2向外移动。</translation>
    </message>
    <message>
        <source>Dimension unchanged: translation limit reached.</source>
        <translation>已达平移范围限制，尺寸未改变。</translation>
    </message>
    <message>
        <location filename="../parammodeler_heightcontrol.h" line="36"/>
        <source>Keep %1 fixed; increasing height moves the lower end down.</source>
        <translation>固定%1；增大高度时，下端向下移动。</translation>
    </message>
    <message>
        <location filename="../parammodeler_heightcontrol.h" line="37"/>
        <source>Keep %1 fixed; increasing height moves the upper end up.</source>
        <translation>固定%1；增大高度时，上端向上移动。</translation>
    </message>
    <message>
        <location filename="../parammodeler_heightcontrol.h" line="58"/>
        <source>Height unchanged: translation limit reached.</source>
        <translation>已达平移范围限制，高度未改变。</translation>
    </message>
</context>
<context>
    <name>ParamModelerPick3D</name>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="47"/>
        <source>Invalid selected point or neighborhood radius.</source>
        <translation>选中的点或邻域半径无效。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="49"/>
        <source>Nearby point-cloud points are too few (%1). Increase the radius or click a denser part of the face.</source>
        <translation>附近点云点太少（%1 个）。请增大半径，或点击面上更密集的位置。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="53"/>
        <source>Nearby points do not form one clear face (%1/%2 inliers). Click farther inside the wall/top, or reduce the radius if it crossed an edge.</source>
        <translation>附近点没有形成一个清晰平面（内点 %1/%2）。请点击墙面/顶面更内部的位置；如果半径跨到了边缘，请减小半径。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="57"/>
        <source>The selected neighborhood looks like an edge/line, not a surface. Click inside the face, away from the corner or boundary.</source>
        <translation>选中邻域更像边线，不像面。请点击面内部，避开角点或边界。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="60"/>
        <source>The fitted face is too noisy (RMS %1). Click a flatter patch or reduce the radius.</source>
        <translation>拟合平面噪声过大（RMS %1）。请点击更平整的位置，或减小半径。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="64"/>
        <source>The clicked point is not on the fitted face, likely near an edge/corner or sparse hole. Click inside the visible face.</source>
        <translation>点击点不在拟合平面上，可能靠近边缘/角点或点云空洞。请点击可见面的内部。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="75"/>
        <source>Weak candidate face accepted (orange cross): %1/%2 inliers, RMS %3. You can continue, or press Back and re-click a flatter interior point.</source>
        <translation>已接受弱候选面（橙色十字）：内点 %1/%2，RMS %3。可以继续，也可以点“上一步”后重选更平整的面内部位置。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="78"/>
        <source>Candidate face accepted (cyan cross): %1/%2 inliers, RMS %3.</source>
        <translation>已接受候选面（青色十字）：内点 %1/%2，RMS %3。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="132"/>
        <source>Fit corner</source>
        <translation>拟合角点</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="142"/>
        <source>Radius in point-cloud coordinate units. Changing it clears selected faces.</source>
        <translation>半径使用点云坐标单位，修改后将清空已选面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="143"/>
        <source>Neighborhood radius:</source>
        <translation>邻域半径：</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="149"/>
        <source>Navigate camera</source>
        <translation>相机导航</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="152"/>
        <source>Back</source>
        <translation>上一步</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="153"/>
        <source>Apply alignment</source>
        <translation>应用对齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="154"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="319"/>
        <source>No point-cloud point within 12 pixels. Zoom in and click directly on a visible point.</source>
        <translation>鼠标 12 像素范围内没有点云点。请放大后直接点击可见点。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="378"/>
        <source>a vertical wall</source>
        <translation>竖直墙面</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="379"/>
        <source>the flat top</source>
        <translation>平顶面</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="380"/>
        <source>Wrong face direction: this step expects %1. Re-click the correct face near the same corner.</source>
        <translation>面方向不对：当前步骤需要选择%1。请在同一个角附近重新点击正确的面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="389"/>
        <source>The second wall is still too parallel to the first one (orange cross shows the candidate). Select the adjacent wall farther around the corner.</source>
        <translation>第二面墙仍然和第一面太平行（橙色十字显示本次候选）。请在转角另一侧选择相邻墙面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="401"/>
        <source>The three faces do not meet in a stable nearby corner (orange cross shows the last candidate). Go back or select faces closer to the same corner.</source>
        <translation>这三个面没有形成稳定的附近角点（橙色十字显示最后一次候选）。请返回一步，或选择更靠近同一角的面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="346"/>
        <source>Virtual corner ready (yellow square).
X: %1  Y: %2  Z: %3</source>
        <translation>虚拟角点已生成（黄色方框）。
X：%1  Y：%2  Z：%3</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="348"/>
        <source>1/3: Select the first wall near the corner.</source>
        <translation>1/3：在角点附近选择第一面墙。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="349"/>
        <source>2/3: Select the adjacent wall near the same corner.</source>
        <translation>2/3：在同一角点附近选择相邻墙面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="350"/>
        <source>3/3: Select the flat top near the same corner.</source>
        <translation>3/3：在同一角点附近选择平顶面。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="351"/>
        <source>Camera navigation active; face picking paused.</source>
        <translation>相机导航已启用，选面暂停。</translation>
    </message>
    <message>
        <location filename="../parammodeler_pick3d.cpp" line="69"/>
        <source>No reliable plane. Select inside the face or adjust the radius.</source>
        <translation>未找到可靠平面，请在面内重选或调整半径。</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="166"/>
        <source>Batch dataset generation</source>
        <translation>批量生成数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="167"/>
        <source>Target samples per primitive:</source>
        <translation>每类基元的目标样本数：</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="174"/>
        <source>Select PointNet dataset folder</source>
        <translation>选择 PointNet 数据集文件夹</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="197"/>
        <source>Existing dataset found</source>
        <translation>发现已有数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="198"/>
        <source>An existing dataset was found in:
%1

Current samples per class:
%2

What would you like to do?</source>
        <translation>以下位置已有数据集：
%1

各类当前样本数：
%2

请选择操作：</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="202"/>
        <source>Append — only generate missing up to %1</source>
        <translation>追加：仅补齐至 %1 个样本</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="203"/>
        <source>Overwrite — delete ALL and regenerate</source>
        <translation>覆盖：删除全部并重新生成</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="249"/>
        <source>Generating dataset...</source>
        <translation>正在生成数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="250"/>
        <location filename="../parammodeler_datasetgen.cpp" line="492"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="376"/>
        <location filename="../parammodeler_datasetgen.cpp" line="586"/>
        <source>Metadata export failed</source>
        <translation>元数据导出失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="377"/>
        <source>Dataset point clouds were generated, but sample_params.json was not written correctly.

%1</source>
        <translation>数据集点云已生成，但 sample_params.json 未正确写入。

%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="384"/>
        <location filename="../parammodeler_datasetgen.cpp" line="609"/>
        <source>Done</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="385"/>
        <source>Dataset generated.
Success: %1
Failed: %2
Metadata records: %3
Output folder: %4</source>
        <translation>数据集已生成。
成功：%1
失败：%2
元数据记录数：%3
输出文件夹：%4</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="404"/>
        <source>Select PointNet Folder</source>
        <translation>选择 PointNet 文件夹</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="418"/>
        <location filename="../parammodeler_datasetgen.cpp" line="438"/>
        <source>Generate %1 Dataset</source>
        <translation>生成 %1 数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="419"/>
        <source>Primitive: %1
What would you like to do?</source>
        <translation>基元：%1
请选择操作：</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="425"/>
        <source>Replace — delete old and regenerate</source>
        <translation>替换：删除旧样本并重新生成</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="426"/>
        <source>Append — keep old, add more samples</source>
        <translation>追加：保留旧样本并增加新样本</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="440"/>
        <source>Additional samples for %1:</source>
        <translation>%1 新增样本数：</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="657"/>
        <source>Append %1 samples for %2 in %3?
Existing: train=%4  val=%5  test=%6.</source>
        <translation>确定在 %3 中为 %2 追加 %1 个样本吗？
已有样本：训练=%4  验证=%5  测试=%6。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="659"/>
        <source>Replace %1 in %2? Existing files for this primitive will be deleted.
Existing: train=%3  val=%4  test=%5.
New samples: %6.</source>
        <translation>确定替换 %2 中的 %1 吗？该基元的旧文件将被删除。
已有样本：训练=%3  验证=%4  测试=%5。
新样本数：%6。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="441"/>
        <source>Samples for %1:</source>
        <translation>%1 样本数：</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="491"/>
        <source>Generating %1 dataset...</source>
        <translation>正在生成 %1 数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="572"/>
        <source>sample_params.json write failed: %1</source>
        <translation>sample_params.json 写入失败：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="587"/>
        <source>Point clouds were generated, but class metadata was not written correctly.

%1</source>
        <translation>点云已生成，但该类别的元数据未正确写入。

%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="592"/>
        <source>Dataset generated.
Primitive: %1
Success: %2  Failed: %3
New records: %4
Class metadata: %5</source>
        <translation>数据集已生成。
基元：%1
成功：%2  失败：%3
新增记录：%4
类别元数据：%5</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="604"/>
        <source>
Main metadata updated: %1 (total records: %2)</source>
        <translation>
主元数据已更新：%1（共 %2 条记录）</translation>
    </message>
    <message>
        <location filename="../parammodeler_dlutils.cpp" line="395"/>
        <source>Cannot open %1 for writing: %2</source>
        <translation>无法打开 %1 进行写入：%2</translation>
    </message>
    <message>
        <location filename="../parammodeler_dlutils.cpp" line="403"/>
        <source>Incomplete JSON write: %1/%2 bytes.</source>
        <translation>JSON 写入不完整：%1/%2 字节。</translation>
    </message>
    <message>
        <location filename="../parammodeler_dlutils.cpp" line="411"/>
        <source>Cannot commit %1: %2</source>
        <translation>无法保存 %1：%2</translation>
    </message>
    <message>
        <location filename="../parammodeler_dlutils.cpp" line="419"/>
        <source>Cannot reopen %1 for verification: %2</source>
        <translation>无法重新打开 %1 进行校验：%2</translation>
    </message>
    <message>
        <location filename="../parammodeler_dlutils.cpp" line="428"/>
        <source>Written JSON verification failed at offset %1: %2</source>
        <translation>已写入的 JSON 在偏移 %1 处校验失败：%2</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1958"/>
        <source>Cannot export</source>
        <translation>无法导出</translation>
    </message>
    <message>
        <location filename="../parammodeler_dock.cpp" line="1958"/>
        <source>Current parameters cannot generate a valid model. Adjust parameters until the preview is visible, then export.</source>
        <translation>当前参数无法生成有效模型，请调整参数至预览可见后再导出。</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="138"/>
        <source>保存 JSON 文件</source>
        <translation>保存 JSON 文件</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="138"/>
        <source>JSON Files (*.json)</source>
        <translation>JSON 文件 (*.json)</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="147"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="147"/>
        <source>无法写入文件！</source>
        <translation>无法写入文件！</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="164"/>
        <source>导出成功</source>
        <translation>导出成功</translation>
    </message>
    <message>
        <location filename="../parammodeler_export.cpp" line="165"/>
        <source>JSON 文件已保存到：
%1</source>
        <translation>JSON 文件已保存到：
%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_scene3d.cpp" line="240"/>
        <source>Failed to load model layer from GeoPackage: %1</source>
        <translation>无法从 GeoPackage 加载模型图层：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_scene3d.cpp" line="736"/>
        <location filename="../parammodeler_scene3d.cpp" line="1042"/>
        <source>ParamModeler 3D</source>
        <translation>参数化建模器 3D</translation>
    </message>
    <message>
        <location filename="../parammodeler_scene3d.cpp" line="1475"/>
        <source>暂不支持该点云格式：%1</source>
        <translation>暂不支持该点云格式：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_scene3d.cpp" line="1483"/>
        <source>无法读取点云或点云为空：%1</source>
        <translation>无法读取点云或点云为空：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_scene3d.cpp" line="1497"/>
        <source>点云图层无效：%1</source>
        <translation>点云图层无效：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler.cpp" line="32"/>
        <source>Parametric Modeler</source>
        <translation>参数化建模器</translation>
    </message>
    <message>
        <location filename="../parammodeler.cpp" line="33"/>
        <source>Generate 3D building models from parameters</source>
        <translation>根据参数生成三维建筑模型</translation>
    </message>
    <message>
        <location filename="../parammodeler.cpp" line="34"/>
        <source>3D</source>
        <translation>3D</translation>
    </message>
    <message>
        <location filename="../parammodeler.cpp" line="35"/>
        <source>Version 0.1</source>
        <translation>版本 0.1</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="407"/>
        <source>Train</source>
        <translation>训练</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="417"/>
        <source>Select all trainable primitives</source>
        <translation>全选可训练基元</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="409"/>
        <source>Validation</source>
        <translation>验证</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="410"/>
        <source>Test</source>
        <translation>测试</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="414"/>
        <source>Select original PointNet dataset folder</source>
        <translation>选择原始 PointNet 数据集文件夹</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="421"/>
        <source>Original dataset required</source>
        <translation>需要原始数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="422"/>
        <source>Select the original datasets folder, not datasets_aug.</source>
        <translation>请选择原始 datasets 文件夹，而不是 datasets_aug。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="429"/>
        <source>Metadata missing</source>
        <translation>缺少元数据</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="430"/>
        <source>No valid metadata/sample_params.json was found in %1.</source>
        <translation>在 %1 中未找到有效的 metadata/sample_params.json。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="436"/>
        <source>Complete primitive datasets</source>
        <translation>补齐基元数据集</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="489"/>
        <source>Invalid metadata</source>
        <translation>元数据无效</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="490"/>
        <source>Metadata contains an empty or duplicate sample path: %1</source>
        <translation>元数据包含空的或重复的样本路径：%1</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="502"/>
        <source>Primitive unavailable</source>
        <translation>基元不可用</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="490"/>
        <source>%1 has no records in the selected dataset. Select a dataset containing this primitive.</source>
        <translation>所选数据集中没有 %1 的记录。请选择包含该基元的数据集。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="513"/>
        <source>Dataset mismatch</source>
        <translation>数据集不一致</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="514"/>
        <source>%1/%2 has %3 metadata records but %4 files. Resolve this before appending.</source>
        <translation>%1/%2：元数据有 %3 条记录，但文件有 %4 个。请先核对，再追加。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="527"/>
        <source>Datasets complete</source>
        <translation>数据集已补齐</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="528"/>
        <source>Selected classes already meet the target counts.</source>
        <translation>所选类别均已达到目标数量。</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="531"/>
        <source>Append dataset samples</source>
        <translation>追加数据集样本</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="532"/>
        <source>Add %1 samples to %2? Existing samples will be kept.

%3</source>
        <translation>向 %2 追加 %1 个样本？现有样本将保留。

%3</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="544"/>
        <source>Appending selected datasets...</source>
        <translation>正在追加所选数据集...</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="595"/>
        <source>Class metadata export failed</source>
        <translation>类别元数据导出失败</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="600"/>
        <source>Dataset expansion finished</source>
        <translation>数据集扩充完成</translation>
    </message>
    <message>
        <location filename="../parammodeler_datasetgen.cpp" line="601"/>
        <source>Generated: %1
Failed: %2
Original samples retained.
Folder: %3</source>
        <translation>成功生成：%1
失败：%2
原有样本已保留。
文件夹：%3</translation>
    </message>
</context>
<context>
    <name>PointNetRunner</name>
    <message><source>Prediction stopped.</source><translation>已终止推理。</translation></message>
    <message><source>%1 (version unconfirmed)</source><translation>%1（版本未确认）</translation></message>
    <message><source>Unconfirmed (direction status not returned)</source><translation>未确认（未返回方向状态）</translation></message>
    <message><source>Normalized for parameter prediction</source><translation>已按识别方向完成规范化</translation></message>
    <message><source>Not applied for this primitive</source><translation>此类基元未执行方向规范化</translation></message>
    <message><source>Direction normalization not applied</source><translation>未应用方向规范化</translation></message>
    <message>
        <source>This tower checkpoint uses the old bulge definition. Retrain with middleRise (metres) before using it.</source>
        <translation>当前圆塔权重使用旧鼓包定义，请用隆起高度 middleRise（米）重新训练后再使用。</translation>
    </message>
    <message>
        <source>The tower model returned an invalid middleRise value.</source>
        <translation>圆塔模型返回了无效的隆起高度 middleRise。</translation>
    </message>
</context>
</TS>
