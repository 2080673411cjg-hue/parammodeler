/***************************************************************************
  parammodeler_dock.h
  ParamModeler Dock Widget
  -------------------
         begin                : Nov. 2025
         copyright            : (C) 2025 by Chai
         email                : 2080673411@qq.com

 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

/***************************************************************************
  parammodeler_dock.h
  ParamModeler Dock Widget
 ***************************************************************************/

#ifndef PARAMMODELER_DOCK_H
#define PARAMMODELER_DOCK_H

#include <QDockWidget>
#include <QTimer>
#include <QMap>
#include <QPointF>
#include <QVector>
#include <QVector3D>
#include <QPointer>
#include <QSharedPointer>

class QCheckBox;
class QComboBox;
class QDialog;
class QDoubleSpinBox;
class QMatrix4x4;
class ParamModelerFaceFitView;
class QLabel;
class QProgressDialog;
class QPushButton;
class QToolButton;
class QJsonArray;
struct MeshData;
namespace ParamModelerFit { class Baseline; }

class QgisInterface;
class QgsMapLayer;
class QgsVectorLayer;
class Qgs3DMapCanvas;
class Qgs3DMapTool;
class ParamModelerPick3D;
class ParamModelerFineTune3DTool;
class QMenu;                    // ← 新增这一行（推荐显式包含）

namespace Ui {
class ParamModelerDock;
}

class ParamModelerDock : public QDockWidget
{
  Q_OBJECT
  friend class ExportJSON;
  friend class ExportOBJ;
  friend class PointNetRunner;
  friend class ParamModelerFineTune3DTool;

  friend void generateFullDataset( ParamModelerDock *dock );
  friend void generateSinglePrimitiveDataset( ParamModelerDock *dock );
  friend void completeSelectedPrimitiveDatasets( ParamModelerDock *dock );
  friend QJsonArray generateSplitSamples( const QString &prim, const QString &classDir,
                                          const QString &split, int startIdx, int count,
                                          const QString &rootPath, int pointCount,
                                          ParamModelerDock *dock, QProgressDialog &progress,
                                          int &generated, int &failed );
  friend void randomizePrimitiveParams( ParamModelerDock *dock, bool refreshPreview, bool randomizePose, int scaleBand );

public:
  explicit ParamModelerDock( QgisInterface *iface, QWidget *parent = nullptr );
  ~ParamModelerDock();

  QString primitiveType() const;
  void setPrimitiveType( const QString &name );

  // ===== 位姿参数访问接口 =====
  double poseTranslateX() const;
  double poseTranslateY() const;
  double poseTranslateZ() const;
  void setPoseTranslate( double tx, double ty, double tz );
  double poseRotateX() const; // Omega
	double poseRotateY() const; // Phi
	double poseRotateZ() const; // Kappa

  // ===== 各基元参数访问接口 =====
  double cuboidLength() const;
  double cuboidWidth() const;
  double cuboidHeight() const;
  double cylinderRadius() const;
  double cylinderHeight() const;
  double LTotalLength() const;
  double LTotalWidth() const;
  double LWingRatio() const;
  double LWingWidthRatio() const;
  double LHeight() const;
  double coneCylRadius() const;
  double coneCylCylHeight() const;
  double coneCylConeHeight() const;
  double gabledRoofLength() const;
  double gabledRoofWidth() const;
  double gabledRoofWallHeight() const;
  double gabledRoofRoofHeight() const;
  double gabledRoofRidgeRatio() const;
  double pyramidLength() const;
  double pyramidWidth() const;
  double pyramidWallHeight() const;
  double pyramidRoofHeight() const;
  double tpBottomLength() const;
  double tpBottomWidth() const;
  double tpTopLength() const;
  double tpTopWidth() const;
  QPointF tpTopPosition() const { return m_tpTopPosition; }
  double tpWallHeight() const;
  double tpRoofHeight() const;
  double hcrLength() const;
  double hcrWidth() const;
  double hcrWallHeight() const;
  double hcrRadius() const;
  double icOuterLength() const;
  double icOuterWidth() const;
  double icOuterHeight() const;
  double icInnerLength() const;
  double icInnerWidth() const;
  double icInnerHeight() const;
  double icOffsetX() const;
  double icOffsetY() const;
  double aghLength() const;
  double aghWidth() const;
  double aghWallHeight() const;
  double aghRoofHeight() const;
  double aghRidgeLength() const;
  double aghRidgeOffset() const;
  double aghRidgeRatio() const;
  double aghRidgePositionX() const { return m_aghRidgePositionX; }
  double cylHemiRadius() const;
  double cylHemiHeight() const;
  double cylHemiDomeHeight() const;
  double cylHemiBulge() const;
  double ftBaseRadius() const;
  double ftBaseHeight() const;
  double ftEaveRadius() const;
  double ftEaveHeight() const;
  double ftMiddleHeight() const;
  double ftMiddleTopRadius() const;
  double ftMiddleRise() const;
  double ftConeHeight() const;
  double tgLength1() const;
  double tgLength2() const;
  double tgWidth() const;
  double tgWallHeight() const;
  double tgRoofHeight() const;
  double tgAngle() const;
  double tgRidgeRatio() const;

private slots:
  void onPrimitiveChanged(const QString &prim); // 基元切换槽函数
  void onExportOBJClicked();
  void onExportJSONClicked();
  void onExportEvaluationCsv();
  void onExportPLYClicked();
  void onExportDLPointCloudClicked();
  void onExportLoadedDLPointCloudClicked();
  void onExportDLDatasetClicked();
  void onExportCurrentPrimitiveDLDatasetClicked();
  void onCompleteSelectedDLDatasetsClicked();
	void onExportMeshClicked();
	void onLoadToQGIS3D(bool zoomToLayer = true); // 将模型加载/同步到QGIS 3D视图，增加默认参数，true 表示缩放相机          
	void onLoadExternalPointCloud();
		
		
  void onLoadInputData();
  void onPointNetClassify();
  void onInverseParams();
  void onOpenPointCloudEstimateDialog();
  void onRandomizeCurrentPrimitive();
  void startManualTranslate3D();
		
  void onUpdatePreview();//主刷新入口


private:
  void initUiControls();
  void initDimensionDirectionControls();
  void initConnections();
  void initPreview();
  void initPointNet();
  void alignParameterAndTransformRows();
  void syncParameterLabelWidths();

  void schedulePreviewUpdate();
  void scheduleFitEvaluation();
  void updateFitEvaluation();
  void showFitEvaluationDetails();
  void showFaceFitView();
  void showAutoFineTuneDialog();
  void updateFaceFitView( const QMatrix4x4 &pose, const QVector<int> &fitBuckets );
  void resetFitEvaluation();
  void randomizeCurrentPrimitiveParams( bool refreshPreview, bool randomizePose = false, int scaleBand = -1 );
  bool loadPointCloudToQGIS3D( const QString &filePath, bool showMessage );

  // 缓存输入文件的 metadata（center 质心用于反归一化，bbox 极值/底面用于对齐）
  void cacheInputMetadata( const QString &filePath );

  // 取模型对齐目标点。首批角锚定类优先取左下墙顶/檐口角；圆类仍取底面中心。
  // 语义角估计失败时，用显示点云或 metadata 的 bbox 底部加模型 upper-origin 高度兜底。
  // 返回 false = 无可用目标，调用方应跳过对齐。
  bool pointCloudAlignTarget( QVector3D &out, bool *usesSemanticUpper = nullptr );
  void alignModelToPointCloud( const MeshData &mesh, const QVector3D &pcRef,
                               const QString &primitiveType, const QString &context,
                               bool semanticUpper = false );
  void alignIndentedInteriorToPointCloud();

  // 把 metadata 里记录的导出朝向 rz 回填到 pose（spinBoxRKappa）。
  // 点云坐标导出时已经被 applyPose 转过 rz，模型补上同一个角才能对上朝向。
  // 必须在 alignModelToPointCloud 之前调用（对齐参考点按 pose 旋转后的 mesh 算）。
  // 返回 false = 该输入没有可用的 rz，pose 保持不变。
  bool applyMetadataRz();

  // 实验性参数级数据驱动校正：PCT 回归后、写 UI 前，对少数强几何参数用点云统计量覆盖。
  // 当前只启用 Cuboid / Cylinder / GabledRoof，失败即跳过，保留原 PCT 输出。
  void applyDataDrivenParamCorrections( const QString &primitiveType,
                                        QMap<QString, double> &uiParams ) const;

  Ui::ParamModelerDock *ui;
  QgisInterface *mIface;
		QString m_currentPrimitive;                  // 记录当前基元名
  QMap<QString, QVector<double>> m_poseMap;    // 各基元的位姿存档

  // ===== Tab2：输入数据 =====
  QString m_inputDataPath;

  // ===== 元数据缓存（用于模型反归一化 / 对齐） =====
  // 注意：center 是采样点**质心**，只能用于反归一化 p*scale+center；
  // 模型对齐必须用 bbox 的极值（质心被 60/40 屋顶/墙采样比例顶高，见 alignModelToPointCloud）。
  QVector3D m_metadataCenter;                  // 质心（反归一化用）
  QVector3D m_metadataBBoxCenter;              // bbox XY 中心（圆类对齐用；Z 对齐时取 m_metadataBBoxMin）
  QVector3D m_metadataBBoxMin;                 // bbox 左下角（角锚定类对齐用）
  double    m_metadataScale = 1.0;
  double    m_metadataRz = 0.0;                // 导出朝向（度，applyPose 用的那个角）
  bool      m_hasMetadata = false;
  bool      m_hasMetadataBBox = false;
  bool      m_hasMetadataRz = false;           // 该输入是否带 rz（PLY / 无 params 的记录为 false）

  // ===== 场景中实际显示的点云 bbox（对齐首选，仅当它就是当前输入文件时用） =====
  QVector3D m_displayCloudBBoxCenter;          // bbox XY 中心（圆类用；Z 对齐时取 m_displayCloudBBoxMin）
  QVector3D m_displayCloudBBoxMin;             // bbox 左下角（角锚定类用）
  bool      m_hasDisplayCloudBBox = false;
  QString   m_displayCloudSourcePath;          // 显示在场景里的那个点云文件
  bool      m_displayCloudWasRestored = false;
  QVector3D m_displayCloudRestoreCenter;
  double    m_displayCloudRestoreScale = 1.0;

  // ===== 预览 =====
  QTimer          *m_previewTimer  = nullptr;
  bool             m_previewUpdatePending = false;
  bool             m_previewUpdateInProgress = false;
  QTimer *m_fitTimer = nullptr;
  QVector<QVector3D> m_fitCloudPoints;
  QVector<QVector3D> m_displayFitPoints;
  QSharedPointer<ParamModelerFit::Baseline> m_fitBaseline;
  double m_fitTolerance = 0.10;
  QPointer<QDialog> m_fitDetailsDialog;
  QPointer<QLabel> m_fitDetailsLabel;
  QPointer<QDialog> m_faceFitDialog;
  QPointer<ParamModelerFaceFitView> m_faceFitView;
  QPointer<QComboBox> m_faceFitSelection;
  QPointer<QComboBox> m_faceFitTowerLayer;
  QPointer<QDoubleSpinBox> m_faceFitBand;
  QPointer<QLabel> m_faceFitStatus;
		
  QgsVectorLayer *m_modelLayer = nullptr;//新增一个成员变量，缓存图层指针
  QPointer<QgsMapLayer> m_pointCloudLayer;    // 缓存外部点云图层，用于清除
		bool            m_isUpdating = false; 
			QString         m_lastGpkgPath;             // 上一次临时 GPKG 文件路径，用于清理
  bool m_realtimeModelLoaded = false;
  QCheckBox *mWireframeModeCheckBox = nullptr;

  // ===== DL预测值锚点（微调复位用） =====
  QMap<QString, double> m_dlAnchorParams;
  bool m_hasDlAnchor = false;
  QMap<QString, double> m_evaluationRaw, m_evaluationCorrected;
  QString m_evaluationInput, m_evaluationPrimitive, m_evaluationModel, m_evaluationCheckpoint;
  QString m_evaluationInferenceInfo, m_evaluationInferenceTooltip;
  bool m_evaluationCorrectionEnabled = false;
  double m_evaluationCorrectionStrength = 0.0;
  QVector3D m_evaluationCloudMin, m_evaluationCloudMax;
  bool m_evaluationCloudAvailable = false;
  QPushButton *m_resetAnchorBtn = nullptr;
  bool m_geometryCorrectionEnabled = false;
  double m_geometryCorrectionStrength = 0.70;
  bool m_suspendHeightCompensation = false;
  QPointF m_tpTopPosition{ 0.5, 0.5 };
  double m_aghRidgePositionX = 0.5;
  QVector3D m_dimensionTranslationRemainder;
  void resetToDlAnchor();

  enum class AnchorPointMode
  {
    None,
    GrowthOrigin,
    UpperOrigin,
    TopMinMin,
    TopMaxMin,
    TopMinMax,
    TopMaxMax,
    TopCenter
  };
  AnchorPointMode m_anchorLockMode = AnchorPointMode::None;
  AnchorPointMode m_manualAlign3DAnchorMode = AnchorPointMode::UpperOrigin;
  QVector3D m_anchorLockWorldTarget;
  bool m_anchorLockCompensating = false;
  void enableAnchorLock( AnchorPointMode mode, const QVector3D &worldTarget );
  void clearAnchorLock();
  bool anchorLocalPoint( AnchorPointMode mode, const MeshData &mesh, QVector3D &localPoint ) const;
  bool anchorLockLocalPoint( const MeshData &mesh, QVector3D &localPoint ) const;
  void retargetAnchorLockToCurrentPosition();
  void applyAnchorLockCompensation( const MeshData &mesh );

  QPushButton *m_manualTranslate3DBtn = nullptr;
  QPointer<ParamModelerPick3D> m_manualTranslate3DTool;
  QPointer<Qgs3DMapCanvas> m_manualTranslate3DCanvas;
  QPointer<Qgs3DMapTool> m_previous3DMapTool;
  QVector3D m_manualTranslate3DLocalAnchor;
  void stopManualTranslate3D();
  void startTranslate3D( bool fitCorner );

  QPushButton *m_fineTune3DBtn = nullptr;
  QPushButton *m_autoFineTuneBtn = nullptr;
  QPointer<QDialog> m_autoFineTuneDialog;
  struct AutoFineTuneSnapshot
  {
    QString primitive;
    QString paramLabel;
    double paramValue = 0.0;
    QVector<QPair<QPointer<QDoubleSpinBox>, double>> pageSpinValues;
    double tx = 0.0;
    double ty = 0.0;
    double tz = 0.0;
    double rx = 0.0;
    double ry = 0.0;
    double rz = 0.0;
    QVector3D remainder;
  };
  QVector<AutoFineTuneSnapshot> m_autoFineTuneHistory;
  void clearAutoFineTuneHistory() { m_autoFineTuneHistory.clear(); }
  QPointer<ParamModelerFineTune3DTool> m_fineTune3DTool;
  void toggleFineTune3D();
  void stopFineTune3D();
  void refreshFineTune3D();
};

#endif // PARAMMODELER_DOCK_H
