#include "parammodeler_dock.h"
#include "ui_parammodeler_dock.h"
#include "buildmesh.h"
#include "parammodeler_alignment_geometry.h"
#include "parammodeler_dlutils.h"
#include "parammodeler_heightcontrol.h"
#include "parammodeler_pcdloader.h"
#include "parammodeler_pick3d.h"
#include "parammodeler_pick3d_math.h"
#include "parammodeler_pick3d_overlay.h"
#include "parammodeler_scene3d.h"
#include "parammodeler_fit_metrics.h"
#include "parammodeler_face_fit_profiles.h"
#include "qgsmessagelog.h"
#include "qgsframegraph.h"
#include "qgswindow3dengine.h"

#include <qgisinterface.h>
#include <qgsapplication.h>
#include <qgsvectorlayer.h>
#include <qgs3dmapcanvas.h>
#include <qgs3dmapsettings.h>
#include <qgscameracontroller.h>
#include <Qt3DRender/QCamera>

#include <QAction>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMatrix4x4>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QRandomGenerator>
#include <QScopedValueRollback>
#include <QSpinBox>
#include <QTemporaryFile>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QVector3D>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <windows.h>

#define DEBUG_LOG( msg ) OutputDebugStringW( msg )

// ============================================================
// 自动对齐：模型参考点 ↔ 点云参考点
//
// 第一批角锚定模型使用和手动 2D/3D 对齐相同的 UpperOrigin：局部原点正上方
// 的真实顶点。长方体类对应左下顶角，屋顶类对应左下檐口，而不是屋脊/顶点。
// 圆形类和暂未适配的模型仍使用底面中心/旧 bbox 参考点。
//
// 绝不能用 pointCloudInfo.center（那是采样点质心）：采样分布屋顶 60% / 墙 40%
// （exportpointcloud.cpp），质心 z 与 bbox 中心 z 能差 1–3 m（实测），
// 非对称底面 X/Y 也偏。必须用 bbox 极值，两侧同一语义才能对上。
//
// 参考点必须在**施加 pose 旋转之后**的 mesh 上算：点云坐标导出时已被 applyPose 转过 rz，
// 它的 bbox 是旋转后点集的 bbox；模型侧若拿未旋转的 mesh bbox，两侧就不是同一个语义。
// 旋转绕 mesh 自身原点（=锚点，见 scene3d 的 T·Rx·Ry·Rz），所以 rz=0 时下面的
// posMat 是单位阵，结果与 v2.3.5 完全一致。
// ============================================================
static QVector3D modelAlignmentReference( const MeshData &mesh, const QString &primitiveType,
                                          ParamModelerDock *dock, bool semanticUpper )
{
    const QMatrix4x4 posMat = modelRotationMatrix( dock );

    QVector3D upperAnchor;
    if ( semanticUpper && usesSemanticUpperAlignment( primitiveType ) &&
         ParamModelerPicking::upperAnchor( mesh.vertices, upperAnchor ) )
      return posMat.map( upperAnchor );

    QVector3D vMin( std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max() );
    QVector3D vMax( std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest() );
    for ( const QVector3D &raw : mesh.vertices )
    {
        const QVector3D v = posMat.map( raw );
        if ( v.x() < vMin.x() ) vMin.setX( v.x() );
        if ( v.y() < vMin.y() ) vMin.setY( v.y() );
        if ( v.z() < vMin.z() ) vMin.setZ( v.z() );
        if ( v.x() > vMax.x() ) vMax.setX( v.x() );
        if ( v.y() > vMax.y() ) vMax.setY( v.y() );
        if ( v.z() > vMax.z() ) vMax.setZ( v.z() );
    }

    const bool corner = BuildMesh::usesCornerAnchor( primitiveType );
    return corner
      ? vMin
      : QVector3D( ( vMin.x() + vMax.x() ) * 0.5f,
                   ( vMin.y() + vMax.y() ) * 0.5f,
                   vMin.z() );
}

void ParamModelerDock::alignModelToPointCloud( const MeshData &mesh, const QVector3D &pcRef,
                                               const QString &primitiveType, const QString &context,
                                               bool semanticUpper )
{
    if ( mesh.vertices.isEmpty() )
    {
        DEBUG_LOG( QString( "[Align] %1 mesh empty, skipped\n" ).arg( context ).toStdWString().c_str() );
        return;
    }

    const bool corner = BuildMesh::usesCornerAnchor( primitiveType );
    // 已适配角锚定类取旋转后的 UpperOrigin，其余类保留旧 bbox/中心语义。
    const QVector3D mRef = modelAlignmentReference( mesh, primitiveType, this, semanticUpper );

    const double tx = static_cast<double>( pcRef.x() ) - static_cast<double>( mRef.x() );
    const double ty = static_cast<double>( pcRef.y() ) - static_cast<double>( mRef.y() );
    const double tz = static_cast<double>( pcRef.z() ) - static_cast<double>( mRef.z() );
    setPoseTranslate( tx, ty, tz );

    if ( primitiveType == QLatin1String( "RecessedRoofHouse" ) )
      alignIndentedInteriorToPointCloud();

    DEBUG_LOG( QString( "[Align] %1 anchor=%2 rz=%3 pcRef=(%4,%5,%6) modelRef=(%7,%8,%9) → tx=%10 ty=%11 tz=%12\n" )
                 .arg( context )
                 .arg( semanticUpper ? QStringLiteral( "upper-origin" )
                                     : ( corner ? QStringLiteral( "corner" ) : QStringLiteral( "center" ) ) )
                 .arg( poseRotateZ(), 0, 'f', 2 )
                 .arg( pcRef.x(), 0, 'f', 2 ).arg( pcRef.y(), 0, 'f', 2 ).arg( pcRef.z(), 0, 'f', 2 )
                 .arg( mRef.x(), 0, 'f', 2 ).arg( mRef.y(), 0, 'f', 2 ).arg( mRef.z(), 0, 'f', 2 )
                 .arg( tx, 0, 'f', 2 ).arg( ty, 0, 'f', 2 ).arg( tz, 0, 'f', 2 )
                 .toStdWString().c_str() );
}

void ParamModelerDock::alignIndentedInteriorToPointCloud()
{
  if ( m_inputDataPath.isEmpty() )
    return;

  const PointCloud cloud = PointCloudLoader::load( m_inputDataPath );
  if ( cloud.points.size() < 100 )
    return;

  const bool normalized = pointCloudLooksNormalizedForDisplay( cloud );
  const bool matchesDisplay = m_hasDisplayCloudBBox &&
    QFileInfo( m_displayCloudSourcePath ).absoluteFilePath().compare(
      QFileInfo( m_inputDataPath ).absoluteFilePath(), Qt::CaseInsensitive ) == 0;
  if ( normalized && !( matchesDisplay && m_displayCloudWasRestored ) &&
       ( !m_hasMetadata || pointCloudMetadataLooksBuggy( m_metadataCenter, m_metadataScale ) ) )
    return;

  const QVector3D restoreCenter = matchesDisplay && m_displayCloudWasRestored
    ? m_displayCloudRestoreCenter : m_metadataCenter;
  const double restoreScale = matchesDisplay && m_displayCloudWasRestored
    ? m_displayCloudRestoreScale : m_metadataScale;
  const QVector3D translation( static_cast<float>( poseTranslateX() ),
                               static_cast<float>( poseTranslateY() ),
                               static_cast<float>( poseTranslateZ() ) );
  bool invertible = false;
  const QMatrix4x4 inverseRotation = modelRotationMatrix( this ).inverted( &invertible );
  if ( !invertible )
    return;

  QVector<QVector3D> localPoints;
  localPoints.reserve( cloud.points.size() );
  for ( const QVector3D &p : cloud.points )
  {
    QVector3D world = normalized ? p * static_cast<float>( restoreScale ) + restoreCenter : p;
    if ( normalized && world.z() < 0.0f )
      world.setZ( 0.0f );
    localPoints.append( inverseRotation.map( world - translation ) );
  }

  QVector3D outerMin, outerMax, hardMin, hardMax;
  robustBBoxFromPoints( localPoints, outerMin, outerMax );
  hardBBoxFromPoints( localPoints, hardMin, hardMax );
  QVector3D innerMin, innerMax;
  double innerHeight = 0.0;
  if ( !estimateIndentedInnerBox( localPoints, outerMin, outerMax, hardMin.z(),
                                  hardMax.z() - hardMin.z(), innerMin, innerMax, innerHeight ) )
    return;

  const double outerLength = icOuterLength();
  const double outerWidth = icOuterWidth();
  const double movableX = std::max( 0.0, outerLength - icInnerLength() );
  const double movableY = std::max( 0.0, outerWidth - icInnerWidth() );
  if ( movableX < 1e-6 || movableY < 1e-6 )
    return;
  const double offsetX = qBound( 0.0, static_cast<double>( innerMin.x() ), movableX );
  const double offsetY = qBound( 0.0, static_cast<double>( innerMin.y() ), movableY );
  ui->spinBoxICOffsetX->setValue( offsetX / movableX );
  ui->spinBoxICOffsetY->setValue( offsetY / movableY );

  DEBUG_LOG( QString( "[AlignInner] top-left=(%1,%2); outer pose and inner size unchanged\n" )
               .arg( offsetX, 0, 'f', 2 ).arg( offsetY, 0, 'f', 2 )
               .toStdWString().c_str() );
}

// ============================================================
// 缓存输入文件的 metadata：
//   center / scale → 反归一化（p*scale + center）
//   bbox 极值      → 模型对齐（角锚定用 bboxMin，圆类用 XY 中心 + Z 底面；
//                    不能拿 center 去对齐，见 alignModelToPointCloud）
//   rz             → 导出朝向，回填到 pose（见 applyMetadataRz）
// ============================================================
void ParamModelerDock::cacheInputMetadata( const QString &filePath )
{
  m_evaluationRaw.clear();
  m_evaluationCorrected.clear();
  QVector3D metadataBBoxMin, metadataBBoxSize;
  double metadataRz = qQNaN();
  m_hasMetadata = metadataPointCloudInfoForInput( filePath, &metadataBBoxMin, &metadataBBoxSize,
                                                 &m_metadataCenter, &m_metadataScale,
                                                 &metadataRz );
  // 坏记录（从归一化坐标存下来的 center≈0 / scale≈1）不能拿去对齐，否则模型被对到世界原点
  m_hasMetadataBBox = m_hasMetadata &&
                      !pointCloudMetadataLooksBuggy( m_metadataCenter, m_metadataScale );
  if ( m_hasMetadataBBox )
  {
    m_metadataBBoxMin    = metadataBBoxMin;
    m_metadataBBoxCenter = metadataBBoxMin + metadataBBoxSize * 0.5f;
  }
  // rz 只有 JSON metadata 有（PLY / 兜底路径给 NaN），且坏记录不算数
  m_hasMetadataRz = m_hasMetadataBBox && !qIsNaN( metadataRz );
  if ( m_hasMetadataRz )
    m_metadataRz = metadataRz;

  if ( m_hasMetadata )
  {
    DEBUG_LOG( QString( "[Meta] center=(%1,%2,%3) scale=%4 metadataMin=(%5,%6,%7) metadataCenter=(%8,%9,%10) rz=%11 usableBBox=%12\n" )
                 .arg( m_metadataCenter.x(), 0, 'f', 2 )
                 .arg( m_metadataCenter.y(), 0, 'f', 2 )
                 .arg( m_metadataCenter.z(), 0, 'f', 2 )
                 .arg( m_metadataScale, 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.x(), 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.y(), 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.z(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.x(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.y(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.z(), 0, 'f', 2 )
                 .arg( m_hasMetadataRz ? QString::number( m_metadataRz, 'f', 2 )
                                       : QStringLiteral( "<none>" ) )
                 .arg( m_hasMetadataBBox ? QStringLiteral( "yes" ) : QStringLiteral( "no" ) )
                 .toStdWString().c_str() );
  }
}

// ============================================================
// 把 metadata 记录的导出朝向回填到 pose。
//
// 为什么是 metadata 而不是 DL 预测：rz 在训练标签里是**不可辨识**的，模型学不到
// （圆柱类绕轴旋转点云不变 → rz 无定义；矩形底面类只确定到 mod 180°，近正方到 mod 90°；
//  `_rot` 实验已因此弃用，见 scripts/README.md）。metadata 里存的却是导出真值，
// 点云坐标本身就是 applyPose(..., rz) 转出来的，所以直接回填同一个角最准。
//
// 必须早于 alignModelToPointCloud：对齐参考点按旋转后的 mesh 算。
// ============================================================
bool ParamModelerDock::applyMetadataRz()
{
  if ( !m_hasMetadataRz )
    return false;

  ui->spinBoxRKappa->setValue( m_metadataRz );
  return true;
}

// ============================================================
// 对齐目标解析：优先"场景里实际显示的点云"的包围盒（ground truth），
// 没有时退回 metadata 记录的 bbox。
// 这样显示路径和对齐路径用的是同一个几何，不会再出现"点云画在 A、模型对到 B"。
// ============================================================
bool ParamModelerDock::pointCloudAlignTarget( QVector3D &out, bool *usesSemanticUpper )
{
  if ( usesSemanticUpper )
    *usesSemanticUpper = false;
  const QString primitiveType = this->primitiveType();
  const bool corner = BuildMesh::usesCornerAnchor( primitiveType );
  const bool wantsSemanticUpper = usesSemanticUpperAlignment( primitiveType );
  const MeshData mesh = BuildMesh::build( primitiveType, this );
  QVector3D rotatedUpperOffset;
  bool hasSemanticUpper = false;
  if ( wantsSemanticUpper )
  {
    QVector3D localUpper;
    if ( ParamModelerPicking::upperAnchor( mesh.vertices, localUpper ) )
    {
      hasSemanticUpper = ParamModelerAlignmentGeometry::upperOffsetFromRotatedMesh(
        mesh.vertices, modelRotationMatrix( this ), localUpper, rotatedUpperOffset ) &&
        rotatedUpperOffset.z() > 1e-6f;
    }
  }

  const auto semanticUpperFallbackFromBBox = [&]( const QVector3D &bboxMin,
                                                  const QVector3D &bboxCenter,
                                                  QVector3D &target ) -> bool
  {
    if ( !hasSemanticUpper )
      return false;

    const double cloudHeight = static_cast<double>( bboxCenter.z() - bboxMin.z() ) * 2.0;
    const double upperOffset = static_cast<double>( rotatedUpperOffset.z() );
    if ( cloudHeight > 1e-6 && upperOffset > cloudHeight * 1.5 )
      return false;

    target = bboxMin + rotatedUpperOffset;
    return std::isfinite( target.x() ) &&
           std::isfinite( target.y() ) &&
           std::isfinite( target.z() );
  };

  // 优先把手动对齐默认红叉（UpperOrigin）对到点云的同语义角点。
  // 估计失败时下方 bbox 兜底也保持 upper-origin 语义，不能把上部交点吸到底角。
  if ( wantsSemanticUpper && !m_inputDataPath.isEmpty() && hasSemanticUpper )
  {
    const double rz = m_hasMetadataRz ? m_metadataRz : poseRotateZ();
    const bool useDisplayCoordinates = m_hasDisplayCloudBBox &&
      QFileInfo( m_displayCloudSourcePath ).absoluteFilePath().compare(
        QFileInfo( m_inputDataPath ).absoluteFilePath(), Qt::CaseInsensitive ) == 0;
    QString detail;
    if ( semanticUpperPointCloudTarget( m_inputDataPath, primitiveType, rz,
                                        static_cast<double>( rotatedUpperOffset.z() ),
                                        useDisplayCoordinates, m_displayCloudWasRestored,
                                        m_displayCloudRestoreCenter, m_displayCloudRestoreScale,
                                        out, detail ) )
    {
      if ( usesSemanticUpper )
        *usesSemanticUpper = true;
      DEBUG_LOG( QString( "[AlignTarget] source=semantic-upper primitive=%1 detail=%2 pcRef=(%3,%4,%5)\n" )
                   .arg( primitiveType, detail )
                   .arg( out.x(), 0, 'f', 3 )
                   .arg( out.y(), 0, 'f', 3 )
                   .arg( out.z(), 0, 'f', 3 )
                   .toStdWString().c_str() );
      return true;
    }
    DEBUG_LOG( QString( "[AlignTarget] semantic-upper unavailable for %1; using upper-height bbox fallback when possible\n" )
                 .arg( primitiveType ).toStdWString().c_str() );
  }

  // 场景里显示的正好就是当前输入文件 → 用实测的显示 bbox（最可靠）
  if ( m_hasDisplayCloudBBox && !m_inputDataPath.isEmpty() &&
       QFileInfo( m_displayCloudSourcePath ).absoluteFilePath().compare(
         QFileInfo( m_inputDataPath ).absoluteFilePath(), Qt::CaseInsensitive ) == 0 )
  {
    if ( wantsSemanticUpper && semanticUpperFallbackFromBBox( m_displayCloudBBoxMin, m_displayCloudBBoxCenter, out ) )
    {
      if ( usesSemanticUpper )
        *usesSemanticUpper = true;
      DEBUG_LOG( QString( "[AlignTarget] source=display-upper-fallback primitive=%1 pcRef=(%2,%3,%4) displayMin=(%5,%6,%7) upperOffset=%8\n" )
                   .arg( primitiveType )
                   .arg( out.x(), 0, 'f', 3 )
                   .arg( out.y(), 0, 'f', 3 )
                   .arg( out.z(), 0, 'f', 3 )
                   .arg( m_displayCloudBBoxMin.x(), 0, 'f', 3 )
                   .arg( m_displayCloudBBoxMin.y(), 0, 'f', 3 )
                   .arg( m_displayCloudBBoxMin.z(), 0, 'f', 3 )
                   .arg( rotatedUpperOffset.z(), 0, 'f', 3 )
                   .toStdWString().c_str() );
      return true;
    }

    out = corner ? m_displayCloudBBoxMin : m_displayCloudBBoxCenter;
    out.setZ( m_displayCloudBBoxMin.z() );
    DEBUG_LOG( QString( "[AlignTarget] source=display anchor=%1 pcRef=(%2,%3,%4) displayMin=(%5,%6,%7) displayCenter=(%8,%9,%10)\n" )
                 .arg( corner ? QStringLiteral( "corner" ) : QStringLiteral( "base-center" ) )
                 .arg( out.x(), 0, 'f', 2 ).arg( out.y(), 0, 'f', 2 ).arg( out.z(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxMin.x(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxMin.y(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxMin.z(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.x(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.y(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.z(), 0, 'f', 2 )
                 .toStdWString().c_str() );
    return true;
  }
  if ( m_hasMetadataBBox )
  {
    if ( wantsSemanticUpper && semanticUpperFallbackFromBBox( m_metadataBBoxMin, m_metadataBBoxCenter, out ) )
    {
      if ( usesSemanticUpper )
        *usesSemanticUpper = true;
      DEBUG_LOG( QString( "[AlignTarget] source=metadata-upper-fallback primitive=%1 pcRef=(%2,%3,%4) metadataMin=(%5,%6,%7) upperOffset=%8\n" )
                   .arg( primitiveType )
                   .arg( out.x(), 0, 'f', 3 )
                   .arg( out.y(), 0, 'f', 3 )
                   .arg( out.z(), 0, 'f', 3 )
                   .arg( m_metadataBBoxMin.x(), 0, 'f', 3 )
                   .arg( m_metadataBBoxMin.y(), 0, 'f', 3 )
                   .arg( m_metadataBBoxMin.z(), 0, 'f', 3 )
                   .arg( rotatedUpperOffset.z(), 0, 'f', 3 )
                   .toStdWString().c_str() );
      return true;
    }

    out = corner ? m_metadataBBoxMin : m_metadataBBoxCenter;
    out.setZ( m_metadataBBoxMin.z() );
    DEBUG_LOG( QString( "[AlignTarget] source=metadata anchor=%1 pcRef=(%2,%3,%4) metadataMin=(%5,%6,%7) metadataCenter=(%8,%9,%10)\n" )
                 .arg( corner ? QStringLiteral( "corner" ) : QStringLiteral( "base-center" ) )
                 .arg( out.x(), 0, 'f', 2 ).arg( out.y(), 0, 'f', 2 ).arg( out.z(), 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.x(), 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.y(), 0, 'f', 2 )
                 .arg( m_metadataBBoxMin.z(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.x(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.y(), 0, 'f', 2 )
                 .arg( m_metadataBBoxCenter.z(), 0, 'f', 2 )
                 .toStdWString().c_str() );
    return true;
  }
  return false;
}

void ParamModelerDock::stopManualTranslate3D()
{
  if ( m_manualTranslate3DTool )
  {
    m_manualTranslate3DTool->picked = {};
    m_manualTranslate3DTool->stopped = {};
    if ( m_manualTranslate3DCanvas && m_manualTranslate3DCanvas->mapTool() == m_manualTranslate3DTool )
      m_manualTranslate3DCanvas->setMapTool( m_previous3DMapTool.data() );
    delete m_manualTranslate3DTool.data();
  }
  m_manualTranslate3DCanvas.clear();
  m_previous3DMapTool.clear();
  if ( m_manualTranslate3DBtn )
    m_manualTranslate3DBtn->setText( tr( "Align in 3D" ) );
}

void ParamModelerDock::startManualTranslate3D()
{
  startTranslate3D( false );
}

void ParamModelerDock::startTranslate3D( bool fitCorner )
{
  stopFineTune3D();
  if ( m_manualTranslate3DTool )
  {
    stopManualTranslate3D();
    return;
  }
  auto *layer = qobject_cast<QgsVectorLayer *>( m_pointCloudLayer.data() );
  if ( !mIface || !layer || layer->featureCount() <= 0 )
  {
    QMessageBox::warning( this, tr( "3D align" ), tr( "Load a point cloud into the 3D view first." ) );
    return;
  }
  if ( !m_realtimeModelLoaded ) onLoadToQGIS3D( false );
  const auto canvases = mIface->mapCanvases3D();
  // Match ensureRealtimePreviewCanvas(): first initialized 3D canvas.
  Qgs3DMapCanvas *canvas = nullptr;
  for ( Qgs3DMapCanvas *candidate : canvases )
  {
    if ( candidate && candidate->scene() ) { canvas = candidate; break; }
  }
  if ( !m_realtimeModelLoaded || !canvas || !canvas->scene() || !canvas->mapSettings() ||
       !canvas->cameraController() )
  {
    QMessageBox::warning( this, tr( "3D align" ), tr( "The model and point cloud must be loaded into a valid 3D view first." ) );
    return;
  }
  if ( canvas->mapSettings()->crs() != layer->crs() ||
       canvas->mapSettings()->sceneMode() != Qgis::SceneMode::Local )
  {
    QMessageBox::warning( this, tr( "3D align" ), tr( "3D picking requires a local scene using the point cloud's CRS." ) );
    return;
  }
  MeshData sourceMesh = BuildMesh::build( this->primitiveType(), this );
  m_manualTranslate3DLocalAnchor = QVector3D();
  if ( !anchorLocalPoint( m_manualAlign3DAnchorMode, sourceMesh, m_manualTranslate3DLocalAnchor ) )
  {
    QMessageBox::warning( this, tr( "3D align" ), tr( "The model has no valid alignment anchor." ) );
    return;
  }
  auto source = [this] {
    const QVector3D anchor = modelRotationMatrix( this ).map( m_manualTranslate3DLocalAnchor );
    return QgsPoint( poseTranslateX() + anchor.x(), poseTranslateY() + anchor.y(), poseTranslateZ() + anchor.z() );
  };
  auto *tool = new ParamModelerPick3D( canvas, layer, source );
  if ( fitCorner )
  {
    const QString type = this->primitiveType();
    if ( type != QStringLiteral( "FlatRoofHouse" ) &&
         type != QStringLiteral( "FlatTopHipRoofHouse" ) &&
         type != QStringLiteral( "LShapedHouse" ) &&
         type != QStringLiteral( "RecessedRoofHouse" ) )
    {
      delete tool;
      return;
    }
    const auto vertices = sourceMesh.vertices;
    QVector3D minimum = vertices.first(), maximum = minimum;
    for ( const QVector3D &v : vertices )
      for ( int axis = 0; axis < 3; ++axis )
      {
        minimum[axis] = std::min( minimum[axis], v[axis] );
        maximum[axis] = std::max( maximum[axis], v[axis] );
      }
    tool->enableCornerFit( std::max( 0.001, static_cast<double>( ( maximum - minimum ).length() ) * 0.15 ),
                           modelRotationMatrix( this ).mapVector( QVector3D( 0, 0, 1 ) ), window() );
  }
  m_manualTranslate3DTool = tool;
  m_manualTranslate3DCanvas = canvas;
  m_previous3DMapTool = canvas->mapTool();
  tool->stopped = [this] { stopManualTranslate3D(); };
  tool->picked = [this, source]( const QgsPoint &target ) {
    const QgsPoint from = source();
    const double tx = poseTranslateX() + target.x() - from.x();
    const double ty = poseTranslateY() + target.y() - from.y();
    const double tz = poseTranslateZ() + target.z() - from.z();
    if ( tx < ui->spinBoxTX->minimum() || tx > ui->spinBoxTX->maximum() ||
         ty < ui->spinBoxTY->minimum() || ty > ui->spinBoxTY->maximum() ||
         tz < ui->spinBoxTZ->minimum() || tz > ui->spinBoxTZ->maximum() )
    {
      stopManualTranslate3D();
      QMessageBox::warning( this, tr( "3D align" ), tr( "Target exceeds the model translation range." ) );
      return;
    }
    setPoseTranslate( tx, ty, tz );
    enableAnchorLock( m_manualAlign3DAnchorMode,
                      QVector3D( static_cast<float>( target.x() ),
                                 static_cast<float>( target.y() ),
                                 static_cast<float>( target.z() ) ) );
    const QString message = QStringLiteral( "[ManualAlign3D] source=(%1,%2,%3) target=(%4,%5,%6) translation=(%7,%8,%9)" )
      .arg( from.x(), 0, 'f', 3 ).arg( from.y(), 0, 'f', 3 ).arg( from.z(), 0, 'f', 3 )
      .arg( target.x(), 0, 'f', 3 ).arg( target.y(), 0, 'f', 3 ).arg( target.z(), 0, 'f', 3 )
      .arg( poseTranslateX(), 0, 'f', 3 ).arg( poseTranslateY(), 0, 'f', 3 ).arg( poseTranslateZ(), 0, 'f', 3 );
    QgsMessageLog::logMessage( message, QStringLiteral( "ParamModeler" ), Qgis::MessageLevel::Info, false );
    DEBUG_LOG( QString( message + QLatin1Char( '\n' ) ).toStdWString().c_str() );
    stopManualTranslate3D();
    onUpdatePreview();
  };
  connect( tool, &QObject::destroyed, this, [this] {
    if ( m_manualTranslate3DBtn )
      m_manualTranslate3DBtn->setText( tr( "Align in 3D" ) );
  } );
  canvas->setMapTool( tool );
  canvas->requestActivate();
  m_manualTranslate3DBtn->setText( tr( "Cancel 3D" ) );
}

bool ParamModelerDock::loadPointCloudToQGIS3D( const QString &filePath, bool showMessage )
{
  resetFitEvaluation();
  m_evaluationCloudAvailable = false;
  m_hasDisplayCloudBBox = false;
  m_displayCloudSourcePath.clear();
  m_displayCloudWasRestored = false;
  m_displayCloudRestoreCenter = QVector3D();
  m_displayCloudRestoreScale = 1.0;
  stopManualTranslate3D();
  if ( filePath.isEmpty() )
    return false;

  QFileInfo fi( filePath );
  QString layerName = QString( "External point cloud - %1" ).arg( fi.fileName() );
  QString suffix = fi.suffix().toLower();

  DEBUG_LOG( QString( "[PointCloud] load external point cloud: %1 (suffix: %2)\n" ).arg( filePath ).arg( suffix ).toStdWString().c_str() );

  QString displayPath = filePath;
  QTemporaryFile denormalizedFile( QDir::tempPath() + QStringLiteral( "/parammodeler_displaypc_XXXXXX.txt" ) );
  QVector3D metadataCenter;
  double metadataScale = 1.0;
  const bool hasMetadata = metadataPointCloudInfoForInput( filePath, nullptr, nullptr, &metadataCenter, &metadataScale );

  // Detect buggy metadata (center ≈ 0, scale ≈ 1  →  was saved from
  // normalised coords by the old exportOccludedTXT / exportLabeledTXT).
  const bool metadataLooksBuggy = pointCloudMetadataLooksBuggy( metadataCenter, metadataScale );

  // 量"最终显示的点集"的包围盒 —— 模型对齐的目标就是它的极值/中心。
  // 显示什么就对到什么，两条路径共用同一几何，不再各算各的。
  // 注意用 robustBBoxFromPoints（分位数）而不是硬 min/max：离群点会把
  // 包围盒极值整个拉走，对齐就落不到建筑上（见该函数注释）。
  QVector3D displayMin, displayMax;
  // Replacing the old layer emits destroyed(); publish the new sample afterwards.
  QVector<QVector3D> fitCloudPoints;
  bool hasDisplayBBox = false;
  auto setDisplayBBoxFromPoints = [&]( const QVector<QVector3D> &points, const QString &source )
  {
    if ( points.isEmpty() )
      return;

    const int count = std::min( points.size(), 2048 );
    fitCloudPoints.clear();
    fitCloudPoints.reserve( count );
    for ( int i = 0; i < count; ++i )
      fitCloudPoints.append( points[static_cast<qint64>( i ) * points.size() / count] );

    QVector3D hardMin, hardMax;
    hardBBoxFromPoints( points, hardMin, hardMax );
    QVector3D fullRobustMin, fullRobustMax;
    robustBBoxFromPoints( points, fullRobustMin, fullRobustMax );
    m_evaluationCloudMin = fullRobustMin;
    m_evaluationCloudMax = fullRobustMax;

    const double fullHeight = static_cast<double>( hardMax.z() - hardMin.z() );
    const double sliceHeight = std::max( 0.5, fullHeight * 0.12 );
    const double sliceTop = static_cast<double>( hardMin.z() ) + sliceHeight;
    QVector<QVector3D> bottomSlice;
    bottomSlice.reserve( points.size() );
    for ( const QVector3D &p : points )
    {
      if ( static_cast<double>( p.z() ) <= sliceTop )
        bottomSlice.append( p );
    }

    QVector3D sliceMin, sliceMax;
    const int minSlicePoints = std::max( 50, static_cast<int>( std::ceil( points.size() * 0.05 ) ) );
    // The tower's short lower cylinder is partly occluded, while its wider
    // eave supplies a nearly complete circle. A bottom-slice bbox shifts its
    // apparent center toward the visible wall arc.
    const QString primitive = this->primitiveType();
    const bool tower = primitive == QLatin1String( "CurvedRoofRoundHouse" );
    const bool round = primitive == QLatin1String( "RoundFlatRoofHouse" ) || primitive == QLatin1String( "ConicalRoofHouse" ) ||
                       primitive == QLatin1String( "DomeRoofHouse" );
    bool useBottomSlice = !tower && !round && bottomSlice.size() >= minSlicePoints;
    QString sliceReason = tower ? QStringLiteral( "tower-full-extent" )
                                : ( useBottomSlice ? QStringLiteral( "ok" ) : QStringLiteral( "too-few-points" ) );
    if ( useBottomSlice )
    {
      robustBBoxFromPoints( bottomSlice, sliceMin, sliceMax );
      const QVector3D fullRange = fullRobustMax - fullRobustMin;
      const QVector3D sliceRange = sliceMax - sliceMin;
      const bool xReasonable = fullRange.x() <= 1e-6f || sliceRange.x() >= fullRange.x() * 0.25f;
      const bool yReasonable = fullRange.y() <= 1e-6f || sliceRange.y() >= fullRange.y() * 0.25f;
      useBottomSlice = xReasonable && yReasonable;
      if ( !useBottomSlice )
        sliceReason = QStringLiteral( "tiny-footprint" );
    }

    displayMin = useBottomSlice
      ? QVector3D( sliceMin.x(), sliceMin.y(), hardMin.z() )
      : QVector3D( fullRobustMin.x(), fullRobustMin.y(), hardMin.z() );
    displayMax = useBottomSlice
      ? QVector3D( sliceMax.x(), sliceMax.y(), fullRobustMax.z() )
      : fullRobustMax;
    if ( round || tower )
    {
      QPointF center;
      sliceReason = tower ? QStringLiteral( "tower-full-extent" ) : QStringLiteral( "round-full-extent" );
      const bool fitted = tower
        ? ParamModelerAlignmentGeometry::towerCenter( points, fullRobustMin, fullRobustMax, center )
        : ParamModelerAlignmentGeometry::roundBaseCenter( points, fullRobustMin, fullRobustMax, center );
      if ( fitted )
      {
        // Only the alignment-box center changes; evaluation keeps the measured bbox.
        const QVector3D halfSize = ( fullRobustMax - fullRobustMin ) * 0.5f;
        displayMin.setX( center.x() - halfSize.x() );
        displayMin.setY( center.y() - halfSize.y() );
        displayMax.setX( center.x() + halfSize.x() );
        displayMax.setY( center.y() + halfSize.y() );
        sliceReason = tower ? QStringLiteral( "tower-circle-center" ) : QStringLiteral( "round-wall-circle" );
      }
    }
    hasDisplayBBox = true;

    const QVector3D fullRobustShift = fullRobustMin - hardMin;
    DEBUG_LOG( QString( "[PointCloudBBox] source=%1 n=%2 hardMin=(%3,%4,%5) hardMax=(%6,%7,%8) fullRobustMin=(%9,%10,%11) fullRobustMax=(%12,%13,%14) fullMinShift=(%15,%16,%17)\n" )
                 .arg( source )
                 .arg( points.size() )
                 .arg( hardMin.x(), 0, 'f', 2 ).arg( hardMin.y(), 0, 'f', 2 ).arg( hardMin.z(), 0, 'f', 2 )
                 .arg( hardMax.x(), 0, 'f', 2 ).arg( hardMax.y(), 0, 'f', 2 ).arg( hardMax.z(), 0, 'f', 2 )
                 .arg( fullRobustMin.x(), 0, 'f', 2 ).arg( fullRobustMin.y(), 0, 'f', 2 ).arg( fullRobustMin.z(), 0, 'f', 2 )
                 .arg( fullRobustMax.x(), 0, 'f', 2 ).arg( fullRobustMax.y(), 0, 'f', 2 ).arg( fullRobustMax.z(), 0, 'f', 2 )
                 .arg( fullRobustShift.x(), 0, 'f', 2 ).arg( fullRobustShift.y(), 0, 'f', 2 ).arg( fullRobustShift.z(), 0, 'f', 2 )
                 .toStdWString().c_str() );
    DEBUG_LOG( QString( "[PointCloudFootprint] source=%1 slice=%2 n=%3/%4 z=[%5,%6] alignMin=(%7,%8,%9) alignMax=(%10,%11,%12) reason=%13\n" )
                 .arg( source )
                 .arg( useBottomSlice ? QStringLiteral( "bottom" ) : QStringLiteral( "full-coarse" ) )
                 .arg( bottomSlice.size() )
                 .arg( points.size() )
                 .arg( hardMin.z(), 0, 'f', 2 )
                 .arg( sliceTop, 0, 'f', 2 )
                 .arg( displayMin.x(), 0, 'f', 2 ).arg( displayMin.y(), 0, 'f', 2 ).arg( displayMin.z(), 0, 'f', 2 )
                 .arg( displayMax.x(), 0, 'f', 2 ).arg( displayMax.y(), 0, 'f', 2 ).arg( displayMax.z(), 0, 'f', 2 )
                 .arg( sliceReason )
                 .toStdWString().c_str() );
  };

  if ( hasMetadata )
  {
    const PointCloud normalizedCloud = PointCloudLoader::load( filePath );
    if ( !normalizedCloud.points.isEmpty() && pointCloudLooksNormalizedForDisplay( normalizedCloud ) )
    {
      QVector3D denormCenter = metadataCenter;
      double    denormScale  = metadataScale;

      if ( metadataLooksBuggy )
      {
        // Fallback: estimate real-world centre / scale from the current
        // model mesh instead of trusting the broken metadata record.
        const QString prim = this->primitiveType();
        const MeshData mesh = BuildMesh::build( prim, this );
        if ( !mesh.isEmpty() )
        {
          QVector3D meshMin = mesh.vertices.first();
          QVector3D meshMax = mesh.vertices.first();
          for ( const QVector3D &v : mesh.vertices )
          {
            if ( v.x() < meshMin.x() ) meshMin.setX( v.x() );
            if ( v.y() < meshMin.y() ) meshMin.setY( v.y() );
            if ( v.z() < meshMin.z() ) meshMin.setZ( v.z() );
            if ( v.x() > meshMax.x() ) meshMax.setX( v.x() );
            if ( v.y() > meshMax.y() ) meshMax.setY( v.y() );
            if ( v.z() > meshMax.z() ) meshMax.setZ( v.z() );
          }
          denormCenter = ( meshMin + meshMax ) * 0.5f;
          const QVector3D meshSize = meshMax - meshMin;
          denormScale = std::max( { static_cast<double>( meshSize.x() ),
                                    static_cast<double>( meshSize.y() ),
                                    static_cast<double>( meshSize.z() ) } ) * 0.8;
          denormScale = std::max( denormScale, 1.0 );
          DEBUG_LOG( QString( "[PointCloud] buggy metadata override: using model mesh center=(%1,%2,%3) scale=%4\n" )
                       .arg( denormCenter.x(), 0, 'f', 2 )
                       .arg( denormCenter.y(), 0, 'f', 2 )
                       .arg( denormCenter.z(), 0, 'f', 2 )
                       .arg( denormScale, 0, 'f', 2 )
                       .toStdWString().c_str() );
        }
      }

      if ( denormalizedFile.open() )
      {
        QVector<QVector3D> restoredPoints;
        restoredPoints.reserve( normalizedCloud.points.size() );
        for ( const QVector3D &p : normalizedCloud.points )
        {
          QVector3D restored = p * static_cast<float>( denormScale ) + denormCenter;
          if ( restored.z() < 0.0f )
            restored.setZ( 0.0f );
          restoredPoints.append( restored );
        }

        // 稳健 bbox：离群点不能主导对齐目标（见 robustBBoxFromPoints）
        setDisplayBBoxFromPoints( restoredPoints, QStringLiteral( "restored" ) );
        m_displayCloudWasRestored = true;
        m_displayCloudRestoreCenter = denormCenter;
        m_displayCloudRestoreScale = denormScale;

        QTextStream out( &denormalizedFile );
        for ( const QVector3D &p : restoredPoints )
          out << p.x() << ' ' << p.y() << ' ' << p.z() << '\n';
        out.flush();
        denormalizedFile.flush();
        displayPath = denormalizedFile.fileName();
        DEBUG_LOG( QString( "[PointCloud] display point cloud restored from DL normalization: %1\n" ).arg( displayPath ).toStdWString().c_str() );
      }
    }
    else if ( !normalizedCloud.points.isEmpty() )
    {
      DEBUG_LOG( QString( "[PointCloud] metadata matched, input appears already in display scale: %1\n" ).arg( filePath ).toStdWString().c_str() );
      setDisplayBBoxFromPoints( normalizedCloud.points, QStringLiteral( "display-scale" ) );
    }
  }

  // 到这里还没量到 bbox（无 metadata / 坏记录且没走还原分支）→ 显示的就是文件本身，直接读它
  if ( !hasDisplayBBox )
  {
    const PointCloud asIs = PointCloudLoader::load( displayPath );
    setDisplayBBoxFromPoints( asIs.points, QStringLiteral( "as-is" ) );
  }

  if ( hasDisplayBBox )
  {
    m_displayCloudBBoxMin    = displayMin;
    m_displayCloudBBoxCenter = ( displayMin + displayMax ) * 0.5f;
    m_hasDisplayCloudBBox    = true;
    m_displayCloudSourcePath = filePath;
    DEBUG_LOG( QString( "[PointCloud] align bbox min=(%1,%2,%3) center=(%4,%5,%6) → align target\n" )
                 .arg( m_displayCloudBBoxMin.x(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxMin.y(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxMin.z(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.x(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.y(), 0, 'f', 2 )
                 .arg( m_displayCloudBBoxCenter.z(), 0, 'f', 2 )
                 .toStdWString().c_str() );
  }
  else
  {
    m_hasDisplayCloudBBox = false;
    m_displayCloudSourcePath.clear();
  }

  QString errorMessage;
  QgsMapLayer *loadedLayer = ParamModelerScene3D::loadExternalPointCloud(
    mIface, displayPath, layerName, this, &errorMessage, m_displayFitPoints
  );
  if ( !loadedLayer )
  {
    resetFitEvaluation();
    m_hasDisplayCloudBBox = false;
    m_displayCloudSourcePath.clear();
    m_displayCloudWasRestored = false;
    if ( showMessage )
      QMessageBox::warning( this, tr( "Load failed" ), errorMessage );
    return false;
  }

  m_pointCloudLayer = loadedLayer;
  m_fitCloudPoints.swap( fitCloudPoints );
  m_evaluationCloudAvailable = hasDisplayBBox;
  connect( loadedLayer, &QObject::destroyed, this, [this] {
    if ( !m_pointCloudLayer )
      resetFitEvaluation();
  } );
  scheduleFitEvaluation();

  if ( showMessage )
    QMessageBox::information( this, tr( "Load succeeded" ), tr( "Point cloud loaded successfully.\nLayer: %1\n\nYou can view and adjust it in the 3D scene." ).arg( layerName ) );
  DEBUG_LOG( QString( "[PointCloud] load success, layer: %1\n" ).arg( layerName ).toStdWString().c_str() );
  return true;
}


void ParamModelerDock::resetFitEvaluation()
{
  m_fitCloudPoints.clear();
  m_displayFitPoints.clear();
  m_fitBaseline.clear();
  clearAutoFineTuneHistory();
  if ( m_fitTimer )
    m_fitTimer->stop();
  ParamModelerScene3D::setFitMetricText( mIface, QString() );
  ParamModelerScene3D::setPointCloudFitColors( m_pointCloudLayer );
  updateFaceFitView( {}, {} );
  if ( m_fitDetailsLabel ) m_fitDetailsLabel->setText( tr( "Load a model and point cloud to evaluate." ) );
}

using FaceFitControls = std::array<QDoubleSpinBox *, 3>;
using ParamModelerFaceFit::ProfileType;
using ParamModelerFaceFit::profileType;

static QVector<QDoubleSpinBox *> faceFitProfileControls( ProfileType type, Ui::ParamModelerDock *ui )
{
  switch ( type )
  {
    case ProfileType::Cylinder:
      return { ui->spinBoxCylRadius, ui->spinBoxCylHeight };
    case ProfileType::Cone:
      return { ui->spinBoxConeCylRadius, ui->spinBoxConeCylCylHeight, ui->spinBoxConeCylConeHeight };
    case ProfileType::Barrel:
      return { ui->spinBoxHCRLength, ui->spinBoxHCRWidth, ui->spinBoxHCRHeightWall };
    case ProfileType::Dome:
      return { ui->spinBoxCylHemiRadius, ui->spinBoxCylHemiHeight, ui->spinBoxCylHemiDomeHeight, ui->spinBoxCylHemiBulge };
    case ProfileType::Tower:
      return { ui->spinBoxFTBaseRadius, ui->spinBoxFTBodyHeight, ui->spinBoxFTEaveRadius, ui->spinBoxFTEaveThickness,
               ui->spinBoxFTMiddleHeight, ui->spinBoxFTMiddleTopRadius, ui->spinBoxFTMiddleRise, ui->spinBoxFTConeHeight };
    case ProfileType::AngledGable:
      return { ui->spinBoxTGLength1, ui->spinBoxTGLength2, ui->spinBoxTGWidth, ui->spinBoxTGHeightWall,
               ui->spinBoxTGRoofHeight, ui->spinBoxTGAngle, ui->spinBoxTGRidgeRatio };
    case ProfileType::None:
      return {};
  }
  return {};
}

static FaceFitControls faceFitControls( const QString &primitive, Ui::ParamModelerDock *ui )
{
  if ( primitive == QLatin1String( "FlatRoofHouse" ) )
    return { ui->spinBoxCLength, ui->spinBoxCWidth, ui->spinBoxCHeight };
  if ( primitive == QLatin1String( "LShapedHouse" ) )
    return { ui->spinBoxLTotalLength, ui->spinBoxLTotalWidth, ui->spinBoxLHeight };
  if ( primitive == QLatin1String( "RecessedRoofHouse" ) )
    return { ui->spinBoxICLength, ui->spinBoxICWidth, ui->spinBoxICHeight };
  if ( primitive == QLatin1String( "GableRoofHouse" ) )
    return { ui->spinBoxGRLength, ui->spinBoxGRWidth, ui->spinBoxGRHeightWall };
  if ( primitive == QLatin1String( "PyramidalRoofHouse" ) )
    return { ui->spinBoxPRLength, ui->spinBoxPRWidth, ui->spinBoxPRHeightWall };
  if ( primitive == QLatin1String( "FlatTopHipRoofHouse" ) )
    return { ui->spinBoxTPRBottomLength, ui->spinBoxTPRBottomWidth, ui->spinBoxTPRHeightWall };
  if ( primitive == QLatin1String( "ShortRidgeHipRoofHouse" ) )
    return { ui->spinBoxAGHLength, ui->spinBoxAGHWidth, ui->spinBoxAGHHeightWall };
  return {};
}

struct FaceFitState
{
  QString primitive;
  std::array<double, 3> dimensions;
  std::array<double, 3> translation;
  std::array<double, 3> rotation;
  double wallFraction;
  double ridgeFraction;
  QSizeF roofTop;
  QPointF roofTopPosition;
  QPointF notch;
  double recessDepth;
  QVector<double> profileParameters;

  bool operator==( const FaceFitState &other ) const
  {
    return primitive == other.primitive && dimensions == other.dimensions && translation == other.translation &&
           rotation == other.rotation && wallFraction == other.wallFraction && ridgeFraction == other.ridgeFraction &&
           roofTop == other.roofTop && roofTopPosition == other.roofTopPosition && notch == other.notch &&
           recessDepth == other.recessDepth && profileParameters == other.profileParameters;
  }
};

static QDoubleSpinBox *faceFitWallRatio( const QString &primitive, Ui::ParamModelerDock *ui )
{
  if ( primitive == QLatin1String( "GableRoofHouse" ) ) return ui->spinBoxGRHeightRoof;
  if ( primitive == QLatin1String( "PyramidalRoofHouse" ) ) return ui->spinBoxPRHeightRoof;
  if ( primitive == QLatin1String( "FlatTopHipRoofHouse" ) ) return ui->spinBoxTPRHeightRoof;
  if ( primitive == QLatin1String( "ShortRidgeHipRoofHouse" ) ) return ui->spinBoxAGHRoofHeight;
  return nullptr;
}

static double boundedFaceFitValue( const QDoubleSpinBox *spin, double requested, double minimum, double maximum )
{
  const double units = std::pow( 10.0, spin->decimals() );
  minimum = std::ceil( std::max( minimum, spin->minimum() ) * units - 1e-8 ) / units;
  maximum = std::floor( std::min( maximum, spin->maximum() ) * units + 1e-8 ) / units;
  return minimum <= maximum ? std::clamp( std::round( requested * units ) / units, minimum, maximum ) : spin->value();
}

static MeshData faceFitProfileMesh( ProfileType type, const QVector<double> &v )
{
  switch ( type )
  {
    case ProfileType::Cylinder: return BuildMesh::buildCylinder( CylinderParams{ v[0], v[1] } );
    case ProfileType::Cone: return BuildMesh::buildConeCylinder( ConeCylinderParams{ v[0], v[1] * v[2], v[1] * ( 1 - v[2] ) } );
    case ProfileType::Dome: return BuildMesh::buildCylinderHemisphere( CylinderHemisphereParams{ v[0], v[1] * v[2], v[1] * ( 1 - v[2] ), v[3] } );
    case ProfileType::Barrel: return BuildMesh::buildHalfCylinderRoof( HalfCylinderRoofParams{ v[0], v[1], v[2] } );
    case ProfileType::AngledGable:
      return BuildMesh::buildTwoGableHouses( TwoGableHousesParams{ v[0], v[1], v[2], v[3] * v[4], v[3] * ( 1 - v[4] ), v[5], v[6] } );
    case ProfileType::Tower:
    {
      using namespace ParamModelerFaceFit;
      return BuildMesh::buildFourStageRoundTower( FourStageRoundTowerParams{ v[BodyRadius], v[BodyHeight] + v[EaveThickness],
        v[CurvedHeight], v[TopRadius], v[CurvedRise], v[ConeHeight], v[EaveRadius], v[EaveThickness] } );
    }
    case ProfileType::None: return {};
  }
  return {};
}

static FaceFitState faceFitState( const ParamModelerDock *dock, Ui::ParamModelerDock *ui, const FaceFitControls &controls )
{
  const QString primitive = dock->primitiveType();
  if ( !controls[0] )
  {
    FaceFitState state{};
    state.primitive = primitive;
    state.translation = { dock->poseTranslateX(), dock->poseTranslateY(), dock->poseTranslateZ() };
    state.rotation = { dock->poseRotateX(), dock->poseRotateY(), dock->poseRotateZ() };
    for ( const auto *spin : faceFitProfileControls( profileType( primitive ), ui ) )
      state.profileParameters.append( spin->value() );
    return state;
  }
  const bool gable = primitive == QLatin1String( "GableRoofHouse" );
  const bool shortRidge = primitive == QLatin1String( "ShortRidgeHipRoofHouse" );
  const bool flatHip = primitive == QLatin1String( "FlatTopHipRoofHouse" );
  const bool recessed = primitive == QLatin1String( "RecessedRoofHouse" );
  const auto *ratio = faceFitWallRatio( primitive, ui );
  return { primitive, { controls[0]->value(), controls[1]->value(), controls[2]->value() },
           { dock->poseTranslateX(), dock->poseTranslateY(), dock->poseTranslateZ() },
           { dock->poseRotateX(), dock->poseRotateY(), dock->poseRotateZ() },
           ratio ? std::clamp( ratio->value(), 0.05, 0.95 ) : 1.0,
           gable ? std::clamp( dock->gabledRoofRidgeRatio(), 0.2, 0.8 ) : shortRidge ? dock->aghRidgeRatio() : 0.5,
           recessed ? QSizeF( dock->icInnerLength(), dock->icInnerWidth() ) :
           flatHip ? QSizeF( dock->tpTopLength(), dock->tpTopWidth() ) : QSizeF( shortRidge ? dock->aghRidgeLength() : 0, 0 ),
           recessed ? QPointF( ui->spinBoxICOffsetX->value(), ui->spinBoxICOffsetY->value() ) :
           flatHip ? dock->tpTopPosition() : QPointF( shortRidge ? dock->aghRidgePositionX() : 0.5, 0.5 ),
           primitive == QLatin1String( "LShapedHouse" ) ? QPointF( dock->LWingRatio(), dock->LWingWidthRatio() ) : QPointF(),
           recessed ? dock->icInnerHeight() : 0.0, {} };
}

static double faceFitTopRotation( const QMatrix4x4 &localToCamera )
{
  // In the 2D scene +Y is down. Use the 3D camera's screen-right direction in model XY.
  const auto right = localToCamera.row( 0 );
  const auto up = localToCamera.row( 1 );
  const double radians = std::hypot( right.x(), right.y() ) > 1e-6
                         ? std::atan2( right.y(), right.x() )
                         : std::atan2( -up.x(), up.y() );
  return radians * 180.0 / std::acos( -1.0 );
}

static Qgs3DMapCanvas *faceFitCanvas( QgisInterface *iface )
{
  if ( iface )
    for ( Qgs3DMapCanvas *canvas : iface->mapCanvases3D() )
      if ( canvas && canvas->scene() ) return canvas;
  return nullptr;
}

static double currentFaceFitTopRotation( QgisInterface *iface, const ParamModelerDock *dock )
{
  auto *canvas = faceFitCanvas( iface );
  if ( !canvas || !canvas->cameraController() ) return 0;
  return faceFitTopRotation( canvas->cameraController()->camera()->viewMatrix() * modelRotationMatrix( dock ) );
}

class ParamModelerFaceFitView : public QGraphicsView
{
public:
  enum class ResizeTarget { Outline, Wall, RoofTop, RidgeShift, InnerShift, Notch, RecessDepth, SectionRidge };
  std::function<void( const QRectF &, Qt::Edges, int, std::optional<double>, ResizeTarget, bool )> resizeOutline;
  std::function<void( int, double, int, bool, bool )> resizeProfile;

  explicit ParamModelerFaceFitView( QAction *undoAction, QLabel *towerRadiusValue, QWidget *parent )
    : QGraphicsView( parent ), m_undoAction( undoAction ), m_towerRadiusValue( towerRadiusValue )
  {
    setScene( new QGraphicsScene( this ) );
    setBackgroundBrush( Qt::white );
    setDragMode( ScrollHandDrag );
    setTransformationAnchor( AnchorUnderMouse );
    viewport()->setMouseTracking( true );
  }

  void syncResizeHistory( const FaceFitState &current )
  {
    if ( !m_resizeHistory.isEmpty() && !( current == m_lastResize ) ) clearResizeHistory();
  }

  void recordResize( const FaceFitState &before, const FaceFitState &after )
  {
    if ( before == after ) return;
    syncResizeHistory( before );
    m_resizeHistory.append( before );
    m_lastResize = after;
    m_undoAction->setEnabled( true );
  }

  bool undoResize( const FaceFitState &current, FaceFitState &previous )
  {
    syncResizeHistory( current );
    if ( m_resizeHistory.isEmpty() ) return false;
    previous = m_resizeHistory.takeLast();
    m_lastResize = previous;
    m_undoAction->setEnabled( !m_resizeHistory.isEmpty() );
    m_dragEdges = {};
    m_dragWallFraction.reset();
    m_profileDrag = -1;
    m_profilePreview = {};
    updateRadiusValue();
    showResizeLimit( {} );
    return true;
  }

  int selectedSide( const QString &primitive, int face ) const
  {
    return m_roofType == primitive && m_face == face ? m_side : -1;
  }

  bool hasFaceSample( const QString &primitive, int face, double band ) const
  {
    return m_faceBaseline && m_roofType == primitive && m_face == face && m_sampleBand == band;
  }

  void clearFaceSample()
  {
    m_faceIndices.clear();
    m_faceSample.clear();
    m_faceBaseline.reset();
  }

  void setFaceSample( QVector<int> indices, const QVector<QVector3D> &cloud, double band,
                      const MeshData &mesh, const QMatrix4x4 &pose )
  {
    m_faceIndices = std::move( indices );
    const int count = std::min( m_faceIndices.size(), 2048 );
    m_faceSample.reserve( count );
    for ( int i = 0; i < count; ++i )
      m_faceSample.append( cloud[m_faceIndices[static_cast<qint64>( i ) * m_faceIndices.size() / count]] );
    m_sampleBand = band;
    m_faceBaseline = std::make_unique<ParamModelerFit::Baseline>( mesh, m_faceSample, pose );
  }

  const QVector<int> &faceIndices() const { return m_faceIndices; }
  const QVector<QVector3D> &faceSample() const { return m_faceSample; }
  const ParamModelerFit::Metrics &initialFaceMetrics( double tolerance ) const
  {
    return m_faceBaseline->metrics( tolerance );
  }

  void setProjection( const QRectF &outline,
                      std::array<QVector<QPointF>, ParamModelerScene3D::kFitGradientStopCount> bucketedPoints = {},
                      const QString &roofType = {}, int face = 0, double ridgeFraction = 0.5,
                      double wallFraction = 1.0, int side = -1, double minWallFraction = 1.0, double maxWallFraction = 1.0,
                      const QSizeF &roofTop = QSizeF( 0, 0 ), const QPointF &roofTopPosition = QPointF( 0.5, 0.5 ),
                      const QPointF &notch = {}, ParamModelerFaceFit::ProfileProjection profile = {} )
  {
    if ( outline.isEmpty() )
    {
      clearResizeHistory();
      clearFaceSample();
    }
    const bool first = m_outline.isEmpty();
    if ( outline != m_outline || roofType != m_roofType || face != m_face || side != m_side ||
         roofTop != m_roofTop || roofTopPosition != m_roofTopPosition || notch != m_notch ||
         ridgeFraction != m_ridgeFraction || wallFraction != m_wallFraction || profile.outline != m_profile.outline ||
         profile.measuredRadius != m_profile.measuredRadius )
    {
      m_dragEdges = {};
      m_dragWallFraction.reset();
      m_profileDrag = -1;
      m_profilePreview = {};
      m_hoverEdges = {};
      m_profileHover = -1;
    }
    if ( roofType != m_roofType || face != m_face )
    {
      viewport()->setToolTip( {} );
      m_wheelProfile = -1;
      m_wheelDelta = 0;
    }
    m_outline = outline;
    m_roofType = roofType;
    m_face = face;
    m_side = side;
    m_ridgeFraction = ridgeFraction;
    m_wallFraction = wallFraction;
    m_minWallFraction = minWallFraction;
    m_maxWallFraction = maxWallFraction;
    m_roofTop = roofTop;
    m_roofTopPosition = roofTopPosition;
    m_notch = notch;
    m_profile = std::move( profile );
    updateRadiusValue();
    m_bucketedPoints = std::move( bucketedPoints );
    const double pad = std::max( 0.5, 0.15 * std::max( outline.width(), outline.height() ) );
    m_focus = outline.adjusted( -pad, -pad, pad, pad );
    QRectF bounds = m_focus;
    for ( const auto &points : m_bucketedPoints )
      for ( const auto &point : points )
        bounds |= QRectF( point.x() - pad, point.y() - pad, 2 * pad, 2 * pad );
    if ( m_profile.measuredRadius )
    {
      // Zoom to the active circle and its measured points, even if they lie outside it.
      double extent = *m_profile.measuredRadius;
      for ( const auto &points : m_bucketedPoints )
        for ( const auto &point : points )
          extent = std::max( extent, std::hypot( point.x(), point.y() ) );
      extent *= 1.18;
      m_focus = QRectF( -extent, -extent, 2 * extent, 2 * extent );
      bounds |= m_focus;
    }
    setSceneRect( bounds );
    if ( first && !outline.isEmpty() ) fitOutline();
    viewport()->update();
  }

  void fitOutline()
  {
    m_dragEdges = {};
    m_dragWallFraction.reset();
    m_profileDrag = -1;
    m_profilePreview = {};
    m_hoverEdges = {};
    m_profileHover = -1;
    m_wheelProfile = -1;
    m_wheelDelta = 0;
    updateRadiusValue();
    showResizeLimit( {} );
    if ( !m_outline.isEmpty() )
    {
      QTransform transform;
      transform.rotate( m_viewRotation );
      const QRectF bounds = transform.mapRect( m_focus );
      const double scale = std::min( std::max( 1, viewport()->width() - 4 ) / bounds.width(),
                                     std::max( 1, viewport()->height() - 4 ) / bounds.height() );
      transform.scale( scale, scale );
      setTransform( transform );
      centerOn( m_focus.center() );
    }
    viewport()->update();
  }

  void setViewRotation( double degrees )
  {
    if ( std::abs( std::remainder( degrees - m_viewRotation, 360.0 ) ) < 1e-6 ) return;
    m_viewRotation = degrees;
    fitOutline();
  }

  void showResizeLimit( const QString &message )
  {
    if ( message == m_resizeLimit ) return;
    m_resizeLimit = message;
    if ( message.isEmpty() ) QToolTip::hideText();
    else QToolTip::showText( viewport()->mapToGlobal( QPoint( 12, 12 ) ), message, viewport() );
  }

  void setProfilePreview( ParamModelerFaceFit::ProfileProjection projection, const QPointF &offset )
  {
    m_profilePreview = std::move( projection );
    m_profileOffset = offset;
    updateRadiusValue();
    viewport()->update();
  }

  void setOutlinePreview( const FaceFitState &state, const QVector3D &originShift )
  {
    const int horizontal = m_face == 2 ? 1 : 0;
    const int vertical = m_face == 0 ? 1 : 2;
    if ( m_dragTarget == ResizeTarget::Outline )
      m_dragOutline = QRectF( originShift[horizontal], -originShift[vertical] - state.dimensions[vertical],
                             state.dimensions[horizontal], state.dimensions[vertical] );
    else if ( m_dragTarget == ResizeTarget::Wall )
      m_dragWallFraction = state.wallFraction;
    else if ( m_dragTarget == ResizeTarget::RecessDepth )
      m_dragWallFraction = 1 - state.recessDepth / state.dimensions[2];
    else if ( m_dragTarget == ResizeTarget::Notch )
      m_dragOutline = notchRect( m_outline, state.notch );
    else if ( m_dragTarget == ResizeTarget::SectionRidge )
      m_dragOutline.moveTopLeft( QPointF( state.dimensions[1] * state.ridgeFraction, -state.dimensions[2] ) );
    else
    {
      const QPointF position = m_dragTarget == ResizeTarget::RidgeShift || isShortRidge()
        ? QPointF( state.roofTopPosition.x(), state.ridgeFraction ) : state.roofTopPosition;
      const QSizeF size = m_dragTarget == ResizeTarget::RidgeShift ? QSizeF( m_outline.width(), 0 ) : state.roofTop;
      m_dragOutline = roofTopRect( m_outline, size, position );
    }
    viewport()->update();
  }

protected:
  void leaveEvent( QEvent *event ) override
  {
    m_hoverEdges = {};
    m_profileHover = -1;
    viewport()->update();
    QGraphicsView::leaveEvent( event );
  }
  void mousePressEvent( QMouseEvent *event ) override
  {
    if ( event->button() == Qt::LeftButton )
    {
      m_profileDrag = profileHandleAt( event->pos() );
      if ( m_profileDrag >= 0 )
      {
        m_dragStart = event->pos();
        m_profilePreview = {};
        showResizeLimit( {} );
        viewport()->setCursor( Qt::ClosedHandCursor );
        event->accept();
        return;
      }
      m_dragEdges = resizeHandleAt( event->pos(), m_dragTarget, event->modifiers() );
      if ( m_dragEdges )
      {
        if ( m_dragTarget == ResizeTarget::Wall || m_dragTarget == ResizeTarget::RecessDepth )
          m_dragWallFraction = m_wallFraction;
        m_dragStart = event->pos();
        m_dragOutline = resizeRect( m_dragTarget );
        showResizeLimit( {} );
        event->accept();
        return;
      }
    }
    QGraphicsView::mousePressEvent( event );
  }

  void mouseMoveEvent( QMouseEvent *event ) override
  {
    if ( m_profileDrag >= 0 )
    {
      requestProfileResize( event->pos(), true );
      event->accept();
      return;
    }
    if ( m_dragEdges )
    {
      requestOutlineResize( event->pos(), true );
      event->accept();
      return;
    }
    QGraphicsView::mouseMoveEvent( event );
    if ( event->buttons() ) return;
    showResizeLimit( {} );
    if ( !m_profile.outline.isEmpty() )
    {
      updateProfileHover( event->pos() );
      return;
    }
    ResizeTarget target;
    const auto edges = resizeHandleAt( event->pos(), target, event->modifiers() );
    m_hoverEdges = edges;
    m_hoverTarget = target;
    viewport()->update();
    if ( target == ResizeTarget::InnerShift || target == ResizeTarget::SectionRidge )
    {
      viewport()->setCursor( Qt::SizeAllCursor );
      return;
    }
    const bool horizontal = bool( edges & ( Qt::LeftEdge | Qt::RightEdge ) );
    const bool vertical = bool( edges & ( Qt::TopEdge | Qt::BottomEdge ) );
    if ( horizontal || vertical )
    {
      const double x = horizontal ? 1 : 0;
      const double y = vertical ? ( horizontal && edges.testFlag( Qt::LeftEdge ) != edges.testFlag( Qt::TopEdge ) ? -1 : 1 ) : 0;
      const QPointF screen = transform().map( QPointF( x, y ) );
      const int orientation = qRound( std::atan2( screen.y(), screen.x() ) * 4 / std::acos( -1.0 ) );
      const Qt::CursorShape cursors[] = { Qt::SizeHorCursor, Qt::SizeFDiagCursor, Qt::SizeVerCursor, Qt::SizeBDiagCursor };
      viewport()->setCursor( cursors[( orientation + 4 ) % 4] );
    }
    else
      viewport()->unsetCursor();
  }

  void mouseReleaseEvent( QMouseEvent *event ) override
  {
    if ( m_profileDrag >= 0 && event->button() == Qt::LeftButton )
    {
      requestProfileResize( event->pos(), false );
      m_profileDrag = -1;
      m_profilePreview = {};
      updateRadiusValue();
      updateProfileHover( event->pos() );
      viewport()->update();
      event->accept();
      return;
    }
    if ( m_dragEdges && event->button() == Qt::LeftButton )
    {
      requestOutlineResize( event->pos(), false );
      m_dragEdges = {};
      m_dragWallFraction.reset();
      m_hoverEdges = {};
      viewport()->update();
      event->accept();
      return;
    }
    QGraphicsView::mouseReleaseEvent( event );
  }

  void wheelEvent( QWheelEvent *event ) override
  {
    if ( m_dragEdges || m_profileDrag >= 0 ) { event->accept(); return; }
    if ( m_outline.isEmpty() || event->angleDelta().y() == 0 )
    {
      QGraphicsView::wheelEvent( event );
      return;
    }
    const int handle = profileHandleAt( event->position().toPoint() );
    if ( handle >= 0 && resizeProfile )
    {
      const auto control = m_profile.handles[handle];
      if ( handle != m_wheelProfile ) m_wheelDelta = 0;
      m_wheelProfile = handle;
      m_wheelDelta += event->angleDelta().y();
      const int steps = m_wheelDelta / 120;
      m_wheelDelta %= 120;
      if ( steps ) resizeProfile( control.parameter, 0, steps, control.movesMinimum, false );
      event->accept();
      return;
    }
    m_wheelProfile = -1;
    ResizeTarget target;
    const auto edges = resizeHandleAt( event->position().toPoint(), target, event->modifiers() );
    if ( edges && resizeOutline )
    {
      if ( edges != m_wheelEdges || target != m_wheelTarget ) m_wheelDelta = 0;
      m_wheelEdges = edges;
      m_wheelTarget = target;
      m_wheelDelta += event->angleDelta().y();
      const int steps = m_wheelDelta / 120;
      m_wheelDelta %= 120;
      if ( steps )
        resizeOutline( m_outline, edges, steps, std::nullopt, target, false );
      event->accept();
      return;
    }
    m_wheelDelta = 0;
    const double nextScale = viewScale() * std::pow( 1.2, event->angleDelta().y() / 120.0 );
    const double factor = std::clamp( nextScale, 1e-5, 1e6 ) / viewScale();
    scale( factor, factor );
    event->accept();
  }

  void drawForeground( QPainter *painter, const QRectF & ) override
  {
    if ( m_outline.isEmpty() ) return;
    auto drawPoints = [painter]( const QVector<QPointF> &points, const QColor &color ) {
      if ( points.isEmpty() ) return;
      QPen pen( color, 3, Qt::SolidLine, Qt::RoundCap );
      pen.setCosmetic( true );
      painter->setPen( pen );
      painter->drawPoints( points.constData(), points.size() );
    };
    for ( int b = 0; b < ParamModelerScene3D::kFitGradientStopCount; ++b )
      drawPoints( m_bucketedPoints[b], ParamModelerScene3D::pointCloudFitGradientColor( b ) );
    QPen outline( QColor( 34, 75, 151 ), 1, Qt::DashLine );
    outline.setCosmetic( true );
    painter->setPen( outline );
    painter->setBrush( Qt::NoBrush );
    if ( !m_profile.outline.isEmpty() )
    {
      const bool preview = m_profileDrag >= 0 && !m_profilePreview.outline.isEmpty();
      const auto &profile = preview ? m_profilePreview : m_profile;
      painter->save();
      if ( preview ) painter->translate( m_profileOffset );
      if ( !profile.measuredRadius ) painter->drawPath( profile.outline );
      QPen guide( profile.measuredRadius ? QColor( 163, 163, 163 ) : QColor( 115, 115, 115 ), 1, Qt::DotLine );
      guide.setCosmetic( true );
      painter->setPen( guide );
      painter->drawPath( profile.guides );
      QPen marker( QColor( 184, 95, 15, 210 ), 1.5 );
      marker.setCosmetic( true );
      painter->setPen( marker );
      const double radius = 4 / viewScale();
      if ( profile.measuredRadius )
      {
        const double measured = *profile.measuredRadius;
        painter->drawEllipse( QPointF(), measured, measured );
        marker.setStyle( Qt::DashLine );
        painter->setPen( marker );
        painter->drawLine( QLineF( QPointF(), profile.handles.first().position ) );
        marker.setStyle( Qt::SolidLine );
        painter->setPen( marker );
        painter->drawLine( QLineF( -radius, 0, radius, 0 ) );
        painter->drawLine( QLineF( 0, -radius, 0, radius ) );
      }
      for ( const auto &handle : profile.handles )
        painter->drawEllipse( handle.position, radius, radius );
      const int active = m_profileDrag >= 0 ? m_profileDrag : m_profileHover;
      if ( active >= 0 && active < profile.handles.size() )
      {
        const auto &handle = profile.handles[active];
        if ( !handle.fixedEdge.isNull() || handle.fixedEdge.p1() != QPointF() )
          drawFocusedEdge( painter, handle.fixedEdge, true );
        drawFocusedEdge( painter, handle.movingEdge.isNull() ? QLineF( handle.position, handle.position ) : handle.movingEdge, false );
      }
      painter->restore();
      return;
    }
    const bool draggingRoofTop = m_dragEdges && ( m_dragTarget == ResizeTarget::RoofTop || m_dragTarget == ResizeTarget::InnerShift );
    const bool draggingRidge = m_dragEdges && m_dragTarget == ResizeTarget::SectionRidge;
    const QRectF outlineRect = m_dragEdges && m_dragTarget == ResizeTarget::Outline ? m_dragOutline :
      draggingRidge ? QRectF( m_outline.left(), m_dragOutline.top(), m_outline.width(), m_outline.bottom() - m_dragOutline.top() ) : m_outline;
    const bool notchView = isNotchView();
    if ( notchView )
    {
      const QRectF fixedNotch = notchRect( m_outline );
      const QRectF notch = m_dragEdges && m_dragTarget == ResizeTarget::Notch ? m_dragOutline :
        QRectF( QPointF( fixedNotch.left(), outlineRect.top() ), QPointF( outlineRect.right(), fixedNotch.bottom() ) );
      const QPointF start( notch.left(), notch.top() ), end( notch.right(), notch.bottom() ), elbow = notch.bottomLeft();
      const QPointF outer[] = { start, outlineRect.topLeft(), outlineRect.bottomLeft(), outlineRect.bottomRight(), end };
      painter->drawPolyline( outer, 5 );
      QPen notchPen( QColor( 184, 95, 15, 210 ), 1.5 );
      notchPen.setCosmetic( true );
      painter->setPen( notchPen );
      const QPointF inner[] = { start, elbow, end };
      painter->drawPolyline( inner, 3 );
      const double half = 3.5 / viewScale();
      painter->drawRect( QRectF( elbow - QPointF( half, half ), QSizeF( 2 * half, 2 * half ) ) );
      painter->setPen( outline );
    }
    else
      painter->drawRect( outlineRect );
    const QPointF corners[] = { outlineRect.topLeft(), outlineRect.topRight(),
                                outlineRect.bottomLeft(), outlineRect.bottomRight() };
    const bool gable = m_roofType == QLatin1String( "GableRoofHouse" );
    const bool pyramid = m_roofType == QLatin1String( "PyramidalRoofHouse" );
    const bool editableRoof = hasRoofTopHandle();
    if ( m_face == 0 && gable )
    {
      const double y = outlineRect.bottom() - m_ridgeFraction * outlineRect.height();
      const double ridgeY = m_dragEdges && m_dragTarget == ResizeTarget::RidgeShift ? m_dragOutline.top() : y;
      QPen ridge( QColor( 184, 95, 15, 210 ), 1.5 );
      ridge.setCosmetic( true );
      painter->setPen( ridge );
      painter->drawLine( QPointF( outlineRect.left(), ridgeY ), QPointF( outlineRect.right(), ridgeY ) );
    }
    else if ( ( m_face == 0 && pyramid ) || editableRoof )
    {
      const QRectF platform = draggingRoofTop ? m_dragOutline : roofTopRect( hasFixedInset() ? m_outline : outlineRect );
      if ( !isRecessed() )
      {
        painter->drawLine( corners[0], platform.topLeft() );
        painter->drawLine( corners[1], platform.topRight() );
        painter->drawLine( corners[2], platform.bottomLeft() );
        painter->drawLine( corners[3], platform.bottomRight() );
      }
      if ( editableRoof )
      {
        QPen roofPen( QColor( 184, 95, 15, 210 ), 1.5 );
        roofPen.setCosmetic( true );
        painter->setPen( roofPen );
        if ( isShortRidge() )
        {
          painter->drawLine( platform.topLeft(), platform.topRight() );
          const double radius = 3.5 / viewScale();
          painter->drawEllipse( platform.topLeft(), radius, radius );
          painter->drawEllipse( platform.topRight(), radius, radius );
        }
        else
        {
          painter->drawRect( platform );
          const double radius = 3.5 / viewScale();
          painter->drawEllipse( platform.center(), radius, radius );
        }
      }
    }
    else if ( isRecessed() && m_face != 0 )
    {
      const auto opening = sideOpening( m_outline );
      const double floor = wallHandlePosition( outlineRect ).y();
      const QPointF section[] = { QPointF( opening.x(), outlineRect.top() ), QPointF( opening.x(), floor ),
                                  QPointF( opening.y(), floor ), QPointF( opening.y(), outlineRect.top() ) };
      QPen recessPen( QColor( 184, 95, 15, 210 ), 1, Qt::DashLine );
      recessPen.setCosmetic( true );
      painter->setPen( recessPen );
      painter->drawPolyline( section, 4 );
    }
    else if ( hasWallHandle() )
    {
      const double eave = wallHandlePosition( outlineRect ).y();
      const QPointF leftEave( outlineRect.left(), eave ), rightEave( outlineRect.right(), eave );
      painter->drawLine( leftEave, rightEave );
      outline.setStyle( Qt::SolidLine );
      painter->setPen( outline );
      if ( gable && m_face == 1 )
      {
        painter->drawRect( outlineRect );
      }
      else
      {
        const double halfTop = horizontalRoofTop() / 2;
        const double position = m_face == 2 ? m_roofTopPosition.y() : m_roofTopPosition.x();
        const double topCenter = hasFixedInset() ? ( sideOpening( m_outline ).x() + halfTop ) :
          isShortRidge() && m_face == 1 ? outlineRect.left() + position * ( outlineRect.width() - 2 * halfTop ) + halfTop :
          draggingRidge ? m_dragOutline.left() :
                          outlineRect.left() + m_ridgeFraction * outlineRect.width();
        const QPointF peak( topCenter, outlineRect.top() );
        const QPointF profile[] = { leftEave, peak - QPointF( halfTop, 0 ), peak + QPointF( halfTop, 0 ),
                                    rightEave, outlineRect.bottomRight(),
                                    outlineRect.bottomLeft(), leftEave };
        painter->drawPolyline( profile, 7 );
      }
    }
    QColor handleColor = outline.color();
    handleColor.setAlpha( 150 );
    QPen handles( handleColor, 1 );
    handles.setCosmetic( true );
    painter->setPen( handles );
    const double halfSize = 3.5 / viewScale();
    for ( const QPointF &corner : corners )
      if ( !notchView || corner != outlineRect.topRight() )
        painter->drawRect( QRectF( corner - QPointF( halfSize, halfSize ), QSizeF( 2 * halfSize, 2 * halfSize ) ) );
    if ( hasWallHandle() )
    {
      QPen wallPen( QColor( 184, 95, 15, 210 ), 2 );
      wallPen.setCosmetic( true );
      painter->setPen( wallPen );
      painter->drawEllipse( wallHandlePosition( outlineRect ), 1.4 * halfSize, 1.4 * halfSize );
      if ( gable && m_face == 2 )
      {
        const QPointF ridgePeak = draggingRidge ? m_dragOutline.topLeft() : resizeRect( ResizeTarget::SectionRidge ).topLeft();
        painter->drawEllipse( ridgePeak, 1.4 * halfSize, 1.4 * halfSize );
      }
    }
    drawOutlineFocus( painter );
  }

private:
  void updateRadiusValue()
  {
    const auto value = m_profilePreview.measuredRadius ? m_profilePreview.measuredRadius : m_profile.measuredRadius;
    m_towerRadiusValue->setText( value ? QCoreApplication::translate( "ParamModelerDock", "%L1 (scene units)" ).arg( *value, 0, 'f', 3 )
                                      : QString() );
  }

  double viewScale() const { return std::hypot( transform().m11(), transform().m12() ); }

  int profileHandleAt( const QPoint &pos ) const
  {
    int closest = -1;
    double distance = 8 / viewScale();
    const QPointF local = mapToScene( pos );
    for ( int i = 0; i < m_profile.handles.size(); ++i )
    {
      const QPointF offset = local - m_profile.handles[i].position;
      const double radius = std::hypot( offset.x(), offset.y() );
      if ( radius < distance )
      {
        closest = i;
        distance = radius;
      }
    }
    return closest;
  }

  void updateProfileHover( const QPoint &pos )
  {
    const int handle = profileHandleAt( pos );
    m_profileHover = handle;
    if ( handle >= 0 )
    {
      viewport()->setCursor( Qt::OpenHandCursor );
      viewport()->setToolTip( QCoreApplication::translate( "ParamModelerDock", m_profile.handles[handle].label ) );
    }
    else
    {
      viewport()->unsetCursor();
      viewport()->setToolTip( {} );
    }
    viewport()->update();
  }

  void drawFocusedEdge( QPainter *painter, const QLineF &line, bool fixed ) const
  {
    QPen pen( fixed ? QColor( 115, 61, 179 ) : QColor( 208, 105, 13 ), 2.5, fixed ? Qt::DashLine : Qt::SolidLine );
    pen.setCosmetic( true );
    painter->setPen( pen );
    if ( line.isNull() )
      painter->drawEllipse( line.p1(), 6 / viewScale(), 6 / viewScale() );
    else
      painter->drawLine( line );
  }

  void drawOutlineFocus( QPainter *painter ) const
  {
    const auto edges = m_dragEdges ? m_dragEdges : m_hoverEdges;
    if ( !edges ) return;
    const auto target = m_dragEdges ? m_dragTarget : m_hoverTarget;
    const QRectF frame = m_dragEdges ? m_dragOutline : resizeRect( target );
    if ( target == ResizeTarget::Wall || target == ResizeTarget::RecessDepth )
    {
      const auto opening = target == ResizeTarget::RecessDepth ? sideOpening( m_outline ) : QPointF( m_outline.left(), m_outline.right() );
      const double y = wallHandlePosition( m_outline ).y();
      drawFocusedEdge( painter, QLineF( opening.x(), m_outline.top(), opening.y(), m_outline.top() ), true );
      drawFocusedEdge( painter, QLineF( opening.x(), y, opening.y(), y ), false );
    }
    else if ( target == ResizeTarget::SectionRidge )
    {
      const double y = wallHandlePosition( m_outline ).y();
      const QPointF leftEave( m_outline.left(), y ), rightEave( m_outline.right(), y ), ridge = frame.topLeft();
      drawFocusedEdge( painter, QLineF( leftEave, rightEave ), true );
      drawFocusedEdge( painter, QLineF( leftEave, ridge ), false );
      drawFocusedEdge( painter, QLineF( ridge, rightEave ), false );
    }
    else if ( target == ResizeTarget::RidgeShift || ( target == ResizeTarget::RoofTop && isShortRidge() && edges.testFlag( Qt::TopEdge ) ) )
    {
      drawFocusedEdge( painter, QLineF( m_outline.topLeft(), m_outline.topRight() ), true );
      drawFocusedEdge( painter, QLineF( m_outline.bottomLeft(), m_outline.bottomRight() ), true );
      drawFocusedEdge( painter, QLineF( frame.topLeft(), frame.topRight() ), false );
    }
    else if ( target == ResizeTarget::InnerShift )
    {
      drawFocusedEdge( painter, QLineF( frame.topLeft(), frame.topRight() ), false );
      if ( !isShortRidge() )
      {
        drawFocusedEdge( painter, QLineF( frame.topLeft(), frame.bottomLeft() ), false );
        drawFocusedEdge( painter, QLineF( frame.bottomLeft(), frame.bottomRight() ), false );
        drawFocusedEdge( painter, QLineF( frame.topRight(), frame.bottomRight() ), false );
      }
    }
    else
    {
      QLineF left( frame.topLeft(), frame.bottomLeft() ), right( frame.topRight(), frame.bottomRight() );
      QLineF top( frame.topLeft(), frame.topRight() ), bottom( frame.bottomLeft(), frame.bottomRight() );
      if ( target == ResizeTarget::Outline && isNotchView() )
      {
        const auto notch = notchRect( m_outline, m_notch );
        top.setP2( QPointF( notch.left(), frame.top() ) );
        right.setP1( QPointF( frame.right(), notch.bottom() ) );
      }
      if ( edges & ( Qt::LeftEdge | Qt::RightEdge ) )
      {
        const bool movesLeft = edges.testFlag( Qt::LeftEdge );
        drawFocusedEdge( painter, movesLeft ? right : left, true );
        drawFocusedEdge( painter, movesLeft ? left : right, false );
      }
      if ( edges & ( Qt::TopEdge | Qt::BottomEdge ) )
      {
        const bool movesTop = edges.testFlag( Qt::TopEdge );
        drawFocusedEdge( painter, movesTop ? bottom : top, true );
        drawFocusedEdge( painter, movesTop ? top : bottom, false );
      }
      if ( target == ResizeTarget::Outline && m_face == 0 && isNotchView() )
      {
        const auto notch = notchRect( m_outline );
        drawFocusedEdge( painter, QLineF( notch.left(), frame.top(), notch.left(), notch.bottom() ), true );
        drawFocusedEdge( painter, QLineF( notch.left(), notch.bottom(), frame.right(), notch.bottom() ), true );
      }
      else if ( target == ResizeTarget::Outline && m_face == 0 && hasFixedInset() )
      {
        const auto inset = roofTopRect( m_outline );
        drawFocusedEdge( painter, QLineF( inset.topLeft(), inset.topRight() ), true );
        drawFocusedEdge( painter, QLineF( inset.topRight(), inset.bottomRight() ), true );
        drawFocusedEdge( painter, QLineF( inset.bottomRight(), inset.bottomLeft() ), true );
        drawFocusedEdge( painter, QLineF( inset.bottomLeft(), inset.topLeft() ), true );
      }
      if ( target == ResizeTarget::Outline && hasWallHandle() &&
           ( edges & ( Qt::TopEdge | Qt::BottomEdge ) ) )
      {
        const double y = wallHandlePosition( m_outline ).y();
        const auto span = isRecessed() ? sideOpening( m_outline ) : QPointF( frame.left(), frame.right() );
        drawFocusedEdge( painter, QLineF( span.x(), y, span.y(), y ), true );
      }
    }
  }

  bool isNotchView() const { return m_face == 0 && m_roofType == QLatin1String( "LShapedHouse" ); }

  QRectF notchRect( const QRectF &outline ) const
  {
    return notchRect( outline, m_notch );
  }

  static QRectF notchRect( const QRectF &outline, const QPointF &notch )
  {
    return QRectF( outline.right() - notch.x() * outline.width(), outline.top(),
                   notch.x() * outline.width(), ( 1 - notch.y() ) * outline.height() );
  }

  QRectF resizeRect( ResizeTarget target ) const
  {
    if ( target == ResizeTarget::SectionRidge )
      return QRectF( m_outline.left() + m_ridgeFraction * m_outline.width(), m_outline.top(), 0, 0 );
    if ( target == ResizeTarget::RidgeShift )
      return QRectF( m_outline.left(), m_outline.bottom() - m_ridgeFraction * m_outline.height(), m_outline.width(), 0 );
    if ( target == ResizeTarget::RoofTop || target == ResizeTarget::InnerShift ) return roofTopRect( m_outline );
    if ( target == ResizeTarget::Notch ) return notchRect( m_outline );
    return m_outline;
  }

  bool isShortRidge() const { return m_roofType == QLatin1String( "ShortRidgeHipRoofHouse" ); }
  bool isRecessed() const { return m_roofType == QLatin1String( "RecessedRoofHouse" ); }
  bool hasFixedInset() const { return isRecessed() || m_roofType == QLatin1String( "FlatTopHipRoofHouse" ); }

  bool hasRoofTopHandle() const
  {
    return m_face == 0 && ( isShortRidge() || isRecessed() || m_roofType == QLatin1String( "FlatTopHipRoofHouse" ) );
  }

  QRectF roofTopRect( const QRectF &outline ) const
  {
    return roofTopRect( outline, m_roofTop, m_roofTopPosition );
  }

  static QRectF roofTopRect( const QRectF &outline, const QSizeF &size, const QPointF &position )
  {
    // Project model +Y upwards in the top view.
    const double left = outline.left() + ( outline.width() - size.width() ) * position.x();
    const double bottom = outline.bottom() - ( outline.height() - size.height() ) * position.y();
    return QRectF( QPointF( left, bottom - size.height() ), size );
  }

  bool hasWallHandle() const
  {
    return !m_outline.isEmpty() && m_face != 0 &&
           ( m_roofType == QLatin1String( "GableRoofHouse" ) || m_roofType == QLatin1String( "PyramidalRoofHouse" ) ||
             m_roofType == QLatin1String( "FlatTopHipRoofHouse" ) || isShortRidge() || isRecessed() );
  }

  double horizontalRoofTop() const { return m_face == 2 ? m_roofTop.height() : m_roofTop.width(); }

  QPointF sideOpening( const QRectF &rect ) const
  {
    const double size = horizontalRoofTop();
    const double position = m_face == 2 ? m_roofTopPosition.y() : m_roofTopPosition.x();
    const double start = rect.left() + ( rect.width() - size ) * position;
    return QPointF( start, start + size );
  }

  QPointF wallHandlePosition( const QRectF &rect ) const
  {
    const double fraction = m_dragWallFraction.value_or( m_wallFraction );
    const auto opening = sideOpening( m_outline );
    const double x = isRecessed() ? ( opening.x() + opening.y() ) / 2 : rect.center().x();
    return QPointF( x, m_outline.top() + m_outline.height() * ( 1 - fraction ) );
  }

  bool wallHandleAt( const QPoint &position ) const
  {
    return hasWallHandle() && ( mapFromScene( wallHandlePosition( m_outline ) ) - position ).manhattanLength() <= 10;
  }

  void clearResizeHistory()
  {
    m_resizeHistory.clear();
    m_undoAction->setEnabled( false );
  }

  Qt::Edges resizeHandleAt( const QPoint &position, ResizeTarget &target, Qt::KeyboardModifiers modifiers ) const
  {
    target = ResizeTarget::Outline;
    if ( m_outline.isEmpty() || !m_profile.outline.isEmpty() ) return {};
    if ( m_face == 2 && m_roofType == QLatin1String( "GableRoofHouse" ) &&
         ( mapFromScene( resizeRect( ResizeTarget::SectionRidge ).topLeft() ) - position ).manhattanLength() <= 10 )
    {
      target = ResizeTarget::SectionRidge;
      return Qt::LeftEdge | Qt::TopEdge;
    }
    if ( wallHandleAt( position ) )
    {
      target = isRecessed() ? ResizeTarget::RecessDepth : ResizeTarget::Wall;
      return Qt::TopEdge;
    }
    const QPointF scenePosition = mapToScene( position );
    const double hit = 7 / viewScale();
    auto outer = edgesAt( scenePosition, m_outline, hit );
    if ( isNotchView() )
    {
      const QRectF notch = notchRect( m_outline );
      const auto inner = edgesAt( scenePosition, notch, hit ) & ( Qt::LeftEdge | Qt::BottomEdge );
      if ( inner )
      {
        target = ResizeTarget::Notch;
        return inner;
      }
      if ( scenePosition.x() > notch.left() + hit ) outer &= ~Qt::Edges( Qt::TopEdge );
      if ( scenePosition.y() < notch.bottom() - hit ) outer &= ~Qt::Edges( Qt::RightEdge );
    }
    if ( !outer && m_face == 0 && m_roofType == QLatin1String( "GableRoofHouse" ) )
    {
      const QRectF ridge = resizeRect( ResizeTarget::RidgeShift );
      if ( ridge.adjusted( -hit, -hit, hit, hit ).contains( scenePosition ) )
      {
        target = ResizeTarget::RidgeShift;
        return Qt::TopEdge;
      }
    }
    if ( m_face == 0 && isShortRidge() )
    {
      const QRectF ridge = roofTopRect( m_outline );
      if ( std::abs( scenePosition.y() - ridge.top() ) <= hit &&
           scenePosition.x() >= ridge.left() - hit && scenePosition.x() <= ridge.right() + hit )
      {
        target = modifiers.testFlag( Qt::ShiftModifier ) ? ResizeTarget::InnerShift : ResizeTarget::RoofTop;
        if ( target == ResizeTarget::InnerShift ) return Qt::LeftEdge;
        const double leftDistance = std::abs( scenePosition.x() - ridge.left() );
        const double rightDistance = std::abs( scenePosition.x() - ridge.right() );
        if ( std::min( leftDistance, rightDistance ) <= hit )
          return leftDistance < rightDistance ? Qt::LeftEdge : Qt::RightEdge;
        return Qt::TopEdge;
      }
    }
    else if ( hasRoofTopHandle() )
    {
      const QRectF inset = roofTopRect( m_outline );
      const auto inner = edgesAt( scenePosition, inset, hit );
      const auto distance = [&scenePosition]( const QRectF &rect, Qt::Edges edges ) {
        const auto x = edges & ( Qt::LeftEdge | Qt::RightEdge )
          ? std::abs( scenePosition.x() - ( edges.testFlag( Qt::LeftEdge ) ? rect.left() : rect.right() ) ) : 1e100;
        const auto y = edges & ( Qt::TopEdge | Qt::BottomEdge )
          ? std::abs( scenePosition.y() - ( edges.testFlag( Qt::TopEdge ) ? rect.top() : rect.bottom() ) ) : 1e100;
        return std::min( x, y );
      };
      const bool outerCorner = ( outer & ( Qt::LeftEdge | Qt::RightEdge ) ) && ( outer & ( Qt::TopEdge | Qt::BottomEdge ) );
      if ( inner && ( !outer || ( !outerCorner && !modifiers.testFlag( Qt::ControlModifier ) &&
                                  distance( inset, inner ) <= distance( m_outline, outer ) ) ) )
      {
        target = ResizeTarget::RoofTop;
        return inner;
      }
      if ( !outer && ( mapFromScene( roofTopRect( m_outline ).center() ) - position ).manhattanLength() <= 8 )
      {
        target = ResizeTarget::InnerShift;
        return Qt::LeftEdge | Qt::TopEdge;
      }
    }
    return outer;
  }

  static Qt::Edges edgesAt( const QPointF &position, const QRectF &outline, double hit )
  {
    if ( !outline.adjusted( -hit, -hit, hit, hit ).contains( position ) ) return {};
    Qt::Edges edges;
    const bool left = position.x() < outline.center().x();
    const bool top = position.y() < outline.center().y();
    if ( std::abs( position.x() - ( left ? outline.left() : outline.right() ) ) <= hit ) edges |= left ? Qt::LeftEdge : Qt::RightEdge;
    if ( std::abs( position.y() - ( top ? outline.top() : outline.bottom() ) ) <= hit ) edges |= top ? Qt::TopEdge : Qt::BottomEdge;
    return edges;
  }

  void requestProfileResize( const QPoint &position, bool preview )
  {
    if ( !resizeProfile ) return;
    const auto handle = m_profile.handles[m_profileDrag];
    const QPointF delta = mapToScene( position ) - mapToScene( m_dragStart );
    resizeProfile( handle.parameter, handle.changeForDrag( delta ), 0, handle.movesMinimum, preview );
  }

  void requestOutlineResize( const QPoint &position, bool preview )
  {
    if ( !resizeOutline ) return;
    const QPointF delta = mapToScene( position ) - mapToScene( m_dragStart );
    QRectF requested = resizeRect( m_dragTarget );
    std::optional<double> fraction;
    if ( m_dragTarget == ResizeTarget::Wall || m_dragTarget == ResizeTarget::RecessDepth )
      fraction = m_wallFraction - delta.y() / m_outline.height();
    else if ( m_dragTarget == ResizeTarget::InnerShift || m_dragTarget == ResizeTarget::SectionRidge )
      requested.translate( delta );
    else if ( m_dragTarget == ResizeTarget::RidgeShift ||
              ( m_dragTarget == ResizeTarget::RoofTop && isShortRidge() && m_dragEdges.testFlag( Qt::TopEdge ) ) )
      requested.translate( 0, delta.y() );
    else
    {
      if ( m_dragEdges.testFlag( Qt::LeftEdge ) ) requested.setLeft( requested.left() + delta.x() );
      if ( m_dragEdges.testFlag( Qt::RightEdge ) ) requested.setRight( requested.right() + delta.x() );
      if ( m_dragEdges.testFlag( Qt::TopEdge ) ) requested.setTop( requested.top() + delta.y() );
      if ( m_dragEdges.testFlag( Qt::BottomEdge ) ) requested.setBottom( requested.bottom() + delta.y() );
    }
    resizeOutline( requested, m_dragEdges, 0, fraction, m_dragTarget, preview );
  }

  QRectF m_outline;
  double m_viewRotation = 0.0;
  QString m_roofType;
  int m_face = 0;
  int m_side = -1;
  double m_ridgeFraction = 0.5;
  double m_wallFraction = 1.0;
  double m_minWallFraction = 1.0;
  double m_maxWallFraction = 1.0;
  QSizeF m_roofTop{ 0, 0 };
  QPointF m_roofTopPosition{ 0.5, 0.5 };
  QPointF m_notch;
  QRectF m_dragOutline;
  QPoint m_dragStart;
  Qt::Edges m_dragEdges;
  ResizeTarget m_dragTarget = ResizeTarget::Outline;
  std::optional<double> m_dragWallFraction;
  Qt::Edges m_wheelEdges;
  ResizeTarget m_wheelTarget = ResizeTarget::Outline;
  int m_wheelDelta = 0;
  ParamModelerFaceFit::ProfileProjection m_profile;
  ParamModelerFaceFit::ProfileProjection m_profilePreview;
  QPointF m_profileOffset;
  int m_profileHover = -1;
  int m_profileDrag = -1;
  int m_wheelProfile = -1;
  Qt::Edges m_hoverEdges;
  ResizeTarget m_hoverTarget = ResizeTarget::Outline;
  QString m_resizeLimit;
  QRectF m_focus;
  std::array<QVector<QPointF>, ParamModelerScene3D::kFitGradientStopCount> m_bucketedPoints;
  QAction *m_undoAction;
  QLabel *m_towerRadiusValue;
  QVector<FaceFitState> m_resizeHistory;
  FaceFitState m_lastResize{};
  QVector<int> m_faceIndices;
  QVector<QVector3D> m_faceSample;
  std::unique_ptr<ParamModelerFit::Baseline> m_faceBaseline;
  double m_sampleBand = 0.0;
};

void ParamModelerDock::showFaceFitView()
{
  if ( m_faceFitView )
  {
    if ( m_faceFitSelection->currentIndex() == 0 )
      m_faceFitView->setViewRotation( currentFaceFitTopRotation( mIface, this ) );
    m_faceFitView->window()->raise();
    m_faceFitView->window()->activateWindow();
    return;
  }
  auto *dialog = new QDialog( this );
  dialog->setAttribute( Qt::WA_DeleteOnClose );
  dialog->setWindowTitle( tr( "2D face fit" ) );
  auto *layout = new QVBoxLayout( dialog );
  auto *undo = new QAction( QgsApplication::getThemeIcon( QStringLiteral( "/mActionUndo.svg" ) ),
                           tr( "Undo last resize" ), dialog );
  undo->setShortcut( QKeySequence::Undo );
  undo->setShortcutContext( Qt::WidgetWithChildrenShortcut );
  undo->setEnabled( false );
  dialog->addAction( undo );
  auto *undoButton = new QToolButton( dialog );
  undoButton->setDefaultAction( undo );
  undoButton->setToolButtonStyle( Qt::ToolButtonTextBesideIcon );
  auto *toolbar = new QHBoxLayout;
  toolbar->addWidget( undoButton );
  toolbar->addStretch();
  layout->addLayout( toolbar );
  auto *controls = new QFormLayout;
  auto *selection = new QComboBox( dialog );
  selection->addItem( tr( "Top (X / Y)" ) );
  selection->addItem( tr( "Length side (X / Z)" ) );
  selection->addItem( tr( "Width side (Y / Z)" ) );
  controls->addRow( tr( "Face:" ), selection );
  using ResizeTarget = ParamModelerFaceFitView::ResizeTarget;
  auto *towerLayerLabel = new QLabel( tr( "Radius layer" ), dialog );
  auto *towerLayerRow = new QWidget( dialog );
  auto *towerLayerLayout = new QHBoxLayout( towerLayerRow );
  towerLayerLayout->setContentsMargins( 0, 0, 0, 0 );
  auto *towerLayer = new QComboBox( towerLayerRow );
  using ParamModelerFaceFit::TowerParameter;
  towerLayer->addItem( tr( "Cylinder radius" ), TowerParameter::BodyRadius );
  towerLayer->addItem( tr( "Eave outer radius" ), TowerParameter::EaveRadius );
  towerLayer->addItem( tr( "Cone base radius" ), TowerParameter::TopRadius );
  auto *towerRadiusValue = new QLabel( towerLayerRow );
  towerLayerLayout->addWidget( towerLayer, 1 );
  towerLayerLayout->addWidget( towerRadiusValue );
  towerLayerLabel->setBuddy( towerLayer );
  controls->addRow( towerLayerLabel, towerLayerRow );
  auto *band = new QDoubleSpinBox( dialog );
  band->setDecimals( 3 );
  band->setRange( 0.001, 1000000 );
  band->setSingleStep( 0.1 );
  band->setValue( 0.5 );
  controls->addRow( tr( "Slice range (± scene units):" ), band );
  layout->addLayout( controls );
  auto *view = new ParamModelerFaceFitView( undo, towerRadiusValue, dialog );
  layout->addWidget( view, 1 );
  auto *status = new QLabel( dialog );
  status->setWordWrap( true );
  layout->addWidget( status );
  auto *dragHint = new QLabel( tr( "Drag an edge or corner to resize, or scroll over it for small steps. Scroll over empty space to zoom." ), dialog );
  dragHint->setWordWrap( true );
  layout->addWidget( dragHint );
  auto *roofHint = new QLabel( dialog );
  roofHint->setWordWrap( true );
  layout->addWidget( roofHint );
  auto *bandLabel = controls->labelForField( band );
  const auto updateRoofHint = [this, selection, roofHint, dragHint, towerLayer, towerLayerLabel, towerLayerRow, band, bandLabel] {
    const QString type = primitiveType();
    const auto profile = profileType( type );
    const bool gable = type == QLatin1String( "GableRoofHouse" );
    const bool top = selection->currentIndex() == 0;
    const bool towerTop = top && profile == ProfileType::Tower;
    towerLayerLabel->setVisible( towerTop );
    towerLayerRow->setVisible( towerTop );
    const bool fixedBodyBand = towerTop && towerLayer->currentData().toInt() == TowerParameter::BodyRadius;
    bandLabel->setEnabled( !fixedBodyBand );
    band->setEnabled( !fixedBodyBand );
    if ( towerTop )
      dragHint->setText( tr( "Drag or scroll on the orange handle to adjust this radius. The center stays fixed." ) );
    else
      dragHint->setText( ( profile != ProfileType::None ? tr( "Drag an orange handle or scroll over it to adjust a dimension. Scroll over empty space to zoom." )
                                                       : tr( "Drag an edge or corner to resize, or scroll over it for small steps. Scroll over empty space to zoom." ) ) +
                         QLatin1Char( ' ' ) + tr( "Orange moves. Purple stays fixed." ) );
    const bool shortRidge = type == QLatin1String( "ShortRidgeHipRoofHouse" );
    const bool lShaped = type == QLatin1String( "LShapedHouse" );
    const bool recessed = type == QLatin1String( "RecessedRoofHouse" );
    if ( recessed )
      roofHint->setText( top ? tr( "Drag an inner edge to resize the recess or its center to move it. Hold Ctrl to pick the outer frame where edges overlap." )
                            : tr( "Drag the recess floor to change depth, or the top edge to adjust the rim with the floor fixed." ) );
    else if ( !top )
      roofHint->setText( tr( "Drag the orange handle to adjust the eaves at fixed total height. Drag the top edge to adjust roof height at fixed eaves." ) );
    else if ( shortRidge )
      roofHint->setText( tr( "Drag an endpoint to resize the ridge or the ridge line to move it sideways. Shift-drag the line to slide it lengthwise." ) );
    else if ( gable )
      roofHint->setText( tr( "Drag or scroll on the orange ridge to move it sideways while both eaves stay fixed." ) );
    else if ( lShaped )
      roofHint->setText( tr( "Drag an orange edge to adjust the notch. Resizing the outer frame keeps both inner edges fixed." ) );
    else
      roofHint->setText( tr( "Drag a platform edge with its opposite edge fixed, or the center to move the platform. Hold Ctrl to pick the outer frame where edges overlap." ) );
    roofHint->setVisible( recessed || ( top ? lShaped || shortRidge || gable || type == QLatin1String( "FlatTopHipRoofHouse" )
                                          : faceFitWallRatio( type, ui ) != nullptr ) );
  };
  connect( selection, qOverload<int>( &QComboBox::currentIndexChanged ), roofHint, updateRoofHint );
  connect( towerLayer, qOverload<int>( &QComboBox::currentIndexChanged ), view, [this, view, updateRoofHint] {
    updateRoofHint();
    view->clearFaceSample();
    updateFitEvaluation();
    view->fitOutline();
  } );
  connect( ui->comboPrimitive, qOverload<int>( &QComboBox::currentIndexChanged ), roofHint, updateRoofHint );
  updateRoofHint();
  auto *fitButton = new QPushButton( tr( "Fit face outline" ), dialog );
  layout->addWidget( fitButton, 0, Qt::AlignRight );
  connect( fitButton, &QPushButton::clicked, view, [view] { view->fitOutline(); } );
  connect( band, qOverload<double>( &QDoubleSpinBox::valueChanged ), this, [this] { scheduleFitEvaluation(); } );
  connect( selection, qOverload<int>( &QComboBox::currentIndexChanged ), view, [this, view]( int face ) {
    view->setViewRotation( face == 0 ? currentFaceFitTopRotation( mIface, this ) : 0.0 );
    updateFitEvaluation();
    view->fitOutline();
  } );
  const auto applyResize = [this]( const FaceFitState &state, const FaceFitControls &controls ) {
    const QScopedValueRollback<bool> suspend( m_suspendHeightCompensation, true );
    const QScopedValueRollback<bool> anchor( m_anchorLockCompensating, true );
    if ( !state.profileParameters.isEmpty() )
    {
      const auto parameters = faceFitProfileControls( profileType( state.primitive ), ui );
      for ( int i = 0; i < parameters.size(); ++i )
        parameters[i]->setValue( state.profileParameters[i] );
      setPoseTranslate( state.translation[0], state.translation[1], state.translation[2] );
      return;
    }
    for ( int i = 0; i < 3; ++i )
      controls[i]->setValue( state.dimensions[i] );
    if ( auto *ratio = faceFitWallRatio( state.primitive, ui ) )
      ratio->setValue( state.wallFraction );
    if ( state.primitive == QLatin1String( "GableRoofHouse" ) )
      ui->spinBoxGRRidgeRatio->setValue( state.ridgeFraction );
    if ( state.primitive == QLatin1String( "FlatTopHipRoofHouse" ) )
    {
      ui->spinBoxTPRTopLength->setValue( state.roofTop.width() );
      ui->spinBoxTPRTopWidth->setValue( state.roofTop.height() );
      m_tpTopPosition = state.roofTopPosition;
    }
    else if ( state.primitive == QLatin1String( "ShortRidgeHipRoofHouse" ) )
    {
      ui->spinBoxAGHRidgeLength->setValue( state.roofTop.width() );
      ui->spinBoxAGHRidgeOffset->setValue( state.ridgeFraction );
      m_aghRidgePositionX = state.roofTopPosition.x();
    }
    else if ( state.primitive == QLatin1String( "LShapedHouse" ) )
    {
      ui->spinBoxLWingRatio->setValue( state.notch.x() );
      ui->spinBoxLWingWidthRatio->setValue( state.notch.y() );
    }
    else if ( state.primitive == QLatin1String( "RecessedRoofHouse" ) )
    {
      ui->spinBoxICInnerLength->setValue( state.roofTop.width() );
      ui->spinBoxICInnerWidth->setValue( state.roofTop.height() );
      ui->spinBoxICOffsetX->setValue( state.roofTopPosition.x() );
      ui->spinBoxICOffsetY->setValue( state.roofTopPosition.y() );
      ui->spinBoxICInnerHeight->setValue( state.recessDepth );
    }
    setPoseTranslate( state.translation[0], state.translation[1], state.translation[2] );
  };
  const auto refreshResize = [this] {
    retargetAnchorLockToCurrentPosition();
    onUpdatePreview();
    m_fitTimer->stop();
    updateFitEvaluation();
  };
  const auto updateResize = [this, view, selection, towerLayer, applyResize, refreshResize]( const FaceFitState &before, FaceFitState after,
    const FaceFitControls &controls, const QVector3D &originShift, bool preview, const QString &limit ) {
    const QVector3D shift = modelRotationMatrix( this ).mapVector( originShift );
    const double tx = before.translation[0] + shift.x();
    const double ty = before.translation[1] + shift.y();
    const double tz = before.translation[2] + shift.z();
    if ( tx < ui->spinBoxTX->minimum() || tx > ui->spinBoxTX->maximum() ||
         ty < ui->spinBoxTY->minimum() || ty > ui->spinBoxTY->maximum() ||
         tz < ui->spinBoxTZ->minimum() || tz > ui->spinBoxTZ->maximum() )
    {
      view->showResizeLimit( tr( "Resize exceeds the model translation range." ) );
      if ( preview && controls[0] ) view->setOutlinePreview( before, {} );
      if ( preview && !controls[0] ) view->setProfilePreview( {}, {} );
      return;
    }
    after.translation = { tx, ty, tz };
    const int face = selection->currentIndex();
    const QPointF offset( originShift[face == 2 ? 1 : 0], -originShift[face == 0 ? 1 : 2] );
    view->showResizeLimit( limit );
    if ( preview )
    {
      if ( controls[0] )
        view->setOutlinePreview( after, originShift );
      else
      {
        const auto type = profileType( after.primitive );
        ParamModelerFaceFit::ProfileProjection projection;
        if ( !( before == after ) )
          projection = type == ProfileType::Tower && face == 0
            ? ParamModelerFaceFit::projectTowerRadius( after.profileParameters, static_cast<TowerParameter>( towerLayer->currentData().toInt() ) )
            : ParamModelerFaceFit::projectProfile( type, after.profileParameters, faceFitProfileMesh( type, after.profileParameters ), face );
        view->setProfilePreview( std::move( projection ), offset );
      }
      return;
    }
    if ( before == after ) return;
    const QPointF center = view->mapToScene( view->viewport()->rect().center() );
    applyResize( after, controls );
    const auto applied = faceFitState( this, ui, controls );
    if ( before == applied ) return;
    view->recordResize( before, applied );
    refreshResize();
    if ( !offset.isNull() ) view->centerOn( center - offset );
  };
  connect( undo, &QAction::triggered, view, [this, view, applyResize, refreshResize] {
    const auto controls = faceFitControls( primitiveType(), ui );
    if ( !m_realtimeModelLoaded || !m_pointCloudLayer ||
         ( !controls[0] && profileType( primitiveType() ) == ProfileType::None ) )
      return;
    FaceFitState previous;
    if ( !view->undoResize( faceFitState( this, ui, controls ), previous ) ) return;
    applyResize( previous, controls );
    refreshResize();
  } );
  view->resizeProfile = [this, selection, updateResize]( int parameter, double delta, int steps, bool movesMinimum, bool preview ) {
    const auto type = profileType( primitiveType() );
    const auto parameters = faceFitProfileControls( type, ui );
    if ( !m_realtimeModelLoaded || !m_pointCloudLayer || parameter < 0 || parameter >= parameters.size() )
      return;
    const auto before = faceFitState( this, ui, {} );
    const auto *spin = parameters[parameter];
    double minimum = spin->minimum(), maximum = spin->maximum();
    if ( minimum == 0 && !( ( type == ProfileType::Dome && parameter == 3 ) ||
                           ( type == ProfileType::Tower && parameter == ParamModelerFaceFit::CurvedRise ) ) )
      minimum = std::pow( 10.0, -spin->decimals() );
    const auto &values = before.profileParameters;
    int pairedHeight = -1;
    if ( type == ProfileType::Tower )
    {
      using namespace ParamModelerFaceFit;
      const double eaveUnit = std::pow( 10.0, -parameters[EaveRadius]->decimals() );
      if ( parameter == BodyRadius ) maximum = std::min( maximum, values[EaveRadius] - eaveUnit );
      if ( parameter == EaveRadius ) minimum = std::max( minimum, std::max( values[BodyRadius], values[TopRadius] ) + eaveUnit );
      if ( parameter == CurvedHeight ) minimum = std::max( minimum, 4.0 * values[CurvedRise] );
      if ( parameter == BodyHeight ) pairedHeight = EaveThickness;
      if ( parameter == CurvedHeight ) pairedHeight = ConeHeight;
      if ( pairedHeight >= 0 )
      {
        const auto *paired = parameters[pairedHeight];
        const double sum = values[parameter] + values[pairedHeight];
        minimum = std::max( minimum, sum - paired->maximum() );
        maximum = std::min( maximum, sum - std::max( paired->minimum(), std::pow( 10.0, -paired->decimals() ) ) );
      }
    }
    const bool radial = type == ProfileType::Cylinder || type == ProfileType::Cone || type == ProfileType::Dome;
    const int heightRatio = ( type == ProfileType::Cone || type == ProfileType::Dome ) && parameter == 1 ? 2 :
                           type == ProfileType::AngledGable && parameter == 3 ? 4 : -1;
    const double eaveHeight = heightRatio >= 0 ? values[parameter] * values[heightRatio] : 0;
    if ( heightRatio >= 0 )
    {
      minimum = std::max( minimum, eaveHeight / parameters[heightRatio]->maximum() );
      maximum = std::min( maximum, eaveHeight / parameters[heightRatio]->minimum() );
    }
    auto after = before;
    const double requested = spin->value() + ( steps ? steps * spin->singleStep() : delta );
    QString limit;
    if ( requested < minimum - 1e-8 || requested > maximum + 1e-8 )
    {
      if ( pairedHeight >= 0 || heightRatio >= 0 )
        limit = tr( "The fixed height limits this adjustment." );
      else if ( type == ProfileType::Tower && ( parameter == ParamModelerFaceFit::BodyRadius ||
                parameter == ParamModelerFaceFit::EaveRadius || parameter == ParamModelerFaceFit::TopRadius ) )
        limit = tr( "The adjacent radius limits this adjustment." );
      else
        limit = tr( "Dimension limit reached." );
    }
    const double next = boundedFaceFitValue( spin, requested, minimum, maximum );
    const double change = next - values[parameter];
    after.profileParameters[parameter] = next;
    if ( pairedHeight >= 0 ) after.profileParameters[pairedHeight] = values[pairedHeight] - change;
    if ( heightRatio >= 0 ) after.profileParameters[heightRatio] = eaveHeight / next;
    QVector3D originShift;
    const int face = selection->currentIndex();
    if ( radial && parameter == 0 && face != 0 )
      originShift[face - 1] = movesMinimum ? -change : change;
    else if ( movesMinimum )
      originShift[parameter] = -change;
    updateResize( before, after, {}, originShift, preview, limit );
  };
  view->resizeOutline = [this, selection, updateResize]( const QRectF &outline, Qt::Edges edges, int wheelSteps,
                                                        std::optional<double> wallFraction, ResizeTarget target, bool preview ) {
    const auto dimensions = faceFitControls( primitiveType(), ui );
    if ( !m_realtimeModelLoaded || !m_pointCloudLayer || !dimensions[0] )
      return;
    const int face = selection->currentIndex();
    const int horizontalAxis = face == 2 ? 1 : 0;
    const int verticalAxis = face == 0 ? 1 : 2;
    const auto before = faceFitState( this, ui, dimensions );
    const bool recessed = before.primitive == QLatin1String( "RecessedRoofHouse" );
    QString limit;
    const auto noteLimit = [this, &limit]( double requested, double minimum, double maximum, const QString &reason = {} ) {
      if ( ( requested < minimum - 1e-8 || requested > maximum + 1e-8 ) && limit.isEmpty() )
        limit = reason.isEmpty() ? tr( "Dimension limit reached." ) : reason;
    };
    const auto resizeRoofAxis = [this, wheelSteps, &noteLimit]( const QDoubleSpinBox *spin, double dragged, double footprint, double position, bool movesMin ) {
      const double size = spin->value();
      const double origin = ( footprint - size ) * position;
      const double fixedEdge = movesMin ? origin + size : origin;
      const double room = std::clamp( movesMin ? fixedEdge : footprint - fixedEdge, 0.0, footprint );
      const double scale = std::pow( 10.0, spin->decimals() );
      const double maximum = std::min( std::floor( room * scale + 1e-8 ) / scale, spin->maximum() );
      const double minimum = std::min( maximum, std::max( spin->minimum(), spin->singleStep() ) );
      const double requested = wheelSteps ? size + wheelSteps * spin->singleStep() : dragged;
      noteLimit( requested, minimum, maximum, requested > room ? tr( "The outer frame limits this adjustment." ) : QString() );
      const double nextSize = std::clamp( std::round( requested * scale ) / scale, minimum, maximum );
      if ( nextSize == size ) return QPointF( size, position );
      const double nextOrigin = movesMin ? fixedEdge - nextSize : fixedEdge;
      const double clearance = footprint - nextSize;
      const double nextPosition = clearance > 0 ? std::clamp( nextOrigin / clearance, 0.0, 1.0 ) : position;
      return QPointF( nextSize, nextPosition );
    };
    auto after = before;
    if ( target == ResizeTarget::SectionRidge )
    {
      const auto *height = dimensions[2];
      const auto *wall = ui->spinBoxGRHeightRoof;
      const auto *ridge = ui->spinBoxGRRidgeRatio;
      const double fixedEave = before.wallFraction * before.dimensions[2];
      const double minimum = std::max( height->minimum(), fixedEave / wall->maximum() );
      const double maximum = std::min( height->maximum(), fixedEave / wall->minimum() );
      const double requestedHeight = wheelSteps ? before.dimensions[2] + wheelSteps * height->singleStep() : -outline.top();
      noteLimit( requestedHeight, minimum, maximum, tr( "The fixed eaves limit this adjustment." ) );
      after.dimensions[2] = boundedFaceFitValue( height, requestedHeight, minimum, maximum );
      after.wallFraction = fixedEave / after.dimensions[2];
      if ( !wheelSteps )
      {
        const double requestedRidge = outline.left() / before.dimensions[1];
        noteLimit( requestedRidge, ridge->minimum(), ridge->maximum(), tr( "The outer frame limits this adjustment." ) );
        after.ridgeFraction = boundedFaceFitValue( ridge, requestedRidge, ridge->minimum(), ridge->maximum() );
      }
    }
    else if ( target == ResizeTarget::Wall )
    {
      auto *ratio = faceFitWallRatio( before.primitive, ui );
      if ( face == 0 || !ratio ) return;
      const auto *total = dimensions[2];
      const double requested = wallFraction.value_or( before.wallFraction ) + wheelSteps * total->singleStep() / total->value();
      noteLimit( requested, ratio->minimum(), ratio->maximum(), tr( "The fixed height limits this adjustment." ) );
      after.wallFraction = std::clamp( requested, ratio->minimum(), ratio->maximum() );
    }
    else if ( target == ResizeTarget::RecessDepth )
    {
      if ( face == 0 || !recessed ) return;
      const auto *depth = ui->spinBoxICInnerHeight;
      const double requested = wallFraction ? ( 1 - *wallFraction ) * before.dimensions[2] :
                                             before.recessDepth + wheelSteps * depth->singleStep();
      noteLimit( requested, std::min( depth->singleStep(), depth->maximum() ), depth->maximum(), tr( "The fixed height limits this adjustment." ) );
      after.recessDepth = std::clamp( requested, std::min( depth->singleStep(), depth->maximum() ), depth->maximum() );
    }
    else if ( target == ResizeTarget::Notch )
    {
      if ( face != 0 || before.primitive != QLatin1String( "LShapedHouse" ) ) return;
      const auto adjust = [&noteLimit]( const QDoubleSpinBox *ratio, double notch, const QDoubleSpinBox *span, int steps ) {
        const double requested = steps ? ratio->value() + steps * span->singleStep() / span->value()
                                       : notch / span->value();
        noteLimit( requested, ratio->minimum(), ratio->maximum() );
        return std::clamp( requested, ratio->minimum(), ratio->maximum() );
      };
      if ( edges.testFlag( Qt::LeftEdge ) )
        after.notch.setX( adjust( ui->spinBoxLWingRatio, outline.width(), dimensions[0], wheelSteps ) );
      if ( edges.testFlag( Qt::BottomEdge ) )
        after.notch.setY( adjust( ui->spinBoxLWingWidthRatio, -outline.bottom(), dimensions[1], -wheelSteps ) );
    }
    else if ( target == ResizeTarget::RidgeShift )
    {
      const auto *ratio = ui->spinBoxGRRidgeRatio;
      const double requested = wheelSteps ? ratio->value() + wheelSteps * ratio->singleStep() :
                                           -outline.top() / before.dimensions[1];
      noteLimit( requested, ratio->minimum(), ratio->maximum(), tr( "The outer frame limits this adjustment." ) );
      after.ridgeFraction = std::clamp( requested, ratio->minimum(), ratio->maximum() );
    }
    else if ( target == ResizeTarget::InnerShift )
    {
      const bool shortRidge = before.primitive == QLatin1String( "ShortRidgeHipRoofHouse" );
      const double xRoom = std::max( 0.0, before.dimensions[0] - before.roofTop.width() );
      const double yRoom = std::max( 0.0, before.dimensions[1] - before.roofTop.height() );
      // A wheel step moves a short ridge along X and a rectangular inset along Y.
      const double x = wheelSteps ? xRoom * before.roofTopPosition.x() + ( shortRidge ? wheelSteps * dimensions[0]->singleStep() : 0 ) : outline.left();
      const double y = wheelSteps ? yRoom * before.roofTopPosition.y() + wheelSteps * dimensions[1]->singleStep() : -outline.bottom();
      noteLimit( x, 0, xRoom, tr( "The outer frame limits this adjustment." ) );
      if ( !shortRidge ) noteLimit( y, 0, yRoom, tr( "The outer frame limits this adjustment." ) );
      if ( xRoom > 0 ) after.roofTopPosition.setX( std::clamp( x / xRoom, 0.0, 1.0 ) );
      if ( !shortRidge && yRoom > 0 ) after.roofTopPosition.setY( std::clamp( y / yRoom, 0.0, 1.0 ) );
    }
    else if ( target == ResizeTarget::RoofTop && before.primitive == QLatin1String( "ShortRidgeHipRoofHouse" ) )
    {
      if ( face != 0 ) return;
      if ( edges.testFlag( Qt::TopEdge ) )
      {
        const auto *ratio = ui->spinBoxAGHRidgeOffset;
        const double requested = wheelSteps ? ratio->value() + wheelSteps * ratio->singleStep() :
                                               -outline.top() / before.dimensions[1];
        noteLimit( requested, ratio->minimum(), ratio->maximum(), tr( "The outer frame limits this adjustment." ) );
        after.ridgeFraction = std::clamp( requested, ratio->minimum(), ratio->maximum() );
      }
      else
      {
        const QPointF x = resizeRoofAxis( ui->spinBoxAGHRidgeLength, outline.width(), before.dimensions[0],
                                          before.roofTopPosition.x(), edges.testFlag( Qt::LeftEdge ) );
        after.roofTop.setWidth( x.x() );
        after.roofTopPosition.setX( x.y() );
      }
    }
    else if ( target == ResizeTarget::RoofTop )
    {
      if ( face != 0 || ( !recessed && before.primitive != QLatin1String( "FlatTopHipRoofHouse" ) ) ) return;
      if ( edges & ( Qt::LeftEdge | Qt::RightEdge ) )
      {
        const QPointF x = resizeRoofAxis( recessed ? ui->spinBoxICInnerLength : ui->spinBoxTPRTopLength, outline.width(), before.dimensions[0],
                                          before.roofTopPosition.x(), edges.testFlag( Qt::LeftEdge ) );
        after.roofTop.setWidth( x.x() );
        after.roofTopPosition.setX( x.y() );
      }
      if ( edges & ( Qt::TopEdge | Qt::BottomEdge ) )
      {
        const QPointF y = resizeRoofAxis( recessed ? ui->spinBoxICInnerWidth : ui->spinBoxTPRTopWidth, outline.height(), before.dimensions[1],
                                          before.roofTopPosition.y(), edges.testFlag( Qt::BottomEdge ) );
        after.roofTop.setHeight( y.x() );
        after.roofTopPosition.setY( y.y() );
      }
    }
    if ( target != ResizeTarget::Outline )
    {
      updateResize( before, after, dimensions, {}, preview, limit );
      return;
    }
    QVector3D originShift;
    const bool lShaped = before.primitive == QLatin1String( "LShapedHouse" );
    const bool lockInset = recessed || before.primitive == QLatin1String( "FlatTopHipRoofHouse" );
    const auto resizeExterior = [&]( int axis, double draggedSpan, bool movesMinimum ) {
      using namespace ParamModelerFaceFit;
      const auto *spin = dimensions[axis];
      const double span = before.dimensions[axis];
      const double requested = wheelSteps ? span + wheelSteps * spin->singleStep() : draggedSpan;
      double minimum = spin->singleStep(), maximum = spin->maximum();
      const double featureSize = axis == 0 ? before.roofTop.width() : before.roofTop.height();
      double featureOffset = 0, fixedFraction = 0;
      const QDoubleSpinBox *fractionSpin = nullptr;
      if ( axis < 2 )
      {
        minimum = std::max( minimum, featureSize );
        if ( lockInset )
        {
          const double position = axis == 0 ? before.roofTopPosition.x() : before.roofTopPosition.y();
          featureOffset = ( span - featureSize ) * position;
          minimum = std::max( minimum, minimumSpanAroundFeature( span, featureOffset, featureSize, movesMinimum ) );
        }
        if ( lShaped )
        {
          fixedFraction = axis == 0 ? 1 - before.notch.x() : before.notch.y();
          fractionSpin = axis == 0 ? ui->spinBoxLWingRatio : ui->spinBoxLWingWidthRatio;
        }
      }
      else if ( recessed )
      {
        const double depth = before.recessDepth;
        const double floor = span - depth;
        minimum = movesMinimum ? depth + minimum : floor + ui->spinBoxICInnerHeight->singleStep();
      }
      else if ( ( fractionSpin = faceFitWallRatio( before.primitive, ui ) ) )
        fixedFraction = before.wallFraction;
      if ( fractionSpin )
      {
        const bool reverseRatio = lShaped && axis == 0;
        const double low = reverseRatio ? 1 - fractionSpin->maximum() : fractionSpin->minimum();
        const double high = reverseRatio ? 1 - fractionSpin->minimum() : fractionSpin->maximum();
        const auto range = spanRangeAtFixedFraction( span, fixedFraction, low, high, movesMinimum );
        minimum = std::max( minimum, range.first );
        maximum = std::min( maximum, range.second );
      }
      QString reason;
      if ( requested < minimum && lockInset && axis < 2 )
        reason = recessed ? tr( "The fixed recess limits this adjustment." ) : tr( "The fixed roof platform limits this adjustment." );
      else if ( lShaped && fractionSpin )
        reason = tr( "The fixed notch limits this adjustment." );
      else if ( axis == 2 && ( recessed || fractionSpin ) )
        reason = recessed ? tr( "The fixed recess floor limits this adjustment." ) : tr( "The fixed eaves limit this adjustment." );
      noteLimit( requested, std::max( minimum, spin->minimum() ), maximum, reason );
      const double next = boundedFaceFitValue( spin, requested, minimum, maximum );
      if ( next == span ) return;
      const double shift = movesMinimum ? span - next : 0;
      after.dimensions[axis] = next;
      originShift[axis] = shift;
      if ( axis < 2 && lockInset )
      {
        const double clearance = next - featureSize;
        const double position = clearance > 0 ? std::clamp( ( featureOffset - shift ) / clearance, 0.0, 1.0 ) : 0.0;
        if ( axis == 0 ) after.roofTopPosition.setX( position );
        else after.roofTopPosition.setY( position );
      }
      if ( fractionSpin )
      {
        const double fraction = ( span * fixedFraction - shift ) / next;
        if ( axis == 0 ) after.notch.setX( 1 - fraction );
        else if ( axis == 1 ) after.notch.setY( fraction );
        else after.wallFraction = fraction;
      }
      if ( axis == 2 && recessed && !movesMinimum )
        after.recessDepth += next - span;
    };
    if ( edges & ( Qt::LeftEdge | Qt::RightEdge ) )
      resizeExterior( horizontalAxis, outline.width(), edges.testFlag( Qt::LeftEdge ) );
    if ( edges & ( Qt::TopEdge | Qt::BottomEdge ) )
      resizeExterior( verticalAxis, outline.height(), edges.testFlag( Qt::BottomEdge ) );
    updateResize( before, after, dimensions, originShift, preview, limit );
  };
  m_faceFitDialog = dialog;
  m_faceFitView = view;
  m_faceFitSelection = selection;
  m_faceFitTowerLayer = towerLayer;
  m_faceFitBand = band;
  m_faceFitStatus = status;
  dialog->resize( 620, 510 );
  dialog->show();
  view->setViewRotation( currentFaceFitTopRotation( mIface, this ) );
  updateFitEvaluation();
}

class ParamModelerFineTune3DTool : public QObject
{
public:
  ParamModelerFineTune3DTool( ParamModelerDock *dock, Qgs3DMapCanvas *canvas )
    : QObject( dock ), m_dock( dock ), m_canvas( canvas )
  {
    m_overlay = std::make_unique<ParamModelerPickOverlay>( m_canvas->engine()->frameGraph()->rubberBandsRootEntity() );
    m_canvas->installEventFilter( this );
    connect( m_canvas, &QObject::destroyed, this, [this] {
      m_canvas.clear();
      if ( m_dock ) m_dock->stopFineTune3D();
    } );
    auto *timer = new QTimer( this );
    timer->setInterval( 40 );
    connect( timer, &QTimer::timeout, this, &ParamModelerFineTune3DTool::refreshOverlay );
    timer->start();
    refreshOverlay();
  }

  ~ParamModelerFineTune3DTool() override
  {
    if ( m_canvas )
    {
      m_canvas->removeEventFilter( this );
      if ( m_canvas->cameraController() )
        m_canvas->cameraController()->setEnabled( true );
      m_canvas->setCursor( Qt::OpenHandCursor );
    }
    QToolTip::hideText();
    m_overlay.reset();
  }

  void refreshOverlay()
  {
    if ( !m_dock || !m_canvas || !m_canvas->scene() || !m_canvas->mapSettings() || !m_canvas->cameraController() )
      return;
    if ( !m_dock->m_realtimeModelLoaded )
    {
      m_overlay->updateHandles3D( m_canvas->size(), {}, -1 );
      return;
    }
    const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
    const auto state = faceFitState( m_dock, m_dock->ui, controls );
    syncUndoHistory( state );
    const QMatrix4x4 modelToWorld = currentModelToWorld( state );
    const auto *camera = m_canvas->cameraController()->camera();
    if ( m_dragHandle < 0 )
    {
      const QVector3D localCam = modelToWorld.inverted().map( camera->position() );
      m_azimuth = std::atan2( double( localCam.y() ), double( localCam.x() ) ) - std::acos( -1.0 ) * 0.5;
    }
    m_handles = ParamModelerFaceFit::buildHandles3D(
      state.primitive, state.dimensions, state.wallFraction, state.ridgeFraction,
      state.roofTop, state.roofTopPosition, state.notch, state.recessDepth,
      state.profileParameters, m_azimuth );

    const QSize viewport = m_canvas->size();
    const QMatrix4x4 viewMat = camera->viewMatrix();
    const QMatrix4x4 projMat = camera->projectionMatrix();

    QVector<QPointF> centers;
    centers.reserve( m_handles.size() );
    int activeCenterIndex = -1;
    const int activeHandle = m_dragHandle >= 0 ? m_dragHandle : m_hoverHandle;

    for ( int i = 0; i < m_handles.size(); ++i )
    {
      QPointF screenPos, screenTangent;
      double depth = 0;
      if ( !m_handles[i].projectToScreen( modelToWorld, viewMat, projMat, viewport, screenPos, screenTangent, depth ) )
        continue;
      if ( i == activeHandle ) activeCenterIndex = centers.size();
      centers.append( screenPos );
    }

    QVector<QPair<QPointF, QPointF>> movingSegs, fixedSegs;
    const auto projectSegments = [&]( const QVector<ParamModelerFaceFit::Segment3D> &segments,
                                      QVector<QPair<QPointF, QPointF>> &out ) {
      for ( const auto &seg : segments )
      {
        QPointF a, b;
        double da = 0, db = 0;
        if ( ParamModelerPicking::project( modelToWorld.map( seg.start ), viewMat, projMat, viewport, a, da ) &&
             ParamModelerPicking::project( modelToWorld.map( seg.end ), viewMat, projMat, viewport, b, db ) )
          out.append( qMakePair( a, b ) );
      }
    };
    if ( activeHandle >= 0 && activeHandle < m_handles.size() )
    {
      projectSegments( m_handles[activeHandle].movingEdges, movingSegs );
      projectSegments( m_handles[activeHandle].fixedEdges, fixedSegs );
    }
    m_overlay->updateHandles3D( viewport, centers, activeCenterIndex, movingSegs, fixedSegs );
  }

protected:
  bool eventFilter( QObject *watched, QEvent *event ) override
  {
    if ( watched != m_canvas || !m_dock || !m_canvas || !m_canvas->cameraController() )
      return QObject::eventFilter( watched, event );

    if ( event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress )
    {
      const auto *key = static_cast<QKeyEvent *>( event );
      if ( key->key() == Qt::Key_Escape )
      {
        if ( event->type() == QEvent::KeyPress ) m_dock->stopFineTune3D();
        event->accept();
        return true;
      }
      if ( key->matches( QKeySequence::Undo ) )
      {
        if ( event->type() == QEvent::KeyPress ) undoLastResize();
        event->accept();
        return true;
      }
    }
    else if ( event->type() == QEvent::Leave )
    {
      if ( m_dragHandle < 0 )
      {
        m_hoverHandle = -1;
        m_canvas->cameraController()->setEnabled( true );
        m_canvas->setCursor( Qt::OpenHandCursor );
        QToolTip::hideText();
        refreshOverlay();
      }
    }
    else if ( event->type() == QEvent::Resize )
    {
      refreshOverlay();
    }
    else if ( event->type() == QEvent::MouseMove )
    {
      const auto *mouse = static_cast<QMouseEvent *>( event );
      if ( m_dragHandle >= 0 )
      {
        m_canvas->cameraController()->setEnabled( false );
        const QPointF drag = QPointF( mouse->pos() ) - m_dragStartScreen;
        const double delta = ParamModelerFaceFit::Handle3D::changeForScreenDrag( drag, m_dragScreenTangent );
        applyHandleDelta( m_dragBeforeState, m_dragHandleSpec, delta, 0, mouse->pos() );
        event->accept();
        return true;
      }
      if ( mouse->buttons() == Qt::NoButton )
      {
        const int hit = hitHandleAt( mouse->pos() );
        if ( hit != m_hoverHandle )
        {
          m_hoverHandle = hit;
          m_wheelDelta = 0;
        }
        if ( hit >= 0 && hit < m_handles.size() )
        {
          m_canvas->cameraController()->setEnabled( false );
          m_canvas->setCursor( Qt::SizeAllCursor );
          const QString label = QCoreApplication::translate( "ParamModelerDock", m_handles[hit].label );
          const QString hint = m_dock->tr( "%1\nDrag or scroll wheel to adjust. Orange moves, purple stays fixed. Ctrl+Z to undo." ).arg( label );
          QToolTip::showText( m_canvas->mapToGlobal( mouse->pos() + QPoint( 14, 14 ) ), hint );
        }
        else
        {
          m_canvas->cameraController()->setEnabled( true );
          m_canvas->setCursor( Qt::OpenHandCursor );
          QToolTip::hideText();
        }
        refreshOverlay();
      }
    }
    else if ( event->type() == QEvent::MouseButtonPress )
    {
      const auto *mouse = static_cast<QMouseEvent *>( event );
      if ( mouse->button() == Qt::LeftButton )
      {
        const int hit = hitHandleAt( mouse->pos() );
        if ( hit >= 0 && hit < m_handles.size() )
        {
          const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
          m_dragBeforeState = faceFitState( m_dock, m_dock->ui, controls );
          syncUndoHistory( m_dragBeforeState );
          const QMatrix4x4 modelToWorld = currentModelToWorld( m_dragBeforeState );
          const auto *camera = m_canvas->cameraController()->camera();
          QPointF screenPos, screenTangent;
          double depth = 0;
          if ( m_handles[hit].projectToScreen( modelToWorld, camera->viewMatrix(), camera->projectionMatrix(),
                                               m_canvas->size(), screenPos, screenTangent, depth ) )
          {
            m_dragHandle = hit;
            m_hoverHandle = hit;
            m_dragHandleSpec = m_handles[hit];
            m_dragStartScreen = mouse->pos();
            m_dragScreenTangent = screenTangent;
            m_canvas->cameraController()->setEnabled( false );
            m_canvas->setCursor( Qt::ClosedHandCursor );
            refreshOverlay();
            event->accept();
            return true;
          }
        }
      }
    }
    else if ( event->type() == QEvent::MouseButtonRelease )
    {
      const auto *mouse = static_cast<QMouseEvent *>( event );
      if ( m_dragHandle >= 0 && mouse->button() == Qt::LeftButton )
      {
        const QPointF drag = QPointF( mouse->pos() ) - m_dragStartScreen;
        const double delta = ParamModelerFaceFit::Handle3D::changeForScreenDrag( drag, m_dragScreenTangent );
        applyHandleDelta( m_dragBeforeState, m_dragHandleSpec, delta, 0, mouse->pos() );
        const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
        const auto applied = faceFitState( m_dock, m_dock->ui, controls );
        recordUndo( m_dragBeforeState, applied );
        m_dragHandle = -1;
        m_hoverHandle = hitHandleAt( mouse->pos() );
        m_canvas->cameraController()->setEnabled( m_hoverHandle < 0 );
        m_canvas->setCursor( m_hoverHandle >= 0 ? Qt::SizeAllCursor : Qt::OpenHandCursor );
        if ( m_dock->m_fitTimer ) m_dock->m_fitTimer->stop();
        m_dock->updateFitEvaluation();
        refreshOverlay();
        event->accept();
        return true;
      }
    }
    else if ( event->type() == QEvent::Wheel )
    {
      const auto *wheel = static_cast<QWheelEvent *>( event );
      if ( m_dragHandle >= 0 )
      {
        event->accept();
        return true;
      }
      const QPoint pos = wheel->position().toPoint();
      const int hit = m_hoverHandle >= 0 ? m_hoverHandle : hitHandleAt( pos );
      if ( hit >= 0 && hit < m_handles.size() )
      {
        m_canvas->cameraController()->setEnabled( false );
        m_wheelDelta += wheel->angleDelta().y();
        const int steps = m_wheelDelta / 120;
        m_wheelDelta %= 120;
        if ( steps != 0 )
        {
          const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
          const auto before = faceFitState( m_dock, m_dock->ui, controls );
          syncUndoHistory( before );
          applyHandleDelta( before, m_handles[hit], 0.0, steps, pos );
          const auto applied = faceFitState( m_dock, m_dock->ui, controls );
          recordUndo( before, applied );
        }
        event->accept();
        return true;
      }
      m_canvas->cameraController()->setEnabled( true );
    }
    return QObject::eventFilter( watched, event );
  }

private:
  QMatrix4x4 currentModelToWorld( const FaceFitState &state ) const
  {
    QMatrix4x4 modelToWorld;
    const QgsVector3D origin = m_canvas->mapSettings()->origin();
    modelToWorld.translate( float( state.translation[0] - origin.x() ),
                            float( state.translation[1] - origin.y() ),
                            float( state.translation[2] - origin.z() ) );
    modelToWorld.rotate( float( state.rotation[0] ), 1, 0, 0 );
    modelToWorld.rotate( float( state.rotation[1] ), 0, 1, 0 );
    modelToWorld.rotate( float( state.rotation[2] ), 0, 0, 1 );
    return modelToWorld;
  }

  int hitHandleAt( const QPoint &pos )
  {
    if ( !m_dock || !m_canvas || !m_canvas->mapSettings() || !m_canvas->cameraController() || !m_dock->m_realtimeModelLoaded )
      return -1;
    const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
    const auto state = faceFitState( m_dock, m_dock->ui, controls );
    const QMatrix4x4 modelToWorld = currentModelToWorld( state );
    const auto *camera = m_canvas->cameraController()->camera();
    return ParamModelerFaceFit::nearestHandle3D( m_handles, pos, modelToWorld, camera->viewMatrix(),
                                                 camera->projectionMatrix(), m_canvas->size(), 11.0 );
  }

  void syncUndoHistory( const FaceFitState &current )
  {
    if ( !m_undoStack.isEmpty() && !( current == m_lastApplied ) )
      m_undoStack.clear();
  }

  void recordUndo( const FaceFitState &before, const FaceFitState &after )
  {
    if ( before == after ) return;
    syncUndoHistory( before );
    m_undoStack.append( before );
    m_lastApplied = after;
  }

  void applyStateToDock( const FaceFitState &state, const FaceFitControls &controls )
  {
    auto *ui = m_dock->ui;
    const QScopedValueRollback<bool> suspend( m_dock->m_suspendHeightCompensation, true );
    const QScopedValueRollback<bool> anchor( m_dock->m_anchorLockCompensating, true );
    if ( !state.profileParameters.isEmpty() )
    {
      const auto parameters = faceFitProfileControls( profileType( state.primitive ), ui );
      for ( int i = 0; i < parameters.size(); ++i )
        parameters[i]->setValue( state.profileParameters[i] );
      m_dock->setPoseTranslate( state.translation[0], state.translation[1], state.translation[2] );
    }
    else if ( controls[0] )
    {
      for ( int i = 0; i < 3; ++i )
        controls[i]->setValue( state.dimensions[i] );
      if ( auto *ratio = faceFitWallRatio( state.primitive, ui ) )
        ratio->setValue( state.wallFraction );
      if ( state.primitive == QLatin1String( "GableRoofHouse" ) )
        ui->spinBoxGRRidgeRatio->setValue( state.ridgeFraction );
      if ( state.primitive == QLatin1String( "FlatTopHipRoofHouse" ) )
      {
        ui->spinBoxTPRTopLength->setValue( state.roofTop.width() );
        ui->spinBoxTPRTopWidth->setValue( state.roofTop.height() );
        m_dock->m_tpTopPosition = state.roofTopPosition;
      }
      else if ( state.primitive == QLatin1String( "ShortRidgeHipRoofHouse" ) )
      {
        ui->spinBoxAGHRidgeLength->setValue( state.roofTop.width() );
        ui->spinBoxAGHRidgeOffset->setValue( state.ridgeFraction );
        m_dock->m_aghRidgePositionX = state.roofTopPosition.x();
      }
      else if ( state.primitive == QLatin1String( "LShapedHouse" ) )
      {
        ui->spinBoxLWingRatio->setValue( state.notch.x() );
        ui->spinBoxLWingWidthRatio->setValue( state.notch.y() );
      }
      else if ( state.primitive == QLatin1String( "RecessedRoofHouse" ) )
      {
        ui->spinBoxICInnerLength->setValue( state.roofTop.width() );
        ui->spinBoxICInnerWidth->setValue( state.roofTop.height() );
        ui->spinBoxICOffsetX->setValue( state.roofTopPosition.x() );
        ui->spinBoxICOffsetY->setValue( state.roofTopPosition.y() );
        ui->spinBoxICInnerHeight->setValue( state.recessDepth );
      }
      m_dock->setPoseTranslate( state.translation[0], state.translation[1], state.translation[2] );
    }
    m_dock->retargetAnchorLockToCurrentPosition();
    m_dock->onUpdatePreview();
    if ( m_dragHandle >= 0 )
    {
      if ( m_dock->m_fitTimer ) m_dock->m_fitTimer->stop();
    }
    else
    {
      if ( m_dock->m_fitTimer ) m_dock->m_fitTimer->stop();
      m_dock->updateFitEvaluation();
    }
    refreshOverlay();
  }

  void undoLastResize()
  {
    const auto controls = faceFitControls( m_dock->primitiveType(), m_dock->ui );
    const auto current = faceFitState( m_dock, m_dock->ui, controls );
    syncUndoHistory( current );
    if ( m_undoStack.isEmpty() ) return;
    const FaceFitState previous = m_undoStack.takeLast();
    m_lastApplied = previous;
    applyStateToDock( previous, controls );
  }

  void applyHandleDelta( const FaceFitState &before, const ParamModelerFaceFit::Handle3D &handle,
                         double delta, int wheelSteps, const QPoint &cursorPos )
  {
    using namespace ParamModelerFaceFit;
    auto *ui = m_dock->ui;
    const auto controls = faceFitControls( before.primitive, ui );
    FaceFitState after = before;
    QVector3D originShift;
    QString limit;
    const auto noteLimit = [&limit, dock = m_dock]( double requested, double minVal, double maxVal, const QString &reason = {} ) {
      if ( requested < minVal - 1e-8 || requested > maxVal + 1e-8 )
        limit = reason.isEmpty() ? dock->tr( "Dimension limit reached." ) : reason;
    };

    if ( handle.kind == Handle3DKind::ProfileParameter )
    {
      const auto type = profileType( before.primitive );
      const auto parameters = faceFitProfileControls( type, ui );
      const int parameter = handle.parameter;
      if ( parameter < 0 || parameter >= parameters.size() ) return;
      const auto *spin = parameters[parameter];
      double minimum = spin->minimum(), maximum = spin->maximum();
      if ( minimum == 0 && !( ( type == ProfileType::Dome && parameter == 3 ) ||
                              ( type == ProfileType::Tower && parameter == CurvedRise ) ) )
        minimum = std::pow( 10.0, -spin->decimals() );
      const auto &values = before.profileParameters;
      int pairedHeight = -1;
      if ( type == ProfileType::Tower )
      {
        const double eaveUnit = std::pow( 10.0, -parameters[EaveRadius]->decimals() );
        if ( parameter == BodyRadius ) maximum = std::min( maximum, values[EaveRadius] - eaveUnit );
        if ( parameter == EaveRadius ) minimum = std::max( minimum, std::max( values[BodyRadius], values[TopRadius] ) + eaveUnit );
        if ( parameter == CurvedHeight ) minimum = std::max( minimum, 4.0 * values[CurvedRise] );
        if ( parameter == BodyHeight ) pairedHeight = EaveThickness;
        if ( parameter == CurvedHeight ) pairedHeight = ConeHeight;
        if ( pairedHeight >= 0 )
        {
          const auto *paired = parameters[pairedHeight];
          const double sum = values[parameter] + values[pairedHeight];
          minimum = std::max( minimum, sum - paired->maximum() );
          maximum = std::min( maximum, sum - std::max( paired->minimum(), std::pow( 10.0, -paired->decimals() ) ) );
        }
      }
      const bool radial = type == ProfileType::Cylinder || type == ProfileType::Cone || type == ProfileType::Dome;
      const int heightRatio = ( type == ProfileType::Cone || type == ProfileType::Dome ) && parameter == 1 ? 2 :
                              type == ProfileType::AngledGable && parameter == 3 ? 4 : -1;
      const double eaveHeight = heightRatio >= 0 ? values[parameter] * values[heightRatio] : 0;
      if ( heightRatio >= 0 )
      {
        minimum = std::max( minimum, eaveHeight / parameters[heightRatio]->maximum() );
        maximum = std::min( maximum, eaveHeight / parameters[heightRatio]->minimum() );
      }
      const double requested = values[parameter] + ( wheelSteps ? wheelSteps * spin->singleStep() : delta );
      noteLimit( requested, minimum, maximum, ( pairedHeight >= 0 || heightRatio >= 0 ) ? m_dock->tr( "The fixed height limits this adjustment." ) : QString() );
      const double next = boundedFaceFitValue( spin, requested, minimum, maximum );
      const double change = next - values[parameter];
      after.profileParameters[parameter] = next;
      if ( pairedHeight >= 0 ) after.profileParameters[pairedHeight] = values[pairedHeight] - change;
      if ( heightRatio >= 0 ) after.profileParameters[heightRatio] = eaveHeight / next;
      if ( handle.movesMinimum )
      {
        if ( radial )
          originShift[0] = ( handle.tangent.x() < 0 ? -1.0f : 1.0f ) * float( change );
        else
          originShift[parameter] = -float( change );
      }
    }
    else if ( handle.kind == Handle3DKind::WallRatio )
    {
      auto *ratio = faceFitWallRatio( before.primitive, ui );
      if ( !ratio || !controls[2] ) return;
      const double total = before.dimensions[2];
      const double requested = before.wallFraction + ( wheelSteps ? wheelSteps * controls[2]->singleStep() : delta ) / total;
      noteLimit( requested, ratio->minimum(), ratio->maximum(), m_dock->tr( "The fixed height limits this adjustment." ) );
      after.wallFraction = std::clamp( requested, ratio->minimum(), ratio->maximum() );
    }
    else if ( handle.kind == Handle3DKind::RecessDepth )
    {
      const auto *depth = ui->spinBoxICInnerHeight;
      const double requested = before.recessDepth + ( wheelSteps ? wheelSteps * depth->singleStep() : delta );
      noteLimit( requested, std::min( depth->singleStep(), depth->maximum() ), depth->maximum(), m_dock->tr( "The fixed height limits this adjustment." ) );
      after.recessDepth = std::clamp( requested, std::min( depth->singleStep(), depth->maximum() ), depth->maximum() );
    }
    else if ( handle.kind == Handle3DKind::GableRidge )
    {
      const bool shortRidge = before.primitive == QLatin1String( "ShortRidgeHipRoofHouse" );
      const auto *ridge = shortRidge ? ui->spinBoxAGHRidgeOffset : ui->spinBoxGRRidgeRatio;
      const double span = before.dimensions[1];
      const double requested = before.ridgeFraction + ( wheelSteps ? wheelSteps * controls[1]->singleStep() / span : delta );
      noteLimit( requested, ridge->minimum(), ridge->maximum() );
      after.ridgeFraction = boundedFaceFitValue( ridge, requested, ridge->minimum(), ridge->maximum() );
    }
    else if ( handle.kind == Handle3DKind::NotchX || handle.kind == Handle3DKind::NotchY )
    {
      const bool isX = handle.kind == Handle3DKind::NotchX;
      const auto *ratio = isX ? ui->spinBoxLWingRatio : ui->spinBoxLWingWidthRatio;
      const auto *span = isX ? controls[0] : controls[1];
      const double current = isX ? before.notch.x() : before.notch.y();
      const double requested = current + ( wheelSteps ? wheelSteps * span->singleStep() / before.dimensions[isX ? 0 : 1] : delta );
      noteLimit( requested, ratio->minimum(), ratio->maximum() );
      const double next = std::clamp( requested, ratio->minimum(), ratio->maximum() );
      if ( isX ) after.notch.setX( next );
      else after.notch.setY( next );
    }
    else if ( handle.kind == Handle3DKind::ShortRidgeEnd || handle.kind == Handle3DKind::PlatformX || handle.kind == Handle3DKind::PlatformY )
    {
      const bool isY = handle.kind == Handle3DKind::PlatformY;
      const bool shortRidge = handle.kind == Handle3DKind::ShortRidgeEnd;
      const bool recessed = before.primitive == QLatin1String( "RecessedRoofHouse" );
      const auto *spin = shortRidge ? ui->spinBoxAGHRidgeLength :
                         isY ? ( recessed ? ui->spinBoxICInnerWidth : ui->spinBoxTPRTopWidth ) :
                               ( recessed ? ui->spinBoxICInnerLength : ui->spinBoxTPRTopLength );
      const double size = isY ? before.roofTop.height() : before.roofTop.width();
      const double footprint = before.dimensions[isY ? 1 : 0];
      const double position = isY ? before.roofTopPosition.y() : before.roofTopPosition.x();
      const double scale = std::pow( 10.0, spin->decimals() );
      const double origin = ( footprint - size ) * position;
      const double fixedEdge = handle.movesMinimum ? origin + size : origin;
      const double maxSpan = std::min( spin->maximum(), handle.movesMinimum ? fixedEdge : footprint - fixedEdge );
      const double minimum = std::ceil( std::max( spin->minimum(), spin->singleStep() ) * scale - 1e-8 ) / scale;
      const double maximum = std::floor( maxSpan * scale + 1e-8 ) / scale;
      const double requested = size + ( wheelSteps ? wheelSteps * spin->singleStep() : delta );
      noteLimit( requested, minimum, maximum, m_dock->tr( "The outer frame limits this adjustment." ) );
      if ( minimum <= maximum )
      {
        const double nextSize = std::clamp( std::round( requested * scale ) / scale, minimum, maximum );
        if ( nextSize != size )
        {
          const double nextOrigin = handle.movesMinimum ? fixedEdge - nextSize : fixedEdge;
          const double clearance = footprint - nextSize;
          const double nextPos = clearance > 0 ? std::clamp( nextOrigin / clearance, 0.0, 1.0 ) : position;
          if ( isY )
          {
            after.roofTop.setHeight( nextSize );
            after.roofTopPosition.setY( nextPos );
          }
          else
          {
            after.roofTop.setWidth( nextSize );
            after.roofTopPosition.setX( nextPos );
          }
        }
      }
    }
    else if ( handle.kind == Handle3DKind::ExteriorAxis && controls[0] )
    {
      const int axis = handle.parameter;
      const bool movesMinimum = handle.movesMinimum;
      const bool lShaped = before.primitive == QLatin1String( "LShapedHouse" );
      const bool recessed = before.primitive == QLatin1String( "RecessedRoofHouse" );
      const bool lockInset = recessed || before.primitive == QLatin1String( "FlatTopHipRoofHouse" );
      const auto *spin = controls[axis];
      const double span = before.dimensions[axis];
      const double requested = span + ( wheelSteps ? wheelSteps * spin->singleStep() : delta );
      double minimum = spin->singleStep(), maximum = spin->maximum();
      const double featureSize = axis == 0 ? before.roofTop.width() : before.roofTop.height();
      double featureOffset = 0, fixedFraction = 0;
      const QDoubleSpinBox *fractionSpin = nullptr;
      if ( axis < 2 )
      {
        minimum = std::max( minimum, featureSize );
        if ( lockInset )
        {
          const double position = axis == 0 ? before.roofTopPosition.x() : before.roofTopPosition.y();
          featureOffset = ( span - featureSize ) * position;
          minimum = std::max( minimum, minimumSpanAroundFeature( span, featureOffset, featureSize, movesMinimum ) );
        }
        if ( lShaped )
        {
          fixedFraction = axis == 0 ? 1 - before.notch.x() : before.notch.y();
          fractionSpin = axis == 0 ? ui->spinBoxLWingRatio : ui->spinBoxLWingWidthRatio;
        }
      }
      else if ( recessed )
      {
        const double depth = before.recessDepth;
        const double floor = span - depth;
        minimum = movesMinimum ? depth + minimum : floor + ui->spinBoxICInnerHeight->singleStep();
      }
      else if ( ( fractionSpin = faceFitWallRatio( before.primitive, ui ) ) )
        fixedFraction = before.wallFraction;
      if ( fractionSpin )
      {
        const bool reverseRatio = lShaped && axis == 0;
        const double low = reverseRatio ? 1 - fractionSpin->maximum() : fractionSpin->minimum();
        const double high = reverseRatio ? 1 - fractionSpin->minimum() : fractionSpin->maximum();
        const auto range = spanRangeAtFixedFraction( span, fixedFraction, low, high, movesMinimum );
        minimum = std::max( minimum, range.first );
        maximum = std::min( maximum, range.second );
      }
      noteLimit( requested, std::max( minimum, spin->minimum() ), maximum );
      const double next = boundedFaceFitValue( spin, requested, minimum, maximum );
      if ( next != span )
      {
        const double shift = movesMinimum ? span - next : 0;
        after.dimensions[axis] = next;
        originShift[axis] = float( shift );
        if ( axis < 2 && lockInset )
        {
          const double clearance = next - featureSize;
          const double position = clearance > 0 ? std::clamp( ( featureOffset - shift ) / clearance, 0.0, 1.0 ) : 0.0;
          if ( axis == 0 ) after.roofTopPosition.setX( position );
          else after.roofTopPosition.setY( position );
        }
        if ( fractionSpin )
        {
          const double fraction = ( span * fixedFraction - shift ) / next;
          if ( axis == 0 ) after.notch.setX( 1 - fraction );
          else if ( axis == 1 ) after.notch.setY( fraction );
          else after.wallFraction = fraction;
        }
        if ( axis == 2 && recessed && !movesMinimum )
          after.recessDepth += next - span;
      }
    }

    const QVector3D shift = modelRotationMatrix( m_dock ).mapVector( originShift );
    const double tx = before.translation[0] + shift.x();
    const double ty = before.translation[1] + shift.y();
    const double tz = before.translation[2] + shift.z();
    if ( tx < ui->spinBoxTX->minimum() || tx > ui->spinBoxTX->maximum() ||
         ty < ui->spinBoxTY->minimum() || ty > ui->spinBoxTY->maximum() ||
         tz < ui->spinBoxTZ->minimum() || tz > ui->spinBoxTZ->maximum() )
    {
      QToolTip::showText( m_canvas->mapToGlobal( cursorPos + QPoint( 14, 14 ) ),
                          m_dock->tr( "Resize exceeds the model translation range." ) );
      return;
    }
    after.translation = { tx, ty, tz };
    if ( !limit.isEmpty() )
      QToolTip::showText( m_canvas->mapToGlobal( cursorPos + QPoint( 14, 14 ) ), limit );
    if ( !( before == after ) || !( faceFitState( m_dock, ui, controls ) == after ) )
      applyStateToDock( after, controls );
  }

  QPointer<ParamModelerDock> m_dock;
  QPointer<Qgs3DMapCanvas> m_canvas;
  std::unique_ptr<ParamModelerPickOverlay> m_overlay;
  QVector<ParamModelerFaceFit::Handle3D> m_handles;
  int m_hoverHandle = -1;
  int m_dragHandle = -1;
  ParamModelerFaceFit::Handle3D m_dragHandleSpec;
  QPointF m_dragStartScreen;
  QPointF m_dragScreenTangent;
  FaceFitState m_dragBeforeState{};
  QVector<FaceFitState> m_undoStack;
  FaceFitState m_lastApplied{};
  int m_wheelDelta = 0;
  double m_azimuth = 0.0;
};

void ParamModelerDock::stopFineTune3D()
{
  if ( m_fineTune3DTool )
    delete m_fineTune3DTool.data();
  m_fineTune3DTool.clear();
  if ( m_fineTune3DBtn )
    m_fineTune3DBtn->setChecked( false );
}

void ParamModelerDock::refreshFineTune3D()
{
  if ( m_fineTune3DTool )
    m_fineTune3DTool->refreshOverlay();
}

void ParamModelerDock::toggleFineTune3D()
{
  if ( m_fineTune3DTool )
  {
    stopFineTune3D();
    return;
  }
  stopManualTranslate3D();
  if ( !m_realtimeModelLoaded )
    onLoadToQGIS3D( false );
  Qgs3DMapCanvas *canvas = faceFitCanvas( mIface );
  if ( !m_realtimeModelLoaded || !canvas || !canvas->scene() || !canvas->mapSettings() || !canvas->cameraController() )
  {
    if ( m_fineTune3DBtn ) m_fineTune3DBtn->setChecked( false );
    QMessageBox::warning( this, tr( "3D fine-tune" ), tr( "Load a model into a valid 3D view first." ) );
    return;
  }
  m_fineTune3DTool = new ParamModelerFineTune3DTool( this, canvas );
  if ( m_fineTune3DBtn ) m_fineTune3DBtn->setChecked( true );
  updateFitEvaluation();
  canvas->requestActivate();
}

void ParamModelerDock::updateFaceFitView( const QMatrix4x4 &pose, const QVector<int> &fitBuckets )
{
  if ( !m_faceFitView ) return;
  const QString primitive = primitiveType();
  const auto controls = faceFitControls( primitive, ui );
  const auto type = profileType( primitive );
  const bool usesProfile = type != ProfileType::None;
  if ( ( !controls[0] && !usesProfile ) || fitBuckets.isEmpty() )
  {
    m_faceFitView->setProjection( {} );
    m_faceFitStatus->setText( tr( "Load a supported model and its point cloud to fine-tune in 2D." ) );
    return;
  }
  const auto state = faceFitState( this, ui, controls );
  m_faceFitView->syncResizeHistory( state );
  const QMatrix4x4 worldToModel = pose.inverted();
  const double band = m_faceFitBand->value();
  // Keep the selected wall during edits. Re-evaluate when the user enters another view.
  const int face = m_faceFitSelection->currentIndex();
  const bool towerTop = type == ProfileType::Tower && face == 0;
  const auto towerLayer = towerTop ? static_cast<ParamModelerFaceFit::TowerParameter>( m_faceFitTowerLayer->currentData().toInt() )
                                   : ParamModelerFaceFit::BodyRadius;
  const int horizontalAxis = face == 2 ? 1 : 0;
  const int verticalAxis = face == 0 ? 1 : 2;
  const int normalAxis = 3 - horizontalAxis - verticalAxis;
  MeshData mesh;
  ParamModelerFaceFit::ProfileProjection profile;
  if ( usesProfile )
  {
    mesh = BuildMesh::build( primitive, this );
    if ( !mesh.isEmpty() && towerTop )
      profile = ParamModelerFaceFit::projectTowerRadius( state.profileParameters, towerLayer );
    else
      profile = ParamModelerFaceFit::projectProfile( type, state.profileParameters, mesh, face );
  }
  const auto &dimensions = state.dimensions;
  const double wallHeight = dimensions[2] * state.wallFraction;
  const double verticalSpan = dimensions[verticalAxis];
  const bool lShaped = state.primitive == QLatin1String( "LShapedHouse" );
  const double notchX = dimensions[0] * ( 1 - state.notch.x() );
  const double notchY = dimensions[1] * state.notch.y();
  const bool gable = state.primitive == QLatin1String( "GableRoofHouse" );
  const bool flatHip = state.primitive == QLatin1String( "FlatTopHipRoofHouse" );
  const bool shortRidge = state.primitive == QLatin1String( "ShortRidgeHipRoofHouse" );
  const bool recessed = state.primitive == QLatin1String( "RecessedRoofHouse" ) && dimensions[2] > 0;
  const bool hip = flatHip || shortRidge || state.primitive == QLatin1String( "PyramidalRoofHouse" );
  const QSizeF &roofTop = state.roofTop;
  const double xMargin = hip ? 1 - roofTop.width() / dimensions[0] : 0;
  const double yMargin = hip ? 1 - roofTop.height() / dimensions[1] : 0;
  const QPointF topPosition = shortRidge ? QPointF( state.roofTopPosition.x(), state.ridgeFraction ) : state.roofTopPosition;
  const double recessFloor = dimensions[2] - state.recessDepth;
  const QRectF recess( QPointF( ( dimensions[0] - roofTop.width() ) * topPosition.x(),
                               ( dimensions[1] - roofTop.height() ) * topPosition.y() ), roofTop );
  const QRectF recessBand = recess.adjusted( -band, -band, band, band );
  const std::array<double, 4> insets = { xMargin * topPosition.x(), xMargin * ( 1 - topPosition.x() ),
                                         yMargin * topPosition.y(), yMargin * ( 1 - topPosition.y() ) };
  const auto slopeProgress = []( double distance, double inset ) {
    return inset > 0 ? distance / inset : std::numeric_limits<double>::infinity();
  };
  const int lockedSide = face == 0 ? 0 : m_faceFitView->selectedSide( state.primitive, face );
  const bool hasSample = m_faceFitView->hasFaceSample( state.primitive, face, band );
  if ( !hasSample ) m_faceFitView->clearFaceSample();
  const int firstSide = std::max( 0, lockedSide );
  const int lastSide = lockedSide < 0 ? 1 : lockedSide;
  const double wallBand = std::min( band, dimensions[normalAxis] * 0.25 );
  const double alongMargin = std::min( band, dimensions[horizontalAxis] * 0.15 );
  const double wallMargin = std::min( band, wallHeight * 0.15 );
  const double sectionMinimumHeight = wallHeight - std::max( band, dimensions[2] * 0.15 );
  struct SidePoints
  {
    std::array<int, 3> support{}; // Wall interior, visible roof, then all displayed points.
    QVector<int> indices;
  };
  SidePoints sides[2];
  const int pointsToSlice = hasSample || usesProfile ? 0 : m_displayFitPoints.size();
  for ( int i = 0; i < pointsToSlice; ++i )
  {
    const QVector3D local = worldToModel.map( m_displayFitPoints[i] );
    const double x = local[horizontalAxis];
    const double y = local[verticalAxis];
    const double normal = local[normalAxis];
    if ( !std::isfinite( x ) || !std::isfinite( y ) || !std::isfinite( normal ) ) continue;
    double roofZ = dimensions[2];
    double widthFraction = 0;
    double hipProgress = 0;
    std::array<double, 4> hipSlopes{};
    if ( gable || hip )
    {
      widthFraction = std::clamp( local.y() / dimensions[1], 0.0, 1.0 );
      if ( hip )
      {
        const double lengthFraction = std::clamp( local.x() / dimensions[0], 0.0, 1.0 );
        hipSlopes = { slopeProgress( lengthFraction, insets[0] ), slopeProgress( 1 - lengthFraction, insets[1] ),
                      slopeProgress( widthFraction, insets[2] ), slopeProgress( 1 - widthFraction, insets[3] ) };
        hipProgress = *std::min_element( hipSlopes.begin(), hipSlopes.end() );
      }
      const double roofFraction = gable
        ? std::min( widthFraction / state.ridgeFraction, ( 1 - widthFraction ) / ( 1 - state.ridgeFraction ) )
        : std::min( 1.0, hipProgress );
      roofZ = wallHeight + ( dimensions[2] - wallHeight ) * roofFraction;
    }
    const bool nearRoof = std::abs( local.z() - roofZ ) <= band;
    const bool nearRecess = recessed && recessBand.contains( local.x(), local.y() ) &&
                            local.z() >= recessFloor - band && local.z() <= dimensions[2] + band;
    for ( int side = firstSide; side <= lastSide; ++side )
    {
      bool inSlice = nearRoof || nearRecess;
      bool roofSupport = false;
      bool wallSupport = false;
      if ( face != 0 )
      {
        double wall = dimensions[normalAxis];
        if ( lShaped && x > ( face == 1 ? notchX : notchY ) )
          wall = face == 1 ? notchY : notchX;
        const double wallDistance = side == 0 ? normal : wall - normal;
        const bool nearWall = std::abs( wallDistance ) <= band;
        wallSupport = std::abs( wallDistance ) <= wallBand && x >= alongMargin &&
                      x <= dimensions[horizontalAxis] - alongMargin && y >= wallMargin && y <= wallHeight - wallMargin;
        inSlice = nearWall || nearRecess;
        if ( gable && face == 2 )
        {
          // Include the gable end wall below the eaves and the mid-roof cross-section for the roof slopes.
          const bool roofSection = std::abs( normal - dimensions[0] / 2 ) <= band &&
                                   x >= -band && x <= dimensions[1] + band && y >= sectionMinimumHeight;
          inSlice = ( nearWall && y <= wallHeight + band ) || roofSection;
          roofSupport = roofSection && y > wallHeight + wallMargin;
        }
        else if ( gable || hip )
        {
          const double normalFraction = side == 0 ? widthFraction : 1 - widthFraction;
          const bool facingRoof = gable
            ? normalFraction <= ( side == 0 ? state.ridgeFraction : 1 - state.ridgeFraction )
            : hipProgress <= 1.0 && hipSlopes[2 * normalAxis + side] == hipProgress;
          const bool verticalRoof = ( flatHip || shortRidge ) && insets[2 * normalAxis + side] == 0;
          const bool visibleRoof = ( facingRoof && nearRoof && wallDistance >= -band ) ||
                                   ( verticalRoof && nearWall && y <= roofZ + band );
          inSlice = ( nearWall && y <= wallHeight + band ) || visibleRoof;
          roofSupport = visibleRoof && y > wallHeight + wallMargin;
        }
      }
      if ( !inSlice ) continue;
      auto &points = sides[side];
      points.support[0] += wallSupport;
      points.support[1] += roofSupport;
      ++points.support[2];
      points.indices.append( i );
    }
  }
  int chosenSide = lockedSide >= 0 ? lockedSide : ( sides[1].support > sides[0].support ? 1 : 0 );
  QVector<int> indices;
  if ( !hasSample )
  {
    if ( towerTop )
    {
      if ( !mesh.isEmpty() )
        indices = ParamModelerFaceFit::sampleTowerRadius( state.profileParameters, m_displayFitPoints, worldToModel, towerLayer, band );
    }
    else if ( usesProfile )
    {
      auto sample = ParamModelerFaceFit::sampleProfile( mesh, m_displayFitPoints, worldToModel, face, lockedSide, band );
      chosenSide = sample.side;
      indices = std::move( sample.indices );
    }
    else
      indices = std::move( sides[chosenSide].indices );
  }
  auto &view = *m_faceFitView;
  QString localMetrics;
  if ( hasSample || !indices.isEmpty() )
  {
    if ( !usesProfile ) mesh = BuildMesh::build( primitive, this );
    if ( !hasSample )
      view.setFaceSample( std::move( indices ), m_displayFitPoints, band, mesh, pose );
    const auto &initial = view.initialFaceMetrics( m_fitTolerance );
    const auto current = ParamModelerFit::evaluate( mesh, view.faceSample(), pose, m_fitTolerance );
    localMetrics = tr( "Local fit (initial → current, %1 fixed points)\nRMSE %2 → %3 | Within tolerance %4% → %5%" )
                     .arg( current.count ).arg( initial.rmse, 0, 'f', 3 ).arg( current.rmse, 0, 'f', 3 )
                     .arg( initial.percentage( initial.surfaceCount ), 0, 'f', 1 )
                     .arg( current.percentage( current.surfaceCount ), 0, 'f', 1 );
  }
  std::array<QVector<QPointF>, ParamModelerScene3D::kFitGradientStopCount> bucketedPoints;
  for ( int i : view.faceIndices() )
  {
    const QVector3D local = worldToModel.map( m_displayFitPoints[i] );
    const int b = ( i >= 0 && i < fitBuckets.size() )
      ? std::clamp( fitBuckets[i], 0, ParamModelerScene3D::kFitGradientStopCount - 1 )
      : ( ParamModelerScene3D::kFitGradientStopCount - 1 );
    bucketedPoints[b].append( QPointF( local[horizontalAxis], -local[verticalAxis] ) );
  }
  QString status = tr( "Green within 3D fit tolerance, red outside. Face slice: %1 points." ).arg( view.faceIndices().size() );
  if ( towerTop && view.faceIndices().size() < 8 )
  {
    status = tr( "Too few points in this height layer (%1)." ).arg( view.faceIndices().size() );
    localMetrics.clear();
  }
  if ( face != 0 && ( !usesProfile || lockedSide >= 0 || !view.faceIndices().isEmpty() ) )
  {
    const QString direction = ( chosenSide == 0 ? QStringLiteral( "−" ) : QStringLiteral( "+" ) ) +
                              ( normalAxis == 0 ? QStringLiteral( "X" ) : QStringLiteral( "Y" ) );
    status += QLatin1Char( ' ' ) + tr( "Viewing side: %1." ).arg( direction );
  }
  if ( !localMetrics.isEmpty() ) status += QLatin1Char( '\n' ) + localMetrics;
  m_faceFitStatus->setText( status );
  const auto *ratio = faceFitWallRatio( state.primitive, ui );
  const double floorLimit = recessed ? std::min( 0.5, ui->spinBoxICInnerHeight->singleStep() / dimensions[2] ) : 1.0;
  const QRectF outline = usesProfile ? profile.outline.boundingRect()
                                    : QRectF( 0, -verticalSpan, dimensions[horizontalAxis], verticalSpan );
  view.setProjection( outline,
                      std::move( bucketedPoints ), state.primitive, face, state.ridgeFraction,
                      recessed ? recessFloor / dimensions[2] : state.wallFraction,
                      face != 0 && ( lockedSide >= 0 || !view.faceIndices().isEmpty() ) ? chosenSide : -1,
                      recessed ? floorLimit : ratio ? ratio->minimum() : 1.0,
                      recessed ? 1 - floorLimit : ratio ? ratio->maximum() : 1.0, roofTop, topPosition, state.notch, std::move( profile ) );
}

void ParamModelerDock::showFitEvaluationDetails()
{
  if ( m_fitDetailsDialog )
  {
    m_fitDetailsDialog->show();
    m_fitDetailsDialog->raise();
    m_fitDetailsDialog->activateWindow();
    return;
  }
  auto *dialog = new QDialog( this );
  dialog->setAttribute( Qt::WA_DeleteOnClose );
  dialog->setWindowTitle( tr( "Fit statistics" ) );
  auto *layout = new QFormLayout( dialog );
  auto *tolerance = new QDoubleSpinBox( dialog );
  tolerance->setDecimals( 6 );
  tolerance->setRange( 0.000001, 1000000.0 );
  tolerance->setSingleStep( 0.01 );
  tolerance->setValue( m_fitTolerance );
  layout->addRow( tr( "Distance tolerance (scene units):" ), tolerance );
  auto *explanation = new QLabel( tr( "Initial values use the model before fine tuning and remain fixed while editing. Changing tolerance recalculates both initial and current values with the same point sample. Loading a point cloud or a model, changing primitive type, or applying a new prediction starts a new comparison. Surface fit: points within the distance tolerance. Outside/inside describe the current model. These percentages are not parameter accuracy." ), dialog );
  explanation->setWordWrap( true );
  explanation->setMinimumWidth( 360 );
  layout->addRow( explanation );
  auto *details = new QLabel( tr( "Load a model and point cloud to evaluate." ), dialog );
  details->setTextFormat( Qt::PlainText );
  details->setWordWrap( true );
  layout->addRow( details );
  auto *buttons = new QDialogButtonBox( QDialogButtonBox::Close, dialog );
  layout->addRow( buttons );
  connect( buttons, &QDialogButtonBox::rejected, dialog, &QDialog::close );
  connect( tolerance, qOverload<double>( &QDoubleSpinBox::valueChanged ), this, [this]( double value ) {
    m_fitTolerance = value;
    scheduleFitEvaluation();
  } );
  m_fitDetailsDialog = dialog;
  m_fitDetailsLabel = details;
  updateFitEvaluation();
  dialog->show(); // Non-modal: parameters can still be adjusted in the main dock.
}

namespace
{
struct AutoTuneParamEntry
{
  QString label;
  QDoubleSpinBox *spin = nullptr;
  QVector3D axis{ 0, 0, 0 };
  bool isRecessDepth = false;
  bool supportsAlternatingEnds = false;
  bool isRecessInnerSpan = false;
  QDoubleSpinBox *coupledOffsetSpin = nullptr;
  QDoubleSpinBox *coupledOuterOrInnerSpin = nullptr;
};

void assignAutoTuneAxis( Ui::ParamModelerDock *ui, AutoTuneParamEntry &entry )
{
  QDoubleSpinBox *s = entry.spin;
  if ( !ui || !s ) return;
  if ( s == ui->spinBoxCLength || s == ui->spinBoxLTotalLength || s == ui->spinBoxGRLength ||
       s == ui->spinBoxPRLength || s == ui->spinBoxTPRBottomLength || s == ui->spinBoxHCRLength ||
       s == ui->spinBoxAGHLength )
  {
    entry.axis = QVector3D( 1, 0, 0 );
    entry.supportsAlternatingEnds = true;
  }
  else if ( s == ui->spinBoxICLength )
  {
    entry.axis = QVector3D( 1, 0, 0 );
    entry.supportsAlternatingEnds = true;
    entry.coupledOffsetSpin = ui->spinBoxICOffsetX;
    entry.coupledOuterOrInnerSpin = ui->spinBoxICInnerLength;
  }
  else if ( s == ui->spinBoxCWidth || s == ui->spinBoxLTotalWidth || s == ui->spinBoxGRWidth ||
            s == ui->spinBoxPRWidth || s == ui->spinBoxTPRBottomWidth || s == ui->spinBoxHCRWidth ||
            s == ui->spinBoxAGHWidth )
  {
    entry.axis = QVector3D( 0, 1, 0 );
    entry.supportsAlternatingEnds = true;
  }
  else if ( s == ui->spinBoxICWidth )
  {
    entry.axis = QVector3D( 0, 1, 0 );
    entry.supportsAlternatingEnds = true;
    entry.coupledOffsetSpin = ui->spinBoxICOffsetY;
    entry.coupledOuterOrInnerSpin = ui->spinBoxICInnerWidth;
  }
  else if ( s == ui->spinBoxICInnerLength )
  {
    entry.supportsAlternatingEnds = true;
    entry.isRecessInnerSpan = true;
    entry.coupledOffsetSpin = ui->spinBoxICOffsetX;
    entry.coupledOuterOrInnerSpin = ui->spinBoxICLength;
  }
  else if ( s == ui->spinBoxICInnerWidth )
  {
    entry.supportsAlternatingEnds = true;
    entry.isRecessInnerSpan = true;
    entry.coupledOffsetSpin = ui->spinBoxICOffsetY;
    entry.coupledOuterOrInnerSpin = ui->spinBoxICWidth;
  }
  else if ( s == ui->spinBoxTGLength1 )
  {
    // House 2 hinges at x = L1, so only single-end anchoring applies (never alternate both ends).
    entry.axis = QVector3D( 1, 0, 0 );
  }
  else if ( s == ui->spinBoxCHeight || s == ui->spinBoxCylHeight || s == ui->spinBoxLHeight ||
            s == ui->spinBoxConeCylCylHeight || s == ui->spinBoxGRHeightWall || s == ui->spinBoxPRHeightWall ||
            s == ui->spinBoxTPRHeightWall || s == ui->spinBoxHCRHeightWall || s == ui->spinBoxICHeight ||
            s == ui->spinBoxAGHHeightWall || s == ui->spinBoxCylHemiHeight || s == ui->spinBoxFTBodyHeight ||
            s == ui->spinBoxTGHeightWall )
  {
    entry.axis = QVector3D( 0, 0, 1 );
  }
  else if ( s == ui->spinBoxICInnerHeight )
  {
    entry.axis = QVector3D( 0, 0, 1 );
    entry.isRecessDepth = true;
  }
}

QVector<AutoTuneParamEntry> autoTuneParameterEntries( Ui::ParamModelerDock *ui )
{
  QVector<AutoTuneParamEntry> entries;
  if ( !ui || !ui->stackedWidgetParams ) return entries;
  QWidget *page = ui->stackedWidgetParams->currentWidget();
  auto *form = page ? qobject_cast<QFormLayout *>( page->layout() ) : nullptr;
  if ( !form ) return entries;

  for ( int row = 0; row < form->rowCount(); ++row )
  {
    QLayoutItem *labelItem = form->itemAt( row, QFormLayout::LabelRole );
    QLayoutItem *fieldItem = form->itemAt( row, QFormLayout::FieldRole );
    if ( !labelItem || !fieldItem ) continue;
    auto *lbl = qobject_cast<QLabel *>( labelItem->widget() );
    if ( !lbl ) continue;
    QDoubleSpinBox *spin = qobject_cast<QDoubleSpinBox *>( fieldItem->widget() );
    if ( !spin && fieldItem->widget() )
      spin = fieldItem->widget()->findChild<QDoubleSpinBox *>();
    if ( !spin && fieldItem->layout() )
    {
      for ( int i = 0; i < fieldItem->layout()->count(); ++i )
      {
        if ( auto *s = qobject_cast<QDoubleSpinBox *>( fieldItem->layout()->itemAt( i )->widget() ) )
        {
          spin = s;
          break;
        }
      }
    }
    if ( !spin || spin->isReadOnly() || !spin->isEnabled() ) continue;
    QString text = lbl->text().trimmed();
    while ( text.endsWith( QLatin1Char( ':' ) ) || text.endsWith( QChar( 0xFF1A ) ) )
      text.chop( 1 );
    AutoTuneParamEntry entry{ text, spin, QVector3D( 0, 0, 0 ), false };
    assignAutoTuneAxis( ui, entry );
    entries.append( entry );
  }
  return entries;
}

class AnnealingCurveWidget : public QWidget
{
public:
  explicit AnnealingCurveWidget( QWidget *parent = nullptr )
    : QWidget( parent )
  {
    setFixedHeight( 110 );
    setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
  }

  void clearHistory()
  {
    m_candidateRmse.clear();
    m_bestRmse.clear();
    m_phaseMarkers.clear();
    update();
  }

  void addPhaseMarker( int sampleIndex )
  {
    if ( sampleIndex > 0 )
      m_phaseMarkers.append( sampleIndex );
  }

  void appendPoint( double candidateRmse, double bestRmse )
  {
    if ( !std::isfinite( candidateRmse ) || !std::isfinite( bestRmse ) ) return;
    m_candidateRmse.append( candidateRmse );
    m_bestRmse.append( bestRmse );
    update();
  }

protected:
  void paintEvent( QPaintEvent * ) override
  {
    QPainter p( this );
    p.setRenderHint( QPainter::Antialiasing, true );
    const QRectF box = rect().adjusted( 1, 1, -1, -1 );
    p.setPen( QPen( QColor( 216, 224, 234 ), 1 ) );
    p.setBrush( QColor( 250, 252, 255 ) );
    p.drawRoundedRect( box, 4, 4 );

    const QRectF plot = box.adjusted( 42, 16, -10, -18 );
    if ( m_bestRmse.isEmpty() || plot.width() <= 10 || plot.height() <= 10 )
    {
      p.setPen( QColor( 140, 150, 165 ) );
      p.drawText( box, Qt::AlignCenter, QCoreApplication::translate( "ParamModelerDock", "RMSE convergence curve (shown during annealing)" ) );
      return;
    }

    double minV = m_bestRmse.first();
    double maxV = m_candidateRmse.first();
    for ( double v : m_candidateRmse )
    {
      minV = std::min( minV, v );
      maxV = std::max( maxV, v );
    }
    for ( double v : m_bestRmse )
    {
      minV = std::min( minV, v );
      maxV = std::max( maxV, v );
    }
    if ( maxV - minV < 1e-4 )
    {
      maxV += 0.01;
      minV = std::max( 0.0, minV - 0.01 );
    }

    p.setPen( QPen( QColor( 232, 237, 243 ), 1, Qt::DashLine ) );
    p.drawLine( QPointF( plot.left(), plot.top() ), QPointF( plot.right(), plot.top() ) );
    p.drawLine( QPointF( plot.left(), plot.center().y() ), QPointF( plot.right(), plot.center().y() ) );
    p.drawLine( QPointF( plot.left(), plot.bottom() ), QPointF( plot.right(), plot.bottom() ) );

    QFont f = font();
    f.setPixelSize( 10 );
    p.setFont( f );
    p.setPen( QColor( 100, 112, 128 ) );
    p.drawText( QRectF( 4, plot.top() - 6, 36, 14 ), Qt::AlignRight | Qt::AlignVCenter, QString::number( maxV, 'f', 3 ) );
    p.drawText( QRectF( 4, plot.bottom() - 8, 36, 14 ), Qt::AlignRight | Qt::AlignVCenter, QString::number( minV, 'f', 3 ) );

    const int n = m_bestRmse.size();
    auto mapPoint = [&]( int idx, double val ) -> QPointF {
      const double x = n <= 1 ? plot.left() : plot.left() + ( plot.width() * idx ) / ( n - 1 );
      const double ratio = std::clamp( ( val - minV ) / ( maxV - minV ), 0.0, 1.0 );
      const double y = plot.bottom() - ratio * plot.height();
      return QPointF( x, y );
    };

    if ( n >= 2 )
    {
      if ( !m_phaseMarkers.isEmpty() )
      {
        p.setPen( QPen( QColor( 120, 155, 205, 160 ), 1.0, Qt::DashLine ) );
        for ( int markerIdx : m_phaseMarkers )
        {
          if ( markerIdx > 0 && markerIdx < n )
          {
            const double mx = mapPoint( markerIdx, minV ).x();
            p.drawLine( QPointF( mx, plot.top() ), QPointF( mx, plot.bottom() ) );
          }
        }
      }
      QPolygonF candPoly, bestPoly;
      candPoly.reserve( n );
      bestPoly.reserve( n );
      for ( int i = 0; i < n; ++i )
      {
        candPoly.append( mapPoint( i, m_candidateRmse[i] ) );
        bestPoly.append( mapPoint( i, m_bestRmse[i] ) );
      }
      p.setPen( QPen( QColor( 235, 145, 55, 165 ), 1.2 ) );
      p.drawPolyline( candPoly );
      p.setPen( QPen( QColor( 22, 168, 58 ), 2.2 ) );
      p.drawPolyline( bestPoly );
    }
    else
    {
      p.setPen( QPen( QColor( 22, 168, 58 ), 4, Qt::SolidLine, Qt::RoundCap ) );
      p.drawPoint( mapPoint( 0, m_bestRmse[0] ) );
    }

    // Legend
    p.setPen( QColor( 22, 168, 58 ) );
    p.drawText( QRectF( plot.left(), 2, plot.width() * 0.5, 14 ), Qt::AlignLeft | Qt::AlignVCenter,
                QCoreApplication::translate( "ParamModelerDock", "Green: Best RMSE" ) );
    p.setPen( QColor( 215, 120, 30 ) );
    p.drawText( QRectF( plot.center().x(), 2, plot.width() * 0.5, 14 ), Qt::AlignRight | Qt::AlignVCenter,
                QCoreApplication::translate( "ParamModelerDock", "Orange: Trial RMSE" ) );
  }

private:
  QVector<double> m_candidateRmse;
  QVector<double> m_bestRmse;
  QVector<int> m_phaseMarkers;
};
}

void ParamModelerDock::showAutoFineTuneDialog()
{
  if ( m_autoFineTuneDialog )
  {
    m_autoFineTuneDialog->show();
    m_autoFineTuneDialog->raise();
    m_autoFineTuneDialog->activateWindow();
    return;
  }
  if ( !m_realtimeModelLoaded )
    onLoadToQGIS3D( false );
  if ( !m_realtimeModelLoaded || !m_pointCloudLayer || m_fitCloudPoints.isEmpty() )
  {
    QMessageBox::warning( this, tr( "Auto fine-tune" ), tr( "Load a model and its point cloud into the 3D view first." ) );
    return;
  }

  auto *dialog = new QDialog( this );
  dialog->setAttribute( Qt::WA_DeleteOnClose );
  dialog->setWindowTitle( tr( "Auto fine-tune (Simulated Annealing)" ) );
  dialog->setMinimumWidth( 440 );
  m_autoFineTuneDialog = dialog;

  auto *root = new QVBoxLayout( dialog );
  auto *form = new QFormLayout();

  auto *paramCombo = new QComboBox( dialog );
  form->addRow( tr( "Target parameter:" ), paramCombo );

  auto *fixedEndCombo = new QComboBox( dialog );
  auto *fixedEndLabel = new QLabel( tr( "Fixed end:" ), dialog );
  form->addRow( fixedEndLabel, fixedEndCombo );

  auto *rangeSpin = new QDoubleSpinBox( dialog );
  rangeSpin->setDecimals( 3 );
  rangeSpin->setRange( 0.01, 50.0 );
  rangeSpin->setSingleStep( 0.1 );
  rangeSpin->setValue( 2.00 );
  form->addRow( tr( "Search range (±):" ), rangeSpin );

  auto *objectiveCombo = new QComboBox( dialog );
  objectiveCombo->addItem( tr( "Hybrid (minimize RMSE + maximize surface fit)" ),
                           static_cast<int>( ParamModelerFit::AnnealingObjective::HybridRmseAndFit ) );
  objectiveCombo->addItem( tr( "Minimize 3D RMSE" ),
                           static_cast<int>( ParamModelerFit::AnnealingObjective::MinimizeRmse ) );
  objectiveCombo->addItem( tr( "Maximize surface fit rate" ),
                           static_cast<int>( ParamModelerFit::AnnealingObjective::MaximizeSurfaceFit ) );
  form->addRow( tr( "Objective:" ), objectiveCombo );

  auto *iterSpin = new QSpinBox( dialog );
  iterSpin->setRange( 30, 300 );
  iterSpin->setSingleStep( 10 );
  iterSpin->setValue( 100 );
  form->addRow( tr( "Iterations:" ), iterSpin );

  auto *tempSpin = new QDoubleSpinBox( dialog );
  tempSpin->setDecimals( 3 );
  tempSpin->setRange( 0.01, 2.0 );
  tempSpin->setSingleStep( 0.05 );
  tempSpin->setValue( 0.25 );
  form->addRow( tr( "Initial temperature:" ), tempSpin );

  root->addLayout( form );

  auto *curveWidget = new AnnealingCurveWidget( dialog );
  root->addWidget( curveWidget );

  auto *progressBar = new QProgressBar( dialog );
  progressBar->setRange( 0, 100 );
  progressBar->setValue( 0 );
  root->addWidget( progressBar );

  auto *statusLabel = new QLabel( dialog );
  statusLabel->setWordWrap( true );
  statusLabel->setStyleSheet( QStringLiteral( "padding: 6px; background: #f7f9fc; border: 1px solid #dce3ec; border-radius: 4px;" ) );
  root->addWidget( statusLabel );

  auto *btnRow = new QHBoxLayout();
  auto *startBtn = new QPushButton( tr( "Start annealing" ), dialog );
  auto *stopBtn = new QPushButton( tr( "Stop" ), dialog );
  auto *restoreBtn = new QPushButton( tr( "Restore before tune" ), dialog );
  auto *closeBtn = new QPushButton( tr( "Close" ), dialog );
  stopBtn->setEnabled( false );
  restoreBtn->setEnabled( false );
  btnRow->addWidget( startBtn );
  btnRow->addWidget( stopBtn );
  btnRow->addWidget( restoreBtn );
  btnRow->addStretch();
  btnRow->addWidget( closeBtn );
  root->addLayout( btnRow );

  struct RunnerState
  {
    QVector<AutoTuneParamEntry> entries;
    AutoTuneParamEntry activeEntry;
    QPointer<QDoubleSpinBox> activeSpin;
    QPointer<QToolButton> dirButton;
    bool running = false;
    bool hasSnapshot = false;
    double snapshotValue = 0.0;
    double snapshotTx = 0.0;
    double snapshotTy = 0.0;
    double snapshotTz = 0.0;
    double snapshotOffsetRatio = 0.0;
    QVector3D snapshotRemainder;

    double stageBaseValue = 0.0;
    double stageBaseTx = 0.0;
    double stageBaseTy = 0.0;
    double stageBaseTz = 0.0;
    double stageBaseOffsetRatio = 0.0;
    QVector3D stageBaseRemainder;

    bool alternateMode = false;
    int step = 0;
    int maxSteps = 100;
    int warmSteps = 12;
    int refineSteps = 10;
    int pass1End = 42;
    int pass2End = 84;
    int pass3Mid = 92;
    int stagnationSteps = 0;
    double minBound = 0.0;
    double maxBound = 1.0;
    double precisionUnit = 0.01;
    double searchHalfRange = 2.0;
    double initialTemp = 0.25;
    double temperature = 0.25;
    double coolingRate = 0.94;
    double pass2CoolingRate = 0.94;
    double derivative = 0.0; // 0.0 = lower fixed, 1.0 = upper fixed, 0.5 = center fixed (for recess: -1.0, 0.0, -0.5)
    double firstDeriv = 0.0;
    double secondDeriv = 1.0;
    ParamModelerFit::AnnealingObjective objective = ParamModelerFit::AnnealingObjective::HybridRmseAndFit;

    bool hasAxialQuantiles = false;
    QVector3D worldUnitAxis{ 0, 0, 0 };
    double cloudAxialLow = 0.0;
    double cloudAxialHigh = 0.0;

    double initialValue = 0.0;
    ParamModelerFit::Metrics initialMetrics;
    double currentValue = 0.0;
    double currentEnergy = 1e9;
    double bestValue = 0.0;
    double bestTx = 0.0;
    double bestTy = 0.0;
    double bestTz = 0.0;
    double bestOffsetRatio = 0.0;
    double bestEnergy = 1e9;
    ParamModelerFit::Metrics bestMetrics;
    QRandomGenerator rng{ 42 };
  };
  auto state = std::make_shared<RunnerState>();

  auto evaluateCurrentDock = [this]( QVector<int> *outBuckets = nullptr ) -> ParamModelerFit::Metrics {
    const MeshData mesh = BuildMesh::build( this->primitiveType(), this );
    QMatrix4x4 pose;
    pose.translate( poseTranslateX(), poseTranslateY(), poseTranslateZ() );
    pose.rotate( poseRotateX(), 1, 0, 0 );
    pose.rotate( poseRotateY(), 0, 1, 0 );
    pose.rotate( poseRotateZ(), 0, 0, 1 );
    return ParamModelerFit::evaluate( mesh, m_fitCloudPoints, pose, m_fitTolerance,
                                      outBuckets ? m_displayFitPoints : QVector<QVector3D>(), nullptr, outBuckets );
  };

  auto evaluateCandidateEnergy = [this, state]( const ParamModelerFit::Metrics &m, double spanValue ) -> double {
    double e = ParamModelerFit::annealingEnergy( m, m_fitTolerance, state->objective );
    if ( state->hasAxialQuantiles && state->activeEntry.supportsAlternatingEnds && state->activeEntry.axis.lengthSquared() > 0.0f )
    {
      const QVector3D posePos( static_cast<float>( poseTranslateX() ),
                               static_cast<float>( poseTranslateY() ),
                               static_cast<float>( poseTranslateZ() ) );
      const double originProj = static_cast<double>( QVector3D::dotProduct( posePos, state->worldUnitAxis ) );
      e += ParamModelerFit::axialOverhangPenalty( originProj, spanValue,
                                                  state->cloudAxialLow, state->cloudAxialHigh, m_fitTolerance );
    }
    return e;
  };

  // Apply candidate value relative to the current stage baseline so translation never drifts or suffers from rounding loss.
  auto applyCandidateValue = [this, state]( double candidateValue ) -> double {
    if ( !state->activeSpin ) return candidateValue;
    const QScopedValueRollback<bool> suspendHeight( m_suspendHeightCompensation, true );
    const QScopedValueRollback<bool> suspendAnchor( m_anchorLockCompensating, true );

    double boundedCandidate = candidateValue;
    if ( state->activeEntry.isRecessInnerSpan && state->activeEntry.coupledOuterOrInnerSpin )
    {
      const double outerVal = state->activeEntry.coupledOuterOrInnerSpin->value();
      const double oldMovable = std::max( 0.0, outerVal - state->stageBaseValue );
      const double baseStart = state->stageBaseOffsetRatio * oldMovable;
      double maxValid = outerVal;
      if ( state->derivative <= 0.25 )
        maxValid = std::max( state->activeSpin->minimum(), outerVal - baseStart );
      else if ( state->derivative >= 0.75 )
        maxValid = std::max( state->activeSpin->minimum(), baseStart + state->stageBaseValue );
      else
        maxValid = std::max( state->activeSpin->minimum(),
                             std::min( 2.0 * ( baseStart + 0.5 * state->stageBaseValue ),
                                       2.0 * ( outerVal - ( baseStart + 0.5 * state->stageBaseValue ) ) ) );
      boundedCandidate = std::min( boundedCandidate, maxValid );
    }

    state->activeSpin->setValue( boundedCandidate );
    if ( m_previewTimer ) m_previewTimer->stop();
    if ( m_fitTimer ) m_fitTimer->stop();
    const double actualVal = state->activeSpin->value();

    if ( state->activeEntry.isRecessInnerSpan && state->activeEntry.coupledOffsetSpin && state->activeEntry.coupledOuterOrInnerSpin )
    {
      const double outerVal = state->activeEntry.coupledOuterOrInnerSpin->value();
      const double oldMovable = std::max( 0.0, outerVal - state->stageBaseValue );
      const double baseStart = state->stageBaseOffsetRatio * oldMovable;
      const double newStart = baseStart + ( state->stageBaseValue - actualVal ) * state->derivative;
      const double newMovable = std::max( 0.0, outerVal - actualVal );
      const double newRatio = newMovable > 1e-6 ? std::clamp( newStart / newMovable, 0.0, 1.0 ) : 0.0;
      state->activeEntry.coupledOffsetSpin->setValue( newRatio );
    }
    else if ( state->activeEntry.axis.lengthSquared() > 0.0f )
    {
      const double offset = ( state->stageBaseValue - actualVal ) * state->derivative;
      const QVector3D worldDelta = modelRotationMatrix( this ).mapVector( state->activeEntry.axis * static_cast<float>( offset ) ) + state->stageBaseRemainder;
      const double tx = std::clamp( state->stageBaseTx + worldDelta.x(), ui->spinBoxTX->minimum(), ui->spinBoxTX->maximum() );
      const double ty = std::clamp( state->stageBaseTy + worldDelta.y(), ui->spinBoxTY->minimum(), ui->spinBoxTY->maximum() );
      const double tz = std::clamp( state->stageBaseTz + worldDelta.z(), ui->spinBoxTZ->minimum(), ui->spinBoxTZ->maximum() );
      setPoseTranslate( tx, ty, tz );

      if ( state->activeEntry.coupledOffsetSpin && state->activeEntry.coupledOuterOrInnerSpin && !state->activeEntry.isRecessInnerSpan )
      {
        const double innerVal = state->activeEntry.coupledOuterOrInnerSpin->value();
        const double oldMovable = std::max( 0.0, state->stageBaseValue - innerVal );
        const double baseStart = state->stageBaseOffsetRatio * oldMovable;
        const double newStart = baseStart - offset;
        const double newMovable = std::max( 0.0, actualVal - innerVal );
        const double newRatio = newMovable > 1e-6 ? std::clamp( newStart / newMovable, 0.0, 1.0 ) : 0.0;
        state->activeEntry.coupledOffsetSpin->setValue( newRatio );
      }
    }
    return actualVal;
  };

  auto derivativeForMode = []( const AutoTuneParamEntry &entry, ParamModelerFit::AnnealingFixedMode mode ) -> double {
    if ( entry.axis.lengthSquared() <= 0.0f && !entry.isRecessInnerSpan ) return 0.0;
    if ( entry.isRecessDepth )
    {
      if ( mode == ParamModelerFit::AnnealingFixedMode::KeepLowerEndFixed ) return -1.0;
      if ( mode == ParamModelerFit::AnnealingFixedMode::KeepCenterFixed ) return -0.5;
      return 0.0;
    }
    if ( mode == ParamModelerFit::AnnealingFixedMode::KeepUpperEndFixed ) return 1.0;
    if ( mode == ParamModelerFit::AnnealingFixedMode::KeepCenterFixed ) return 0.5;
    return 0.0;
  };

  auto computeStageBounds = [this, state]( double centerVal ) {
    if ( !state->activeSpin ) return;
    QDoubleSpinBox *spin = state->activeSpin;
    double minB = std::max( spin->minimum(), centerVal - state->searchHalfRange );
    double maxB = std::min( spin->maximum(), centerVal + state->searchHalfRange );
    if ( minB == 0.0 && spin->minimum() == 0.0 && spin != ui->spinBoxICOffsetX && spin != ui->spinBoxICOffsetY &&
         spin != ui->spinBoxCylHemiBulge && spin != ui->spinBoxFTMiddleRise )
    {
      minB = std::max( minB, state->precisionUnit );
    }
    if ( state->activeEntry.coupledOuterOrInnerSpin && !state->activeEntry.isRecessInnerSpan )
      minB = std::max( minB, state->activeEntry.coupledOuterOrInnerSpin->value() + std::max( 0.02, state->precisionUnit ) );
    // Guard cross-spinbox range bindings so trial steps never clamp dependent spinboxes on RecessedRoofHouse or CurvedRoofRoundHouse.
    if ( spin == ui->spinBoxICHeight )
      minB = std::max( minB, ui->spinBoxICInnerHeight->value() + 0.01 );
    else if ( spin == ui->spinBoxFTBaseRadius )
      maxB = std::min( maxB, ui->spinBoxFTEaveRadius->value() - 0.001 );
    else if ( spin == ui->spinBoxFTEaveRadius )
      minB = std::max( minB, std::max( ui->spinBoxFTBaseRadius->value() + 0.001, ui->spinBoxFTMiddleTopRadius->value() + 0.01 ) );
    else if ( spin == ui->spinBoxFTMiddleHeight )
      minB = std::max( minB, ui->spinBoxFTMiddleRise->value() * 4.0 );
    if ( minB > maxB )
    {
      minB = centerVal;
      maxB = centerVal;
    }
    state->minBound = minB;
    state->maxBound = maxB;
  };

  auto commitBestToStageBaseline = [state, computeStageBounds]( double newDeriv ) {
    state->stageBaseValue = state->bestValue;
    state->stageBaseTx = state->bestTx;
    state->stageBaseTy = state->bestTy;
    state->stageBaseTz = state->bestTz;
    state->stageBaseOffsetRatio = state->bestOffsetRatio;
    state->stageBaseRemainder = QVector3D();
    state->derivative = newDeriv;
    state->currentValue = state->bestValue;
    state->currentEnergy = state->bestEnergy;
    computeStageBounds( state->stageBaseValue );
  };

  auto formatStatus = [this, state]( const QString &header, double curVal, const ParamModelerFit::Metrics &curMetrics ) -> QString {
    return tr( "%1\n"
               "Value: %2 → Best %3 (Current %4)\n"
               "RMSE: %5 → Best %6 (Current %7)\n"
               "Surface fit: %8% → Best %9% (Current %10%)" )
      .arg( header )
      .arg( state->initialValue, 0, 'f', 3 )
      .arg( state->bestValue, 0, 'f', 3 )
      .arg( curVal, 0, 'f', 3 )
      .arg( state->initialMetrics.rmse, 0, 'f', 4 )
      .arg( state->bestMetrics.rmse, 0, 'f', 4 )
      .arg( curMetrics.rmse, 0, 'f', 4 )
      .arg( state->initialMetrics.percentage( state->initialMetrics.surfaceCount ), 0, 'f', 1 )
      .arg( state->bestMetrics.percentage( state->bestMetrics.surfaceCount ), 0, 'f', 1 )
      .arg( curMetrics.percentage( curMetrics.surfaceCount ), 0, 'f', 1 );
  };

  auto canRestoreHistory = [this]() -> bool {
    return !m_autoFineTuneHistory.isEmpty() &&
           m_autoFineTuneHistory.back().primitive == this->primitiveType();
  };

  auto syncParameterUi = [this, paramCombo, fixedEndCombo, fixedEndLabel, rangeSpin, restoreBtn, statusLabel, curveWidget, state, evaluateCurrentDock, canRestoreHistory]() {
    if ( state->running ) return;
    restoreBtn->setEnabled( canRestoreHistory() );
    const int idx = paramCombo->currentIndex();
    if ( idx < 0 || idx >= state->entries.size() ) return;
    state->activeEntry = state->entries[idx];
    QDoubleSpinBox *spin = state->activeEntry.spin;
    state->activeSpin = spin;
    if ( !spin ) return;

    state->dirButton = spin->parentWidget()
      ? spin->parentWidget()->findChild<QToolButton *>( spin->objectName() + QStringLiteral( "Direction" ) )
      : nullptr;
    const bool hasAxis = state->activeEntry.axis.lengthSquared() > 0.0f || state->activeEntry.isRecessInnerSpan;
    fixedEndCombo->blockSignals( true );
    fixedEndCombo->clear();
    fixedEndLabel->setVisible( true );
    fixedEndCombo->setVisible( true );
    if ( state->activeEntry.supportsAlternatingEnds )
    {
      fixedEndCombo->setEnabled( true );
      fixedEndCombo->addItem( tr( "Alternate both ends (calibrate both ends & size, Recommended)" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::AlternateBothEnds ) );
      fixedEndCombo->addItem( tr( "Auto-select single fixed end" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::AutoBestEnd ) );
      fixedEndCombo->addItem( tr( "Keep lower/left/bottom end fixed" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepLowerEndFixed ) );
      fixedEndCombo->addItem( tr( "Keep upper/right/top end fixed" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepUpperEndFixed ) );
      fixedEndCombo->addItem( tr( "Keep center fixed (symmetric resize)" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepCenterFixed ) );
      fixedEndCombo->setCurrentIndex( 0 );
    }
    else if ( hasAxis )
    {
      fixedEndCombo->setEnabled( true );
      fixedEndCombo->addItem( tr( "Auto-select best fixed end (Recommended)" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::AutoBestEnd ) );
      fixedEndCombo->addItem( tr( "Keep lower/left/bottom end fixed" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepLowerEndFixed ) );
      fixedEndCombo->addItem( tr( "Keep upper/right/top end fixed" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepUpperEndFixed ) );
      fixedEndCombo->addItem( tr( "Keep center fixed (symmetric resize)" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepCenterFixed ) );
      fixedEndCombo->setCurrentIndex( 0 );
    }
    else
    {
      fixedEndCombo->setEnabled( false );
      fixedEndCombo->addItem( tr( "Symmetric / local parameter (keep center or base fixed)" ),
                              static_cast<int>( ParamModelerFit::AnnealingFixedMode::KeepCenterFixed ) );
      fixedEndCombo->setCurrentIndex( 0 );
    }
    fixedEndCombo->blockSignals( false );

    const double span = spin->maximum() - spin->minimum();
    const bool isRatio = span <= 2.0;
    const bool isAngle = spin == ui->spinBoxTGAngle;
    rangeSpin->setDecimals( spin->decimals() );
    rangeSpin->setSingleStep( spin->singleStep() * 5.0 );
    rangeSpin->setValue( isRatio ? 0.25 : ( isAngle ? 18.0 : std::clamp( spin->value() * 0.25, 1.50, 6.00 ) ) );

    curveWidget->clearHistory();
    const auto m = evaluateCurrentDock();
    state->initialValue = spin->value();
    state->bestValue = spin->value();
    state->initialMetrics = m;
    state->bestMetrics = m;
    statusLabel->setText( tr( "Current %1 = %2 | 3D RMSE: %3 | Surface fit: %4%" )
                            .arg( state->activeEntry.label )
                            .arg( spin->value(), 0, 'f', 3 )
                            .arg( m.rmse, 0, 'f', 4 )
                            .arg( m.percentage( m.surfaceCount ), 0, 'f', 1 ) );
  };

  auto populateParameters = [this, paramCombo, state, syncParameterUi]() {
    if ( state->running ) return;
    state->entries = autoTuneParameterEntries( ui );
    paramCombo->blockSignals( true );
    paramCombo->clear();
    for ( const auto &entry : state->entries )
      paramCombo->addItem( QStringLiteral( "%1 (%2)" ).arg( entry.label ).arg( entry.spin->value(), 0, 'f', 2 ) );
    paramCombo->blockSignals( false );
    syncParameterUi();
  };

  connect( paramCombo, qOverload<int>( &QComboBox::currentIndexChanged ), dialog, [syncParameterUi]( int ) {
    syncParameterUi();
  } );
  connect( fixedEndCombo, qOverload<int>( &QComboBox::currentIndexChanged ), dialog, [state, fixedEndCombo]( int index ) {
    if ( index < 0 || !state->dirButton ) return;
    const auto mode = static_cast<ParamModelerFit::AnnealingFixedMode>( fixedEndCombo->itemData( index ).toInt() );
    if ( mode == ParamModelerFit::AnnealingFixedMode::KeepLowerEndFixed )
      state->dirButton->setChecked( false );
    else if ( mode == ParamModelerFit::AnnealingFixedMode::KeepUpperEndFixed )
      state->dirButton->setChecked( true );
  } );
  connect( ui->comboPrimitive, qOverload<int>( &QComboBox::currentIndexChanged ), dialog, [populateParameters]( int ) {
    populateParameters();
  } );

  auto *stepTimer = new QTimer( dialog );
  stepTimer->setInterval( 22 );

  auto finishAnnealing = [this, state, stepTimer, startBtn, stopBtn, restoreBtn, paramCombo, fixedEndCombo, rangeSpin, objectiveCombo, iterSpin, tempSpin, statusLabel, formatStatus, canRestoreHistory]( bool completed ) {
    stepTimer->stop();
    state->running = false;
    if ( state->activeSpin )
    {
      const QScopedValueRollback<bool> suspendHeight( m_suspendHeightCompensation, true );
      const QScopedValueRollback<bool> suspendAnchor( m_anchorLockCompensating, true );
      state->activeSpin->setValue( state->bestValue );
      if ( m_previewTimer ) m_previewTimer->stop();
      if ( m_fitTimer ) m_fitTimer->stop();
      if ( state->activeEntry.axis.lengthSquared() > 0.0f )
        setPoseTranslate( state->bestTx, state->bestTy, state->bestTz );
      if ( state->activeEntry.coupledOffsetSpin )
        state->activeEntry.coupledOffsetSpin->setValue( state->bestOffsetRatio );
      m_dimensionTranslationRemainder = QVector3D();
      retargetAnchorLockToCurrentPosition();
      const int curIdx = paramCombo->currentIndex();
      if ( curIdx >= 0 && curIdx < state->entries.size() )
        paramCombo->setItemText( curIdx, QStringLiteral( "%1 (%2)" ).arg( state->activeEntry.label ).arg( state->bestValue, 0, 'f', 2 ) );
    }
    onUpdatePreview();
    if ( m_fitTimer ) m_fitTimer->stop();
    updateFitEvaluation();

    startBtn->setEnabled( true );
    stopBtn->setEnabled( false );
    restoreBtn->setEnabled( canRestoreHistory() );
    paramCombo->setEnabled( true );
    fixedEndCombo->setEnabled( state->activeEntry.axis.lengthSquared() > 0.0f || state->activeEntry.isRecessInnerSpan );
    rangeSpin->setEnabled( true );
    objectiveCombo->setEnabled( true );
    iterSpin->setEnabled( true );
    tempSpin->setEnabled( true );

    const QString header = completed
      ? tr( "Simulated annealing finished (%1/%2 steps) — applied best value" ).arg( state->step ).arg( state->maxSteps )
      : tr( "Simulated annealing stopped at step %1/%2 — applied best value so far" ).arg( state->step ).arg( state->maxSteps );
    statusLabel->setText( formatStatus( header, state->bestValue, state->bestMetrics ) );
  };

  connect( stepTimer, &QTimer::timeout, dialog, [this, state, progressBar, statusLabel, curveWidget, evaluateCurrentDock, evaluateCandidateEnergy, formatStatus, finishAnnealing, applyCandidateValue, commitBestToStageBaseline]() {
    if ( !state->running || !state->activeSpin )
    {
      finishAnnealing( false );
      return;
    }
    if ( state->step >= state->maxSteps )
    {
      finishAnnealing( true );
      return;
    }

    ++state->step;
    progressBar->setValue( state->step );

    double candidate = state->currentValue;
    bool inWarmPhase = false;
    bool allowUpwardAccept = false;
    double stepRadius = state->searchHalfRange;
    double activeCoolingRate = state->coolingRate;
    QString phasePrefix;

    if ( state->alternateMode )
    {
      if ( state->step <= state->pass1End )
      {
        const int stageStep = state->step;
        const int stageLen = state->pass1End;
        const int warmEnd = std::clamp( stageLen / 4, 4, 10 );
        const int polishStart = std::max( warmEnd + 1, stageLen - 3 );
        phasePrefix = tr( "[1/3 Fix first end] " );
        if ( stageStep <= warmEnd )
        {
          inWarmPhase = true;
          const double frac = warmEnd <= 1 ? 0.5 : static_cast<double>( stageStep - 1 ) / static_cast<double>( warmEnd - 1 );
          const double jitter = ( state->rng.generateDouble() - 0.5 ) * ( state->maxBound - state->minBound ) / std::max( 2, warmEnd );
          candidate = ParamModelerFit::quantizeAnnealingValue(
            state->minBound + frac * ( state->maxBound - state->minBound ) + jitter,
            state->minBound, state->maxBound, state->precisionUnit );
        }
        else if ( stageStep < polishStart )
        {
          allowUpwardAccept = true;
          const double progress = static_cast<double>( stageStep - warmEnd ) / static_cast<double>( std::max( 1, polishStart - warmEnd ) );
          stepRadius = std::max( state->precisionUnit * 2.0, state->searchHalfRange * ( 1.0 - 0.70 * progress ) );
        }
        else
        {
          const int k = stageStep - polishStart + 1;
          const int offsetSteps = ( ( k + 1 ) / 2 ) * ( ( k % 2 == 1 ) ? 1 : -1 );
          candidate = ParamModelerFit::quantizeAnnealingValue(
            state->bestValue + offsetSteps * state->precisionUnit,
            state->minBound, state->maxBound, state->precisionUnit );
        }
      }
      else if ( state->step <= state->pass2End )
      {
        if ( state->step == state->pass1End + 1 )
        {
          curveWidget->addPhaseMarker( state->step );
          commitBestToStageBaseline( state->secondDeriv );
          state->temperature = std::max( 0.02, state->initialTemp * 0.85 );
          state->stagnationSteps = 0;
        }
        const int stageStep = state->step - state->pass1End;
        const int stageLen = state->pass2End - state->pass1End;
        const int warmEnd = std::clamp( stageLen / 4, 4, 10 );
        const int polishStart = std::max( warmEnd + 1, stageLen - 3 );
        activeCoolingRate = state->pass2CoolingRate;
        phasePrefix = tr( "[2/3 Switch fixed end] " );
        if ( stageStep <= warmEnd )
        {
          inWarmPhase = true;
          const double frac = warmEnd <= 1 ? 0.5 : static_cast<double>( stageStep - 1 ) / static_cast<double>( warmEnd - 1 );
          const double jitter = ( state->rng.generateDouble() - 0.5 ) * ( state->maxBound - state->minBound ) / std::max( 2, warmEnd );
          candidate = ParamModelerFit::quantizeAnnealingValue(
            state->minBound + frac * ( state->maxBound - state->minBound ) + jitter,
            state->minBound, state->maxBound, state->precisionUnit );
        }
        else if ( stageStep < polishStart )
        {
          allowUpwardAccept = true;
          const double progress = static_cast<double>( stageStep - warmEnd ) / static_cast<double>( std::max( 1, polishStart - warmEnd ) );
          stepRadius = std::max( state->precisionUnit * 2.0, state->searchHalfRange * ( 1.0 - 0.70 * progress ) );
        }
        else
        {
          const int k = stageStep - polishStart + 1;
          const int offsetSteps = ( ( k + 1 ) / 2 ) * ( ( k % 2 == 1 ) ? 1 : -1 );
          candidate = ParamModelerFit::quantizeAnnealingValue(
            state->bestValue + offsetSteps * state->precisionUnit,
            state->minBound, state->maxBound, state->precisionUnit );
        }
      }
      else
      {
        if ( state->step == state->pass2End + 1 )
        {
          curveWidget->addPhaseMarker( state->step );
          commitBestToStageBaseline( state->firstDeriv );
          state->stagnationSteps = 0;
        }
        else if ( state->step == state->pass3Mid + 1 )
        {
          commitBestToStageBaseline( state->secondDeriv );
          state->stagnationSteps = 0;
        }
        phasePrefix = tr( "[3/3 Bidirectional polish] " );
        const int k = ( state->step <= state->pass3Mid )
          ? ( state->step - state->pass2End )
          : ( state->step - state->pass3Mid );
        const int offsetSteps = ( ( k + 1 ) / 2 ) * ( ( k % 2 == 1 ) ? 1 : -1 );
        candidate = ParamModelerFit::quantizeAnnealingValue(
          state->bestValue + offsetSteps * state->precisionUnit,
          state->minBound, state->maxBound, state->precisionUnit );
      }
    }
    else
    {
      const int mainEndStep = state->maxSteps - state->refineSteps;
      if ( state->step <= state->warmSteps )
      {
        inWarmPhase = true;
        const double frac = ( state->warmSteps <= 1 )
          ? 0.5
          : static_cast<double>( state->step - 1 ) / static_cast<double>( state->warmSteps - 1 );
        const double jitter = ( state->rng.generateDouble() - 0.5 ) * ( state->maxBound - state->minBound ) / std::max( 2, state->warmSteps );
        candidate = ParamModelerFit::quantizeAnnealingValue(
          state->minBound + frac * ( state->maxBound - state->minBound ) + jitter,
          state->minBound, state->maxBound, state->precisionUnit );
      }
      else if ( state->step <= mainEndStep )
      {
        allowUpwardAccept = true;
        const double saProgress = static_cast<double>( state->step - state->warmSteps ) /
                                  static_cast<double>( std::max( 1, mainEndStep - state->warmSteps ) );
        stepRadius = std::max( state->precisionUnit * 2.0,
                               state->searchHalfRange * ( 1.0 - 0.70 * saProgress ) );
      }
      else
      {
        const int k = state->step - mainEndStep;
        const int offsetSteps = ( ( k + 1 ) / 2 ) * ( ( k % 2 == 1 ) ? 1 : -1 );
        candidate = ParamModelerFit::quantizeAnnealingValue(
          state->bestValue + offsetSteps * state->precisionUnit,
          state->minBound, state->maxBound, state->precisionUnit );
      }
    }

    if ( allowUpwardAccept )
    {
      if ( state->stagnationSteps >= 8 )
      {
        state->currentValue = state->bestValue;
        state->currentEnergy = state->bestEnergy;
        state->temperature = std::max( state->temperature, state->initialTemp * 0.45 );
        state->stagnationSteps = 0;
      }
      const double tempRatio = std::clamp( state->temperature / std::max( 1e-4, state->initialTemp ), 0.02, 1.0 );
      const double delta = ParamModelerFit::cauchyAnnealingDelta( state->rng.generateDouble(), tempRatio, stepRadius );
      candidate = ParamModelerFit::quantizeAnnealingValue(
        state->currentValue + delta, state->minBound, state->maxBound, state->precisionUnit );
      if ( std::abs( candidate - state->currentValue ) < state->precisionUnit * 0.5 )
      {
        const double dir = ( state->rng.generateDouble() < 0.5 ? -1.0 : 1.0 );
        candidate = ParamModelerFit::quantizeAnnealingValue(
          state->currentValue + dir * state->precisionUnit, state->minBound, state->maxBound, state->precisionUnit );
      }
    }

    const double prevVal = state->currentValue;
    const double actualCandidate = applyCandidateValue( candidate );
    const bool refreshColorsNow = ( state->step % 4 == 0 );
    QVector<int> fitBuckets;
    const auto candMetrics = evaluateCurrentDock( refreshColorsNow ? &fitBuckets : nullptr );
    const double candEnergy = evaluateCandidateEnergy( candMetrics, actualCandidate );

    bool improvedBest = false;
    if ( candEnergy < state->bestEnergy - 1e-9 )
    {
      state->bestEnergy = candEnergy;
      state->bestValue = actualCandidate;
      state->bestTx = poseTranslateX();
      state->bestTy = poseTranslateY();
      state->bestTz = poseTranslateZ();
      state->bestOffsetRatio = state->activeEntry.coupledOffsetSpin ? state->activeEntry.coupledOffsetSpin->value() : 0.0;
      state->bestMetrics = candMetrics;
      state->stagnationSteps = 0;
      improvedBest = true;
    }
    else
    {
      ++state->stagnationSteps;
    }

    curveWidget->appendPoint( candMetrics.rmse, state->bestMetrics.rmse );

    const double deltaE = candEnergy - state->currentEnergy;
    const bool accept = inWarmPhase
      ? improvedBest
      : ( ( deltaE <= 0.0 ) ||
          ( allowUpwardAccept && state->temperature > 1e-6 &&
            state->rng.generateDouble() < std::exp( -deltaE / state->temperature ) ) );

    if ( accept )
    {
      state->currentValue = actualCandidate;
      state->currentEnergy = candEnergy;
    }
    else
    {
      applyCandidateValue( prevVal );
    }

    // Always render the current accepted (or best during polishing) state in 3D so the user sees smooth live feedback
    onUpdatePreview();
    if ( m_fitTimer ) m_fitTimer->stop();
    if ( refreshColorsNow && !fitBuckets.isEmpty() )
    {
      ParamModelerScene3D::setPointCloudFitColors( m_pointCloudLayer, fitBuckets );
      updateFaceFitView( modelRotationMatrix( this ), fitBuckets );
    }

    state->temperature *= activeCoolingRate;
    const QString header = phasePrefix + tr( "Annealing step %1/%2 (T = %3)" )
                                           .arg( state->step ).arg( state->maxSteps ).arg( state->temperature, 0, 'f', 4 );
    statusLabel->setText( formatStatus( header, actualCandidate, candMetrics ) );

    if ( state->step >= state->maxSteps )
      finishAnnealing( true );
  } );

  connect( startBtn, &QPushButton::clicked, dialog, [this, state, paramCombo, fixedEndCombo, rangeSpin, objectiveCombo, iterSpin, tempSpin, progressBar, curveWidget, startBtn, stopBtn, restoreBtn, stepTimer, evaluateCurrentDock, evaluateCandidateEnergy, applyCandidateValue, derivativeForMode, computeStageBounds]() {
    const int idx = paramCombo->currentIndex();
    if ( idx < 0 || idx >= state->entries.size() || !state->entries[idx].spin )
      return;
    state->activeEntry = state->entries[idx];
    QDoubleSpinBox *spin = state->activeEntry.spin;
    state->activeSpin = spin;
    state->snapshotValue = spin->value();
    state->snapshotTx = poseTranslateX();
    state->snapshotTy = poseTranslateY();
    state->snapshotTz = poseTranslateZ();
    state->snapshotOffsetRatio = state->activeEntry.coupledOffsetSpin ? state->activeEntry.coupledOffsetSpin->value() : 0.0;
    state->snapshotRemainder = m_dimensionTranslationRemainder;
    state->hasSnapshot = true;

    {
      AutoFineTuneSnapshot snap;
      snap.primitive = this->primitiveType();
      snap.paramLabel = state->activeEntry.label;
      snap.paramValue = spin->value();
      if ( QWidget *page = ui->stackedWidgetParams->currentWidget() )
      {
        for ( QDoubleSpinBox *s : page->findChildren<QDoubleSpinBox *>() )
        {
          if ( s && !s->isReadOnly() )
            snap.pageSpinValues.append( qMakePair( QPointer<QDoubleSpinBox>( s ), s->value() ) );
        }
      }
      snap.tx = state->snapshotTx;
      snap.ty = state->snapshotTy;
      snap.tz = state->snapshotTz;
      snap.rx = poseRotateX();
      snap.ry = poseRotateY();
      snap.rz = poseRotateZ();
      snap.remainder = state->snapshotRemainder;
      while ( m_autoFineTuneHistory.size() >= 20 )
        m_autoFineTuneHistory.removeFirst();
      m_autoFineTuneHistory.push_back( std::move( snap ) );
    }

    state->stageBaseValue = state->snapshotValue;
    state->stageBaseTx = state->snapshotTx;
    state->stageBaseTy = state->snapshotTy;
    state->stageBaseTz = state->snapshotTz;
    state->stageBaseOffsetRatio = state->snapshotOffsetRatio;
    state->stageBaseRemainder = state->snapshotRemainder;

    state->initialValue = spin->value();
    state->currentValue = spin->value();
    state->bestValue = spin->value();
    state->bestTx = state->snapshotTx;
    state->bestTy = state->snapshotTy;
    state->bestTz = state->snapshotTz;
    state->bestOffsetRatio = state->snapshotOffsetRatio;

    state->maxSteps = iterSpin->value();
    state->warmSteps = std::clamp( state->maxSteps / 6, 6, 16 );
    state->refineSteps = std::clamp( state->maxSteps / 8, 6, 12 );
    state->pass1End = std::clamp( ( state->maxSteps * 42 ) / 100, 10, state->maxSteps - 10 );
    state->pass2End = std::clamp( ( state->maxSteps * 84 ) / 100, state->pass1End + 8, state->maxSteps - 4 );
    state->pass3Mid = state->pass2End + std::max( 2, ( state->maxSteps - state->pass2End ) / 2 );
    state->step = 0;
    state->stagnationSteps = 0;
    state->searchHalfRange = rangeSpin->value();
    state->precisionUnit = std::pow( 10.0, -spin->decimals() );
    if ( spin->singleStep() > state->precisionUnit )
      state->precisionUnit = std::min( spin->singleStep(), 0.01 );
    computeStageBounds( state->initialValue );

    state->initialTemp = tempSpin->value();
    state->temperature = state->initialTemp;
    const double endTemp = 0.004;
    state->objective = static_cast<ParamModelerFit::AnnealingObjective>( objectiveCombo->currentData().toInt() );
    state->rng.seed( static_cast<quint32>( QDateTime::currentMSecsSinceEpoch() & 0xFFFFFFFF ) );

    state->hasAxialQuantiles = false;
    if ( state->activeEntry.supportsAlternatingEnds && state->activeEntry.axis.lengthSquared() > 0.0f )
    {
      state->worldUnitAxis = modelRotationMatrix( this ).mapVector( state->activeEntry.axis ).normalized();
      state->hasAxialQuantiles = ParamModelerFit::computeAxialQuantiles(
        m_fitCloudPoints, state->worldUnitAxis, state->cloudAxialLow, state->cloudAxialHigh );
    }

    const auto initM = evaluateCurrentDock();
    const double initE = evaluateCandidateEnergy( initM, state->initialValue );
    state->initialMetrics = initM;
    state->bestMetrics = initM;
    state->currentEnergy = initE;
    state->bestEnergy = initE;

    const auto selectedMode = fixedEndCombo->isEnabled()
      ? static_cast<ParamModelerFit::AnnealingFixedMode>( fixedEndCombo->currentData().toInt() )
      : ParamModelerFit::AnnealingFixedMode::KeepCenterFixed;
    state->alternateMode = state->activeEntry.supportsAlternatingEnds &&
                           selectedMode == ParamModelerFit::AnnealingFixedMode::AlternateBothEnds;

    if ( state->alternateMode )
    {
      // Probe fixing End A (deriv=0) vs End B (deriv=1) first, and start with whichever end has more improvement room.
      double bestFirstDeriv = 0.0;
      double bestProbeEnergy = initE;
      for ( double candDeriv : { 0.0, 1.0 } )
      {
        state->derivative = candDeriv;
        for ( double f : { -0.6, -0.25, 0.25, 0.6 } )
        {
          const double probe = ParamModelerFit::quantizeAnnealingValue(
            state->initialValue + f * state->searchHalfRange, state->minBound, state->maxBound, state->precisionUnit );
          const double actualProbe = applyCandidateValue( probe );
          const auto m = evaluateCurrentDock();
          const double e = evaluateCandidateEnergy( m, actualProbe );
          if ( e < bestProbeEnergy )
          {
            bestProbeEnergy = e;
            bestFirstDeriv = candDeriv;
          }
        }
      }
      state->firstDeriv = bestFirstDeriv;
      state->secondDeriv = 1.0 - bestFirstDeriv;
      state->derivative = state->firstDeriv;
      applyCandidateValue( state->initialValue );
      state->coolingRate = std::pow( 0.005 / std::max( 0.01, state->initialTemp ), 1.0 / std::max( 1, state->pass1End ) );
      state->pass2CoolingRate = std::pow( endTemp / std::max( 0.01, state->initialTemp * 0.85 ),
                                          1.0 / std::max( 1, state->pass2End - state->pass1End ) );
    }
    else if ( ( state->activeEntry.axis.lengthSquared() > 0.0f || state->activeEntry.isRecessInnerSpan ) &&
              selectedMode == ParamModelerFit::AnnealingFixedMode::AutoBestEnd )
    {
      double bestModeDerivative = 0.0;
      double bestModeEnergy = initE;
      for ( auto candMode : { ParamModelerFit::AnnealingFixedMode::KeepLowerEndFixed,
                              ParamModelerFit::AnnealingFixedMode::KeepUpperEndFixed,
                              ParamModelerFit::AnnealingFixedMode::KeepCenterFixed } )
      {
        state->derivative = derivativeForMode( state->activeEntry, candMode );
        for ( double f : { -0.6, -0.25, 0.25, 0.6 } )
        {
          const double probe = ParamModelerFit::quantizeAnnealingValue(
            state->initialValue + f * state->searchHalfRange, state->minBound, state->maxBound, state->precisionUnit );
          const double actualProbe = applyCandidateValue( probe );
          const auto m = evaluateCurrentDock();
          const double e = evaluateCandidateEnergy( m, actualProbe );
          if ( e < bestModeEnergy )
          {
            bestModeEnergy = e;
            bestModeDerivative = state->derivative;
          }
        }
      }
      state->derivative = bestModeDerivative;
      applyCandidateValue( state->initialValue );
      state->coolingRate = std::pow( endTemp / std::max( endTemp * 1.1, state->temperature ), 1.0 / std::max( 1, state->maxSteps ) );
    }
    else
    {
      state->derivative = derivativeForMode( state->activeEntry, selectedMode );
      state->coolingRate = std::pow( endTemp / std::max( endTemp * 1.1, state->temperature ), 1.0 / std::max( 1, state->maxSteps ) );
    }

    curveWidget->clearHistory();
    curveWidget->appendPoint( initM.rmse, initM.rmse );
    progressBar->setRange( 0, state->maxSteps );
    progressBar->setValue( 0 );
    state->running = true;

    startBtn->setEnabled( false );
    stopBtn->setEnabled( true );
    restoreBtn->setEnabled( false );
    paramCombo->setEnabled( false );
    fixedEndCombo->setEnabled( false );
    rangeSpin->setEnabled( false );
    objectiveCombo->setEnabled( false );
    iterSpin->setEnabled( false );
    tempSpin->setEnabled( false );

    stepTimer->start();
  } );

  connect( stopBtn, &QPushButton::clicked, dialog, [finishAnnealing]() {
    finishAnnealing( false );
  } );

  connect( restoreBtn, &QPushButton::clicked, dialog, [this, state, paramCombo, restoreBtn, statusLabel, curveWidget, evaluateCurrentDock, formatStatus, canRestoreHistory]() {
    if ( !canRestoreHistory() || state->running ) return;
    const AutoFineTuneSnapshot snap = m_autoFineTuneHistory.takeLast();
    {
      const QScopedValueRollback<bool> suspendHeight( m_suspendHeightCompensation, true );
      const QScopedValueRollback<bool> suspendAnchor( m_anchorLockCompensating, true );
      for ( const auto &pair : snap.pageSpinValues )
      {
        if ( pair.first )
          pair.first->setValue( pair.second );
      }
      setPoseTranslate( snap.tx, snap.ty, snap.tz );
      ui->spinBoxROmega->setValue( snap.rx );
      ui->spinBoxRPhi->setValue( snap.ry );
      ui->spinBoxRKappa->setValue( snap.rz );
      if ( m_previewTimer ) m_previewTimer->stop();
      if ( m_fitTimer ) m_fitTimer->stop();
    }
    m_dimensionTranslationRemainder = snap.remainder;
    retargetAnchorLockToCurrentPosition();
    onUpdatePreview();
    if ( m_fitTimer ) m_fitTimer->stop();
    updateFitEvaluation();

    for ( int i = 0; i < state->entries.size() && i < paramCombo->count(); ++i )
    {
      if ( state->entries[i].spin )
        paramCombo->setItemText( i, QStringLiteral( "%1 (%2)" ).arg( state->entries[i].label ).arg( state->entries[i].spin->value(), 0, 'f', 2 ) );
    }
    const auto m = evaluateCurrentDock();
    const double restoredVal = state->activeSpin ? state->activeSpin->value() : snap.paramValue;
    state->initialValue = restoredVal;
    state->bestValue = restoredVal;
    state->bestTx = snap.tx;
    state->bestTy = snap.ty;
    state->bestTz = snap.tz;
    state->initialMetrics = m;
    state->bestMetrics = m;
    restoreBtn->setEnabled( canRestoreHistory() );
    curveWidget->clearHistory();
    statusLabel->setText( formatStatus( tr( "Restored to value before annealing" ), restoredVal, m ) );
  } );

  connect( closeBtn, &QPushButton::clicked, dialog, [dialog, state, finishAnnealing]() {
    if ( state->running )
      finishAnnealing( false );
    dialog->close();
  } );

  populateParameters();
  dialog->show();
}

void ParamModelerDock::scheduleFitEvaluation()
{
  if ( !m_fitTimer )
    return;
  if ( !m_realtimeModelLoaded || !m_pointCloudLayer || m_fitCloudPoints.isEmpty() )
  {
    m_fitTimer->stop();
    updateFaceFitView( {}, {} );
    ParamModelerScene3D::setFitMetricText( mIface, QString() );
    ParamModelerScene3D::setPointCloudFitColors( m_pointCloudLayer );
    return;
  }
  if ( !m_fitBaseline )
  {
    const MeshData mesh = BuildMesh::build( this->primitiveType(), this );
    if ( !mesh.isEmpty() )
    {
      QMatrix4x4 pose;
      pose.translate( poseTranslateX(), poseTranslateY(), poseTranslateZ() );
      pose.rotate( poseRotateX(), 1, 0, 0 );
      pose.rotate( poseRotateY(), 0, 1, 0 );
      pose.rotate( poseRotateZ(), 0, 0, 1 );
      m_fitBaseline = QSharedPointer<ParamModelerFit::Baseline>::create( mesh, m_fitCloudPoints, pose );
    }
  }
  if ( !m_fitTimer->isActive() )
    m_fitTimer->start();
}

void ParamModelerDock::updateFitEvaluation()
{
  if ( !m_realtimeModelLoaded || !m_pointCloudLayer || m_fitCloudPoints.isEmpty() )
  {
    if ( m_fitDetailsLabel ) m_fitDetailsLabel->setText( tr( "Load a model and point cloud to evaluate." ) );
    scheduleFitEvaluation();
    return;
  }
  const MeshData mesh = BuildMesh::build( this->primitiveType(), this );
  QMatrix4x4 pose;
  pose.translate( poseTranslateX(), poseTranslateY(), poseTranslateZ() );
  pose.rotate( poseRotateX(), 1, 0, 0 );
  pose.rotate( poseRotateY(), 0, 1, 0 );
  pose.rotate( poseRotateZ(), 0, 0, 1 );
  QVector<int> fitBuckets;
  const auto metrics = ParamModelerFit::evaluate( mesh, m_fitCloudPoints, pose, m_fitTolerance,
                                                m_displayFitPoints, nullptr, &fitBuckets );
  updateFaceFitView( pose, fitBuckets );
  if ( !metrics.count )
  {
    ParamModelerScene3D::setFitMetricText( mIface, QString() );
    ParamModelerScene3D::setPointCloudFitColors( m_pointCloudLayer );
    if ( m_fitDetailsLabel ) m_fitDetailsLabel->setText( tr( "Load a model and point cloud to evaluate." ) );
    return;
  }
  ParamModelerScene3D::setPointCloudFitColors( m_pointCloudLayer, fitBuckets );
  if ( !m_fitBaseline )
    m_fitBaseline = QSharedPointer<ParamModelerFit::Baseline>::create( mesh, m_fitCloudPoints, pose );
  const auto &initial = m_fitBaseline->metrics( m_fitTolerance );
  const QString sides = metrics.solidAvailable
    ? tr( "Current outside: %1% | inside: %2%" ).arg( metrics.percentage( metrics.outsideCount ), 0, 'f', 1 )
        .arg( metrics.percentage( metrics.insideCount ), 0, 'f', 1 )
    : tr( "Inside/outside unavailable: open mesh" );
  QString text = initial.count
    ? tr( "Initial → Current (scene units)\nRMSE %1 → %2\nSurface fit: %3% → %4%\n%5\nTolerance: %6 | N: %7" )
        .arg( initial.rmse, 0, 'f', 3 ).arg( metrics.rmse, 0, 'f', 3 )
        .arg( initial.percentage( initial.surfaceCount ), 0, 'f', 1 )
        .arg( metrics.percentage( metrics.surfaceCount ), 0, 'f', 1 )
        .arg( sides ).arg( m_fitTolerance, 0, 'g', 6 ).arg( metrics.count )
    : tr( "Fit RMSE: %1\nSurface fit: %2%\n%3\nTolerance: %4 | N: %5\nScene units" )
        .arg( metrics.rmse, 0, 'f', 3 ).arg( metrics.percentage( metrics.surfaceCount ), 0, 'f', 1 )
        .arg( sides ).arg( m_fitTolerance, 0, 'g', 6 ).arg( metrics.count );
  text += QLatin1Char( '\n' ) + tr( "Point colors: green within tolerance, red outside tolerance" );
  ParamModelerScene3D::setFitMetricText( mIface, text );
  if ( m_fitDetailsLabel )
    m_fitDetailsLabel->setText( text + tr( "\nCurrent P95: %1\nCurrent surface fit points: %2\nCurrent outside points: %3\nCurrent inside points: %4" )
      .arg( metrics.p95, 0, 'f', 3 ).arg( metrics.surfaceCount )
      .arg( metrics.solidAvailable ? QString::number( metrics.outsideCount ) : tr( "N/A" ) )
      .arg( metrics.solidAvailable ? QString::number( metrics.insideCount ) : tr( "N/A" ) ) );
}

void ParamModelerDock::onLoadExternalPointCloud()
{
  QString filePath = QFileDialog::getOpenFileName(
    this, tr( "Select point cloud file" ), "", tr( "Point Cloud Files (*.ply *.las *.laz *.xyz *.txt *.pts)" )
  );

  if ( filePath.isEmpty() )
    return;

  loadPointCloudToQGIS3D( filePath, true );
}


void ParamModelerDock::enableAnchorLock( AnchorPointMode mode, const QVector3D &worldTarget )
{
  if ( mode == AnchorPointMode::None )
  {
    clearAnchorLock();
    return;
  }
  m_anchorLockMode = mode;
  m_anchorLockWorldTarget = worldTarget;
  auto modeName = []( AnchorPointMode mode ) {
    switch ( mode )
    {
      case AnchorPointMode::GrowthOrigin: return QStringLiteral( "growth-origin" );
      case AnchorPointMode::UpperOrigin: return QStringLiteral( "upper-origin" );
      case AnchorPointMode::TopMinMin: return QStringLiteral( "top-min-x-min-y" );
      case AnchorPointMode::TopMaxMin: return QStringLiteral( "top-max-x-min-y" );
      case AnchorPointMode::TopMinMax: return QStringLiteral( "top-min-x-max-y" );
      case AnchorPointMode::TopMaxMax: return QStringLiteral( "top-max-x-max-y" );
      case AnchorPointMode::TopCenter: return QStringLiteral( "top-center" );
      case AnchorPointMode::None: break;
    }
    return QStringLiteral( "none" );
  };
  DEBUG_LOG( QString( "[AnchorLock] enabled mode=%1 target=(%2,%3,%4)\n" )
               .arg( modeName( mode ) )
               .arg( worldTarget.x(), 0, 'f', 3 )
               .arg( worldTarget.y(), 0, 'f', 3 )
               .arg( worldTarget.z(), 0, 'f', 3 )
               .toStdWString().c_str() );
}

void ParamModelerDock::clearAnchorLock()
{
  if ( m_anchorLockMode != AnchorPointMode::None )
    DEBUG_LOG( L"[AnchorLock] cleared\n" );
  m_anchorLockMode = AnchorPointMode::None;
  m_anchorLockWorldTarget = QVector3D();
}

bool ParamModelerDock::anchorLocalPoint( AnchorPointMode mode, const MeshData &mesh, QVector3D &localPoint ) const
{
  if ( mode == AnchorPointMode::GrowthOrigin )
  {
    localPoint = QVector3D( 0.0f, 0.0f, 0.0f );
    return true;
  }
  if ( mode == AnchorPointMode::UpperOrigin )
    return ParamModelerPicking::upperAnchor( mesh.vertices, localPoint );
  if ( mesh.vertices.isEmpty() )
    return false;

  QVector3D minimum = mesh.vertices.first();
  QVector3D maximum = minimum;
  for ( const QVector3D &v : mesh.vertices )
  {
    minimum.setX( std::min( minimum.x(), v.x() ) );
    minimum.setY( std::min( minimum.y(), v.y() ) );
    minimum.setZ( std::min( minimum.z(), v.z() ) );
    maximum.setX( std::max( maximum.x(), v.x() ) );
    maximum.setY( std::max( maximum.y(), v.y() ) );
    maximum.setZ( std::max( maximum.z(), v.z() ) );
  }

  switch ( mode )
  {
    case AnchorPointMode::TopMinMin:
      localPoint = QVector3D( minimum.x(), minimum.y(), maximum.z() );
      return true;
    case AnchorPointMode::TopMaxMin:
      localPoint = QVector3D( maximum.x(), minimum.y(), maximum.z() );
      return true;
    case AnchorPointMode::TopMinMax:
      localPoint = QVector3D( minimum.x(), maximum.y(), maximum.z() );
      return true;
    case AnchorPointMode::TopMaxMax:
      localPoint = QVector3D( maximum.x(), maximum.y(), maximum.z() );
      return true;
    case AnchorPointMode::TopCenter:
      localPoint = QVector3D( ( minimum.x() + maximum.x() ) * 0.5f,
                              ( minimum.y() + maximum.y() ) * 0.5f,
                              maximum.z() );
      return true;
    default:
      break;
  }
  return false;
}

bool ParamModelerDock::anchorLockLocalPoint( const MeshData &mesh, QVector3D &localPoint ) const
{
  return anchorLocalPoint( m_anchorLockMode, mesh, localPoint );
}

void ParamModelerDock::retargetAnchorLockToCurrentPosition()
{
  if ( m_anchorLockMode == AnchorPointMode::None || m_anchorLockCompensating )
    return;

  const MeshData mesh = BuildMesh::build( this->primitiveType(), this );
  QVector3D localPoint;
  if ( !anchorLockLocalPoint( mesh, localPoint ) )
    return;

  const QVector3D rotated = modelRotationMatrix( this ).map( localPoint );
  m_anchorLockWorldTarget = QVector3D(
    static_cast<float>( poseTranslateX() ) + rotated.x(),
    static_cast<float>( poseTranslateY() ) + rotated.y(),
    static_cast<float>( poseTranslateZ() ) + rotated.z() );
  DEBUG_LOG( QString( "[AnchorLock] retargeted target=(%1,%2,%3)\n" )
               .arg( m_anchorLockWorldTarget.x(), 0, 'f', 3 )
               .arg( m_anchorLockWorldTarget.y(), 0, 'f', 3 )
               .arg( m_anchorLockWorldTarget.z(), 0, 'f', 3 )
               .toStdWString().c_str() );
}

void ParamModelerDock::applyAnchorLockCompensation( const MeshData &mesh )
{
  if ( m_anchorLockMode == AnchorPointMode::None || m_anchorLockCompensating )
    return;

  QVector3D localPoint;
  if ( !anchorLockLocalPoint( mesh, localPoint ) )
    return;

  const QVector3D rotated = modelRotationMatrix( this ).map( localPoint );
  const QVector3D currentWorld(
    static_cast<float>( poseTranslateX() ) + rotated.x(),
    static_cast<float>( poseTranslateY() ) + rotated.y(),
    static_cast<float>( poseTranslateZ() ) + rotated.z() );
  const QVector3D delta = m_anchorLockWorldTarget - currentWorld;
  if ( delta.lengthSquared() < 1e-10f )
    return;

  const double tx = poseTranslateX() + static_cast<double>( delta.x() );
  const double ty = poseTranslateY() + static_cast<double>( delta.y() );
  const double tz = poseTranslateZ() + static_cast<double>( delta.z() );
  if ( tx < ui->spinBoxTX->minimum() || tx > ui->spinBoxTX->maximum() ||
       ty < ui->spinBoxTY->minimum() || ty > ui->spinBoxTY->maximum() ||
       tz < ui->spinBoxTZ->minimum() || tz > ui->spinBoxTZ->maximum() )
  {
    DEBUG_LOG( QString( "[AnchorLock] skipped: compensation out of range delta=(%1,%2,%3)\n" )
                 .arg( delta.x(), 0, 'f', 3 )
                 .arg( delta.y(), 0, 'f', 3 )
                 .arg( delta.z(), 0, 'f', 3 )
                 .toStdWString().c_str() );
    return;
  }

  m_anchorLockCompensating = true;
  setPoseTranslate( tx, ty, tz );
  m_anchorLockCompensating = false;
  DEBUG_LOG( QString( "[AnchorLock] compensated delta=(%1,%2,%3) tx=%4 ty=%5 tz=%6\n" )
               .arg( delta.x(), 0, 'f', 3 )
               .arg( delta.y(), 0, 'f', 3 )
               .arg( delta.z(), 0, 'f', 3 )
               .arg( tx, 0, 'f', 3 )
               .arg( ty, 0, 'f', 3 )
               .arg( tz, 0, 'f', 3 )
               .toStdWString().c_str() );
}
