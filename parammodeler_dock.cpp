/***************************************************************************
  parammodeler_dock.cpp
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

#include "parammodeler_primitive_names.h"
#include "parammodeler_dock.h"
#include "ui_parammodeler_dock.h"
#include "buildmesh.h"
#include "parammodeler_export.h"
#include "exportpointcloud.h"

#include "parammodeler_pcdloader.h"
#include "parammodeler_datasetgen.h"
#include "parammodeler_dlutils.h"
#include "parammodeler_randomizer.h"
#include "parammodeler_pointnet.h"
#include "parammodeler_scene3d.h"
#include "parammodeler_pick3d.h"
#include "parammodeler_pick3d_math.h"
#include "parammodeler_heightcontrol.h"
#include "qgsmessagelog.h"

#include <limits>
#include <algorithm>
#include <cmath>
#include <functional>

#include <QFileInfo>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QTemporaryFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QVector3D>
#include <QMatrix4x4>
#include <QMap>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QDialog>
#include <QCloseEvent>
#include <QObject>
#include <QEvent>
#include <QWheelEvent>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QProgressDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSizePolicy>
#include <QSplitter>
#include <QLabel>
#include <QFontMetrics>
#include <QSlider>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QToolButton>
#include <QCheckBox>
#include <QComboBox>
#include <QProgressBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QPainter>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStringList>
#include <QJsonArray>
#include <QColor>


#include <qgis.h>
#include <qgsapplication.h>
#include <qgisinterface.h>
#include <QgsProject.h>
#include <QgsFeature.h>
#include <QgsGeometry.h>
#include <QgsPoint.h>
#include <QgsLineString.h>
#include <QgsPolygon.h>
#include <qgsmultipolygon.h>


#include <QgsVectorLayer.h>
#include <qgspointcloudlayer.h>
#include <qgssymbol.h>
#include <QgsSingleSymbolRenderer.h>
#include <QgsPolygon3DSymbol.h>
#include <QgsVectorLayer3DRenderer.h>
#include <Qgs3DMapCanvas.h>
#include <qgs3dmapsettings.h>
#include <QgsPoint3DSymbol.h>
#include "qgscoordinatereferencesystem.h"
#include "qgspointcloud3dsymbol.h"
#include "qgspointcloudlayer3drenderer.h"
#include "qgspointcloudindex.h"
#include "qgspointcloudblock.h"
#include "qgspointcloudattribute.h"
#include "qgspointclouddataprovider.h"
#include <qgsphongmaterialsettings.h>
#include <qgs3dtypes.h>
#include <qgsvectorfilewriter.h>
#include <QDateTime>
#include "parammodeler_config.h"
#include <windows.h>
#define DEBUG_LOG( msg ) OutputDebugStringW( msg )

// ============================================================
// 微调辅助：Ctrl+滚轮 = 10x 精调（步长缩小为 1/10）
// 安装到所有 QDoubleSpinBox，在微调时提供更细粒度的控制
// ============================================================
class FineTuneFilter : public QObject
{
public:
    explicit FineTuneFilter( QDoubleSpinBox *spin )
        : QObject( spin ), m_spin( spin ) {}

protected:
    bool eventFilter( QObject * /*obj*/, QEvent *event ) override
    {
        if ( event->type() == QEvent::Wheel )
        {
            QWheelEvent *we = static_cast<QWheelEvent *>( event );
            if ( we->modifiers() & Qt::ControlModifier )
            {
                // 10x 精调
                const double fineStep = m_spin->singleStep() * 0.1;
                const int delta = we->angleDelta().y();
                if ( delta > 0 )
                    m_spin->setValue( m_spin->value() + fineStep );
                else if ( delta < 0 )
                    m_spin->setValue( m_spin->value() - fineStep );
                return true;  // 事件已处理，不再传递
            }
        }
        return false;
    }

private:
    QDoubleSpinBox *m_spin;
};

static void bindSliderSpin( QSlider *slider, QDoubleSpinBox *spin, double multiplier, double maxVal = 100.0, double minVal = 0.0 )
{
  if ( !slider || !spin )
    return;

  spin->setRange( minVal, maxVal );
  spin->setSingleStep( 1.0 / multiplier );

  // Ctrl+滚轮精调（10x 精度）
  spin->installEventFilter( new FineTuneFilter( spin ) );

  slider->setRange( static_cast<int>( minVal * multiplier ), static_cast<int>( maxVal * multiplier ) );
  QObject::connect( slider, &QSlider::valueChanged, spin, [spin, multiplier]( int v ) {
    double val = static_cast<double>( v ) / multiplier;
    if ( std::abs( spin->value() - val ) > 0.0001 )
    {
      spin->setValue( val );
    }
  } );
  QObject::connect( spin, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), slider, [slider, multiplier]( double v ) {
    int val = qRound( v * multiplier );
    if ( slider->value() != val )
    {
      // Updating the coarse slider must not quantize a fine spin-box edit back.
      const QSignalBlocker blocker( slider );
      slider->setValue( val );
    }
  } );
}


ParamModelerDock::ParamModelerDock( QgisInterface *iface, QWidget *parent )
  : QDockWidget( parent )
  , ui( new Ui::ParamModelerDock )
  , mIface( iface )
{
  ui->setupUi( this );
  for ( int i = 0; i < ui->comboPrimitive->count(); ++i )
  {
    const QString type = ParamModelerPrimitiveNames::canonical( ui->comboPrimitive->itemText( i ) );
    ui->comboPrimitive->setItemData( i, type );
    ui->comboPrimitive->setItemText( i, ParamModelerPrimitiveNames::display( type ) );
  }
  m_currentPrimitive = this->primitiveType();
  setWindowTitle( tr( "Parametric Modeler" ) );

  ui->widgetInversionPanel->setVisible( false );
  ui->widgetInversionPanel->setMinimumWidth( 0 );
  ui->widgetInversionPanel->setMaximumWidth( 0 );
  ui->splitterParams->setStretchFactor( 0, 1 );
  ui->splitterParams->setStretchFactor( 1, 0 );
  ui->splitterParams->setSizes( QList<int>() << 1000 << 0 );
  ui->groupBoxParameters->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Preferred );
  ui->stackedWidgetParams->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Preferred );

  initUiControls();
  initDimensionDirectionControls();
  initConnections();
  initPreview();
  initPointNet();
  alignParameterAndTransformRows();

  ui->btnPointNetClassify->setEnabled( false );
  ui->btnInverseParams->setEnabled( false );

  DEBUG_LOG( L"\n[ParamModelerDock] initialization complete\n" );
  DEBUG_LOG( m_currentPrimitive.toStdWString().c_str() );
  DEBUG_LOG( L"\n" );
}

QString ParamModelerDock::primitiveType() const
{
  return ui->comboPrimitive->currentData().toString();
}

void ParamModelerDock::setPrimitiveType( const QString &name )
{
  const int index = ui->comboPrimitive->findData( ParamModelerPrimitiveNames::canonical( name ) );
  if ( index >= 0 ) ui->comboPrimitive->setCurrentIndex( index );
}

ParamModelerDock::~ParamModelerDock()
{
  if ( m_fitTimer )
    m_fitTimer->stop();
  if ( m_previewTimer )
    m_previewTimer->stop();
  delete m_autoFineTuneDialog.data();
  delete m_fitDetailsDialog.data();
  delete m_faceFitDialog.data();
  m_fitCloudPoints.clear();
  m_displayFitPoints.clear();
  m_fitBaseline.clear();
  stopFineTune3D();
  stopManualTranslate3D();
  // Destroy cached Qt3D preview entities directly via QPointer without querying mIface->mapCanvases3D(),
  // which can be partially torn down during QGIS exit.
  ParamModelerScene3D::clearRealtimePreviewMesh( nullptr );
  m_modelLayer = nullptr;
  delete ui;
}

// ======================= init helpers =======================

void ParamModelerDock::initUiControls()
{
  bindSliderSpin( ui->sliderCLength, ui->spinBoxCLength, 100.0, 50.0 );
  bindSliderSpin( ui->sliderCWidth, ui->spinBoxCWidth, 100.0, 50.0 );
  bindSliderSpin( ui->sliderCHeight, ui->spinBoxCHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderCylRadius, ui->spinBoxCylRadius, 100.0, 50.0 );
  bindSliderSpin( ui->sliderCylHeight, ui->spinBoxCylHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderLTotalLength, ui->spinBoxLTotalLength, 100.0, 50.0 );
  bindSliderSpin( ui->sliderLTotalWidth, ui->spinBoxLTotalWidth, 100.0, 50.0 );
  ui->spinBoxLWingRatio->setDecimals( 6 );
  ui->spinBoxLWingWidthRatio->setDecimals( 6 );
  bindSliderSpin( ui->sliderLWingRatio, ui->spinBoxLWingRatio, 100.0, 0.9, 0.2 );
  bindSliderSpin( ui->sliderLWingWidthRatio, ui->spinBoxLWingWidthRatio, 100.0, 0.9, 0.2 );
  bindSliderSpin( ui->sliderLHeight, ui->spinBoxLHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderConeCylRadius, ui->spinBoxConeCylRadius, 100.0, 50.0 );
  bindSliderSpin( ui->sliderConeCylCylHeight, ui->spinBoxConeCylCylHeight, 100.0, 50.0 );
  ui->spinBoxConeCylConeHeight->setDecimals( 6 );
  bindSliderSpin( ui->sliderConeCylConeHeight, ui->spinBoxConeCylConeHeight, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderGRLength, ui->spinBoxGRLength, 100, 50 );
  bindSliderSpin( ui->sliderGRWidth, ui->spinBoxGRWidth, 100, 50 );
  bindSliderSpin( ui->sliderGRHeightWall, ui->spinBoxGRHeightWall, 100.0, 50.0 );
  ui->spinBoxGRHeightRoof->setDecimals( 6 );
  bindSliderSpin( ui->sliderGRHeightRoof, ui->spinBoxGRHeightRoof, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderGRRidgeRatio, ui->spinBoxGRRidgeRatio, 100.0, 0.80, 0.20 );
  bindSliderSpin( ui->sliderPRLength, ui->spinBoxPRLength, 100, 50 );
  bindSliderSpin( ui->sliderPRWidth, ui->spinBoxPRWidth, 100, 50 );
  bindSliderSpin( ui->sliderPRHeightWall, ui->spinBoxPRHeightWall, 100.0, 50.0 );
  ui->spinBoxPRHeightRoof->setDecimals( 6 );
  bindSliderSpin( ui->sliderPRHeightRoof, ui->spinBoxPRHeightRoof, 100.0, 0.90, 0.20 );
  ui->labelPRHeightWall->setText( tr( "Total height:" ) );
  ui->labelPRHeightRoof->setText( tr( "Wall ratio:" ) );
  bindSliderSpin( ui->sliderTPRBottomLength, ui->spinBoxTPRBottomLength, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTPRBottomWidth, ui->spinBoxTPRBottomWidth, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTPRTopLength, ui->spinBoxTPRTopLength, 100, 50 );
  bindSliderSpin( ui->sliderTPRTopWidth, ui->spinBoxTPRTopWidth, 100, 50 );
  bindSliderSpin( ui->sliderTPRHeightWall, ui->spinBoxTPRHeightWall, 100, 50 );
  ui->spinBoxTPRHeightRoof->setDecimals( 6 );
  bindSliderSpin( ui->sliderTPRHeightRoof, ui->spinBoxTPRHeightRoof, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderHCRLength, ui->spinBoxHCRLength, 100, 50 );
  bindSliderSpin( ui->sliderHCRWidth, ui->spinBoxHCRWidth, 100, 50 );
  bindSliderSpin( ui->sliderHCRHeightWall, ui->spinBoxHCRHeightWall, 100.0, 50.0 );
  ui->sliderHCRRadius->hide();
  ui->spinBoxHCRRadius->setReadOnly( true );
  ui->spinBoxHCRRadius->setButtonSymbols( QAbstractSpinBox::NoButtons );
  ui->spinBoxHCRRadius->setRange( 0.0, 25.0 );
  bindSliderSpin( ui->sliderICLength, ui->spinBoxICLength, 100, 50 );
  bindSliderSpin( ui->sliderICWidth, ui->spinBoxICWidth, 100, 50 );
  bindSliderSpin( ui->sliderICHeight, ui->spinBoxICHeight, 100, 50 );
  bindSliderSpin( ui->sliderICInnerLength, ui->spinBoxICInnerLength, 100, 50 );
  bindSliderSpin( ui->sliderICInnerWidth, ui->spinBoxICInnerWidth, 100, 50 );
  bindSliderSpin( ui->sliderICInnerHeight, ui->spinBoxICInnerHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderICOffsetX, ui->spinBoxICOffsetX, 100.0, 1.0, 0.0 );
  bindSliderSpin( ui->sliderICOffsetY, ui->spinBoxICOffsetY, 100.0, 1.0, 0.0 );
  ui->spinBoxICOffsetX->setDecimals( 6 );
  ui->spinBoxICOffsetY->setDecimals( 6 );
  bindSliderSpin( ui->sliderAGHLength, ui->spinBoxAGHLength, 100, 50 );
  bindSliderSpin( ui->sliderAGHWidth, ui->spinBoxAGHWidth, 100, 50 );
  bindSliderSpin( ui->sliderAGHHeightWall, ui->spinBoxAGHHeightWall, 100, 50 );
  ui->spinBoxAGHRoofHeight->setDecimals( 6 );
  bindSliderSpin( ui->sliderAGHRoofHeight, ui->spinBoxAGHRoofHeight, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderAGHRidgeLength, ui->spinBoxAGHRidgeLength, 100.0, 50.0 );
  bindSliderSpin( ui->sliderAGHRidgeOffset, ui->spinBoxAGHRidgeOffset, 100.0, 0.8, 0.2 );
  bindSliderSpin( ui->sliderCylHemiRadius, ui->spinBoxCylHemiRadius, 100, 50 );
  bindSliderSpin( ui->sliderCylHemiHeight, ui->spinBoxCylHemiHeight, 100, 50 );
  ui->spinBoxCylHemiDomeHeight->setDecimals( 6 );
  bindSliderSpin( ui->sliderCylHemiDomeHeight, ui->spinBoxCylHemiDomeHeight, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderCylHemiBulge, ui->spinBoxCylHemiBulge, 100.0, 1.0 );
  bindSliderSpin( ui->sliderFTBaseRadius, ui->spinBoxFTBaseRadius, 100.0, 50.0 );
  bindSliderSpin( ui->sliderFTBodyHeight, ui->spinBoxFTBodyHeight, 1000.0, 50.0, 0.001 );
  bindSliderSpin( ui->sliderFTEaveRadius, ui->spinBoxFTEaveRadius, 1000.0, 60.0 );
  bindSliderSpin( ui->sliderFTEaveThickness, ui->spinBoxFTEaveThickness, 1000.0, 50.0, 0.001 );
  ui->sliderFTEaveThickness->setValue( qRound( ui->spinBoxFTEaveThickness->value() * 1000.0 ) );
  bindSliderSpin( ui->sliderFTMiddleHeight, ui->spinBoxFTMiddleHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderFTMiddleTopRadius, ui->spinBoxFTMiddleTopRadius, 100.0, 60.0 );
  bindSliderSpin( ui->sliderFTMiddleRise, ui->spinBoxFTMiddleRise, 1000.0, 12.5 );
  bindSliderSpin( ui->sliderFTConeHeight, ui->spinBoxFTConeHeight, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTGLength1, ui->spinBoxTGLength1, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTGLength2, ui->spinBoxTGLength2, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTGWidth, ui->spinBoxTGWidth, 100.0, 50.0 );
  bindSliderSpin( ui->sliderTGHeightWall, ui->spinBoxTGHeightWall, 100.0, 50.0 );
  ui->spinBoxTGRoofHeight->setDecimals( 6 );
  bindSliderSpin( ui->sliderTGRoofHeight, ui->spinBoxTGRoofHeight, 100.0, 0.90, 0.20 );
  bindSliderSpin( ui->sliderTGAngle, ui->spinBoxTGAngle, 10.0, 180.0, 135.0 );
  bindSliderSpin( ui->sliderTGRidgeRatio, ui->spinBoxTGRidgeRatio, 100.0, 0.8, 0.2 );

  bindSliderSpin( ui->sliderROmega, ui->spinBoxROmega, 10.0, 180.0, -180.0 );
  bindSliderSpin( ui->sliderRPhi, ui->spinBoxRPhi, 10.0, 180.0, -180.0 );
  bindSliderSpin( ui->sliderRKappa, ui->spinBoxRKappa, 10.0, 180.0, -180.0 );

  bindSliderSpin( ui->sliderTX, ui->spinBoxTX, 10.0, 100.0, -100.0 );
  bindSliderSpin( ui->sliderTY, ui->spinBoxTY, 10.0, 100.0, -100.0 );
  bindSliderSpin( ui->sliderTZ, ui->spinBoxTZ, 10.0, 100.0, -100.0 );
  const auto allowWorldTranslation = [this]( QSlider *slider, QDoubleSpinBox *spin ) {
    spin->setRange( -100000000.0, 100000000.0 );
    QObject::connect( spin, QOverload<double>::of( &QDoubleSpinBox::valueChanged ),
                      slider, [slider]( double value ) {
      slider->setEnabled( value >= -100.0 && value <= 100.0 );
    } );
  };
  allowWorldTranslation( ui->sliderTX, ui->spinBoxTX );
  allowWorldTranslation( ui->sliderTY, ui->spinBoxTY );
  allowWorldTranslation( ui->sliderTZ, ui->spinBoxTZ );

  // Apply dimension limits before height-direction compensation reads the final edit.
  const auto manualRecessEdit = [this]() {
    return !m_suspendHeightCompensation && !m_isUpdating &&
           ui->stackedWidgetParams->currentWidget() == ui->pageIndentedCuboid;
  };
  bindRecessDepthLimit( ui->spinBoxICHeight, ui->spinBoxICInnerHeight,
                        ui->sliderICInnerHeight, ui->sliderICHeight, m_suspendHeightCompensation, manualRecessEdit );
  const auto manualTowerEdit = [this]() {
    return !m_suspendHeightCompensation && !m_isUpdating &&
           ui->stackedWidgetParams->currentWidget() == ui->pageFourStageRoundTower;
  };
  ui->spinBoxFTBodyHeight->setKeyboardTracking( false );
  ui->spinBoxFTEaveThickness->setKeyboardTracking( false );
  bindTowerEaveRadius( ui->spinBoxFTBaseRadius, ui->sliderFTBaseRadius,
                       ui->spinBoxFTEaveRadius, ui->sliderFTEaveRadius, manualTowerEdit );
  bindTowerTopRadius( ui->spinBoxFTEaveRadius, ui->spinBoxFTMiddleTopRadius,
                      ui->sliderFTMiddleTopRadius, ui->sliderFTEaveRadius, manualTowerEdit );
  bindTowerRise( ui->spinBoxFTMiddleHeight, ui->spinBoxFTMiddleRise, ui->sliderFTMiddleRise,
                 ui->sliderFTMiddleHeight, manualTowerEdit );

  ui->labelWidth->setText( tr( "Width:" ) );
  ui->labelHeight->setText( tr( "Height:" ) );
  ui->labelLength->setText( tr( "Length:" ) );
  ui->labelCylRadius->setText( tr( "Radius:" ) );
  ui->labelCylHeight->setText( tr( "Height:" ) );
  ui->labelLTotalLength->setText( tr( "Total length:" ) );
  ui->labelLTotalWidth->setText( tr( "Total width:" ) );
  ui->labelLWingRatio->setText( tr( "Wing length ratio:" ) );
  ui->labelLWingWidthRatio->setText( tr( "Wing width ratio:" ) );
  ui->labelLHeight->setText( tr( "Height:" ) );
  ui->labelConeCylRadius->setText( tr( "Radius:" ) );
  ui->labelConeCylCylHeight->setText( tr( "Total height:" ) );
  ui->labelConeCylConeHeight->setText( tr( "Cylinder ratio:" ) );
  ui->labelGRLength->setText( tr( "Length:" ) );
  ui->labelGRWidth->setText( tr( "Width:" ) );
  ui->labelGRHeightWall->setText( tr( "Total height:" ) );
  ui->labelGRHeightRoof->setText( tr( "Wall ratio:" ) );
  ui->labelGRRidgeRatio->setText( tr( "Ridge ratio:" ) );
  ui->labelPRLength->setText( tr( "Length:" ) );
  ui->labelPRWidth->setText( tr( "Width:" ) );
  ui->labelPRHeightWall->setText( tr( "Total height:" ) );
  ui->labelPRHeightRoof->setText( tr( "Wall ratio:" ) );
  ui->labelTPRBottomLength->setText( tr( "Bottom length:" ) );
  ui->labelTPRBottomWidth->setText( tr( "Bottom width:" ) );
  ui->labelTPRTopLength->setText( tr( "Top length:" ) );
  ui->labelTPRTopWidth->setText( tr( "Top width:" ) );
  ui->labelTPRHeightWall->setText( tr( "Total height:" ) );
  ui->labelTPRHeightRoof->setText( tr( "Wall ratio:" ) );
  ui->labelHCRLength->setText( tr( "Length:" ) );
  ui->labelHCRWidth->setText( tr( "Width:" ) );
  ui->labelHCRHeightWall->setText( tr( "Wall height:" ) );
  ui->labelHCRRadius->setText( tr( "Roof radius:" ) );
  ui->labelCylHemiRadius->setText( tr( "Radius:" ) );
  ui->labelCylHemiHeight->setText( tr( "Total height:" ) );
  ui->labelCylHemiDomeHeight->setText( tr( "Cylinder ratio:" ) );
  ui->labelCylHemiBulge->setText( tr( "Bulge:" ) );
  ui->labelICLength->setText( tr( "Outer length:" ) );
  ui->labelICWidth->setText( tr( "Outer width:" ) );
  ui->labelICHeight->setText( tr( "Outer height:" ) );
  ui->labelICInnerLength->setText( tr( "Inner length:" ) );
  ui->labelICInnerWidth->setText( tr( "Inner width:" ) );
  ui->labelICInnerHeight->setText( tr( "Inner height:" ) );
  ui->labelICOffsetX->setText( tr( "Offset X ratio:" ) );
  ui->labelICOffsetY->setText( tr( "Offset Y ratio:" ) );
  ui->labelAGHLength->setText( tr( "Length:" ) );
  ui->labelAGHWidth->setText( tr( "Width:" ) );
  ui->labelAGHHeightWall->setText( tr( "Total height:" ) );
  ui->labelAGHRoofHeight->setText( tr( "Wall ratio:" ) );
  ui->labelAGHRidgeLength->setText( tr( "Ridge length:" ) );
  ui->labelAGHRidgeOffset->setText( tr( "Ridge ratio:" ) );
  ui->labelFTBaseRadius->setText( tr( "Base radius:" ) );
  ui->labelFTMiddleHeight->setText( tr( "Middle height:" ) );
  ui->labelFTMiddleTopRadius->setText( tr( "Middle top radius:" ) );
  ui->labelFTMiddleRise->setText( tr( "Middle rise (m):" ) );
  ui->labelFTConeHeight->setText( tr( "Cone height:" ) );
  ui->labelTGLength1->setText( tr( "House 1 length:" ) );
  ui->labelTGLength2->setText( tr( "House 2 length:" ) );
  ui->labelTGWidth->setText( tr( "Width:" ) );
  ui->labelTGHeightWall->setText( tr( "Total height:" ) );
  ui->labelTGRoofHeight->setText( tr( "Wall ratio:" ) );
  ui->labelTGAngle->setText( tr( "Angle:" ) );
  ui->labelTGRidgeRatio->setText( tr( "Ridge ratio:" ) );
}

void ParamModelerDock::initDimensionDirectionControls()
{
  auto addDirection = [this]( QDoubleSpinBox *spin, QSlider *slider, const QString &lower,
                             const QString &upper, const QVector3D &axis, bool recess = false ) {
    QHBoxLayout *row = nullptr;
    for ( QHBoxLayout *candidate : spin->parentWidget()->findChildren<QHBoxLayout *>() )
      if ( candidate->indexOf( spin ) >= 0 ) { row = candidate; break; }
    if ( !row ) return;
    const bool horizontal = axis.z() == 0;
    new ParamModelerDimensionDirectionControl( spin, slider, row, recess ? -1.0 : 0.0, recess ? 0.0 : 1.0,
      recess, lower, upper,
      [this, spin] {
        return !m_suspendHeightCompensation && !m_isUpdating &&
               ui->stackedWidgetParams->currentWidget()->isAncestorOf( spin );
      },
      [this, axis, horizontal]( double offset ) {
        if ( offset == 0 )
        {
          retargetAnchorLockToCurrentPosition();
          return true;
        }
        const QVector3D delta = modelRotationMatrix( this ).mapVector( axis * offset ) + m_dimensionTranslationRemainder;
        const double x = poseTranslateX() + delta.x();
        const double y = poseTranslateY() + delta.y();
        const double z = poseTranslateZ() + delta.z();
        if ( x < ui->spinBoxTX->minimum() || x > ui->spinBoxTX->maximum() ||
             y < ui->spinBoxTY->minimum() || y > ui->spinBoxTY->maximum() ||
             z < ui->spinBoxTZ->minimum() || z > ui->spinBoxTZ->maximum() ) return false;
        setPoseTranslate( x, y, z );
        // Preserve sub-centimetre offsets across edits to the rounded position fields.
        m_dimensionTranslationRemainder = QVector3D( x - poseTranslateX(), y - poseTranslateY(), z - poseTranslateZ() );
        if ( horizontal ) retargetAnchorLockToCurrentPosition();
        return true;
      }, horizontal ? Qt::Horizontal : Qt::Vertical );
  };
  const auto addFootprint = [this, &addDirection]( QDoubleSpinBox *length, QSlider *lengthSlider,
                                                  QDoubleSpinBox *width, QSlider *widthSlider ) {
    const QString side = tr( "the local %1 side" );
    addDirection( length, lengthSlider, side.arg( QStringLiteral( "−X" ) ), side.arg( QStringLiteral( "+X" ) ), QVector3D( 1, 0, 0 ) );
    addDirection( width, widthSlider, side.arg( QStringLiteral( "−Y" ) ), side.arg( QStringLiteral( "+Y" ) ), QVector3D( 0, 1, 0 ) );
  };
  addFootprint( ui->spinBoxCLength, ui->sliderCLength, ui->spinBoxCWidth, ui->sliderCWidth );
  addFootprint( ui->spinBoxLTotalLength, ui->sliderLTotalLength, ui->spinBoxLTotalWidth, ui->sliderLTotalWidth );
  addFootprint( ui->spinBoxGRLength, ui->sliderGRLength, ui->spinBoxGRWidth, ui->sliderGRWidth );
  addFootprint( ui->spinBoxPRLength, ui->sliderPRLength, ui->spinBoxPRWidth, ui->sliderPRWidth );
  addFootprint( ui->spinBoxTPRBottomLength, ui->sliderTPRBottomLength, ui->spinBoxTPRBottomWidth, ui->sliderTPRBottomWidth );
  addFootprint( ui->spinBoxHCRLength, ui->sliderHCRLength, ui->spinBoxHCRWidth, ui->sliderHCRWidth );
  addFootprint( ui->spinBoxAGHLength, ui->sliderAGHLength, ui->spinBoxAGHWidth, ui->sliderAGHWidth );

  const auto add = [this, &addDirection]( QDoubleSpinBox *spin, QSlider *slider, const QString &upper,
                                         bool recess = false ) {
    addDirection( spin, slider, recess ? tr( "recess floor" ) : tr( "lower end" ), upper,
                  QVector3D( 0, 0, 1 ), recess );
  };
  add( ui->spinBoxCHeight, ui->sliderCHeight, tr( "top face" ) );
  add( ui->spinBoxCylHeight, ui->sliderCylHeight, tr( "top face" ) );
  add( ui->spinBoxLHeight, ui->sliderLHeight, tr( "top face" ) );
  add( ui->spinBoxConeCylCylHeight, ui->sliderConeCylCylHeight, tr( "cone apex" ) );
  add( ui->spinBoxGRHeightWall, ui->sliderGRHeightWall, tr( "roof ridge" ) );
  add( ui->spinBoxPRHeightWall, ui->sliderPRHeightWall, tr( "roof apex" ) );
  add( ui->spinBoxTPRHeightWall, ui->sliderTPRHeightWall, tr( "roof top face" ) );
  add( ui->spinBoxHCRHeightWall, ui->sliderHCRHeightWall, tr( "eaves and roof" ) );
  add( ui->spinBoxICHeight, ui->sliderICHeight, tr( "outer top face" ) );
  add( ui->spinBoxICInnerHeight, ui->sliderICInnerHeight, tr( "recess rim" ), true );
  add( ui->spinBoxAGHHeightWall, ui->sliderAGHHeightWall, tr( "roof ridge" ) );
  add( ui->spinBoxCylHemiHeight, ui->sliderCylHemiHeight, tr( "dome apex" ) );
  add( ui->spinBoxFTBodyHeight, ui->sliderFTBodyHeight, tr( "eaves and roof" ) );
  add( ui->spinBoxFTMiddleHeight, ui->sliderFTMiddleHeight, tr( "middle section top" ) );
  add( ui->spinBoxFTConeHeight, ui->sliderFTConeHeight, tr( "cone apex" ) );
  add( ui->spinBoxTGHeightWall, ui->sliderTGHeightWall, tr( "roof ridges" ) );
}

void ParamModelerDock::initConnections()
{
  const auto manualRecessEdit = [this]() {
    return !m_suspendHeightCompensation && !m_isUpdating &&
           ui->stackedWidgetParams->currentWidget() == ui->pageIndentedCuboid;
  };
  bindRecessFootprint( ui->spinBoxICInnerLength, ui->sliderICInnerLength,
                       ui->spinBoxICLength, ui->sliderICLength, ui->spinBoxICOffsetX, manualRecessEdit );
  bindRecessFootprint( ui->spinBoxICInnerWidth, ui->sliderICInnerWidth,
                       ui->spinBoxICWidth, ui->sliderICWidth, ui->spinBoxICOffsetY, manualRecessEdit );

  auto syncHCRRadius = [this]() {
    ui->spinBoxHCRRadius->setValue( ui->spinBoxHCRWidth->value() / 2.0 );
  };
  syncHCRRadius();
  connect( ui->spinBoxHCRWidth, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, [syncHCRRadius]( double ) { syncHCRRadius(); } );

  connect( ui->actOBJ, &QAction::triggered, this, &ParamModelerDock::onExportOBJClicked );
  connect( ui->actJSON, &QAction::triggered, this, &ParamModelerDock::onExportJSONClicked );
  ui->actEvaluationCSV->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionFileSave.svg" ) ) );
  connect( ui->actEvaluationCSV, &QAction::triggered, this, &ParamModelerDock::onExportEvaluationCsv );
  const auto updateMenuAvailability = [this]() {
    ui->actLoadedDLPointCloud->setEnabled( !m_inputDataPath.isEmpty() && QFileInfo( m_inputDataPath ).isFile() );
    bool hasSceneContent = m_realtimeModelLoaded || !m_pointCloudLayer.isNull();
    const auto layers = QgsProject::instance()->mapLayers();
    for ( QgsMapLayer *layer : layers )
    {
      const QString name = layer->name();
      hasSceneContent = hasSceneContent
        || name == QStringLiteral( "ParamModeler_Model" )
        || name == QStringLiteral( "ParamModeler_Model_Roof" )
        || name == QStringLiteral( "ParamModeler_Model_Edges" )
        || name == QStringLiteral( "ParamModeler_3D_Anchor" )
        || name.startsWith( QStringLiteral( "External point cloud - " ) );
    }
    ui->actClear3D->setEnabled( hasSceneContent );
  };
  connect( ui->menuDataset, &QMenu::aboutToShow, this, updateMenuAvailability );
  connect( ui->menuLoad3D, &QMenu::aboutToShow, this, updateMenuAvailability );
  updateMenuAvailability();
  QMenu *helpMenu = ui->menuBar->addMenu( tr( "Help" ) );
  QAction *usageAction = helpMenu->addAction( tr( "Plugin usage..." ) );
  usageAction->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionHelpContents.svg" ) ) );
  connect( usageAction, &QAction::triggered, this, [this]() {
    QMessageBox::information(
      this,
      tr( "Plugin usage" ),
      tr( "Basic workflow:\n"
          "1. Load an input point cloud.\n"
          "2. Open Model classification and parameter fitting (PTv3) and classify the point cloud. Choose a building type from the candidates.\n"
          "3. Use Fit and align to load the model and point cloud into 3D and apply automatic alignment.\n"
          "4. Refine placement with Align in 3D (point picking, anchor selection, or Fit corner from three faces...) if needed.\n"
          "5. Fine-tune dimensions and pose in the main panel or via 2D face fit, 3D fine-tune, and Auto fine-tune.\n"
          "6. Export model files or Current evaluation CSV... from the Export menu.\n\n"
          "Fine-tuning tools:\n"
          "- Main panel: Adjust sliders/spinboxes; arrows on dimension rows select the fixed end. RecessedRoofHouse aligns the inner top-left corner independently and keeps it fixed during inner length/width edits (recess depth defaults to keeping its top rim fixed). Reset prediction restores the last DL result.\n"
          "- 2D face fit: View top and two orthogonal side slices, drag edges/handles, scroll to nudge, and undo step by step.\n"
          "- 3D fine-tune: Drag or hover-scroll orange 3D handles directly in the 3D view (the opposite purple anchor edge stays fixed); press Ctrl+Z to undo or Esc to exit.\n"
          "- Auto fine-tune (Simulated Annealing): Optimize one selected parameter with automatic fixed-end selection and a live RMSE convergence curve.\n\n"
          "Menu overview:\n"
          "- Scene: Load current model/point cloud, toggle Wireframe, open Fit statistics and tolerance..., or clear plugin layers.\n"
          "- Align and Fine-tune: Align in 3D submenu (Pick point to align, Fit corner from three faces..., Anchor point; also on right-click of the Align in 3D button) and Fine-tune submenu (2D face fit, 3D fine-tune, Auto fine-tune).\n"
          "- Export / Dataset / Help: Export meshes (OBJ/STL), sampled point clouds (PLY/TXT), JSON or evaluation CSV, manage training datasets, and open this guide.\n\n"
          "Notes:\n"
          "- During fine-tuning, point-cloud colors use an 8-level gradient (green -> yellow -> orange -> red) based on distance relative to tolerance.\n"
          "- Three-face fitting moves the model only; it does not resize or rotate it.\n"
          "- CurvedRoofRoundHouse estimates its horizontal center from full extent, and middle rise is measured in metres above the straight slope at the radial midpoint (up to 1/4 of middle height)." )
    );
  } );
  connect( ui->actPLY, &QAction::triggered, this, &ParamModelerDock::onExportPLYClicked );
  connect( ui->actDLPointCloud, &QAction::triggered, this, &ParamModelerDock::onExportDLPointCloudClicked );
  connect( ui->actLoadedDLPointCloud, &QAction::triggered, this, &ParamModelerDock::onExportLoadedDLPointCloudClicked );
  connect( ui->actDLDataset, &QAction::triggered, this, &ParamModelerDock::onExportDLDatasetClicked );
  connect( ui->actCurrentPrimitiveDLDataset, &QAction::triggered, this, &ParamModelerDock::onExportCurrentPrimitiveDLDatasetClicked );
  connect( ui->actCompleteSelectedDLDatasets, &QAction::triggered, this, &ParamModelerDock::onCompleteSelectedDLDatasetsClicked );
  connect( ui->actMesh, &QAction::triggered, this, &ParamModelerDock::onExportMeshClicked );
  connect( ui->actTo3D, &QAction::triggered, this, [this]() { onLoadToQGIS3D( true ); } );
  connect( ui->actLoadPC, &QAction::triggered, this, &ParamModelerDock::onLoadExternalPointCloud );
  connect( ui->actClear3D, &QAction::triggered, this, [this]() {
    stopManualTranslate3D();
    // 1. 先清理 3D 场景的 settings layers（在删除 QgsProject 之前做）
    const QList<Qgs3DMapCanvas *> canvases = mIface->mapCanvases3D();
    for ( Qgs3DMapCanvas *canvas : canvases )
    {
      if ( !canvas ) continue;
      Qgs3DMapSettings *s = canvas->mapSettings();
      if ( !s ) continue;
      QList<QgsMapLayer *> layers = s->layers();
      // 移除所有插件相关的图层
      layers.erase(
        std::remove_if( layers.begin(), layers.end(),
                        []( QgsMapLayer *l ) {
                          if ( !l ) return true;
                          const QString name = l->name();
                          return name == QStringLiteral( "ParamModeler_Model" )
                              || name == QStringLiteral( "ParamModeler_Model_Roof" )
                              || name == QStringLiteral( "ParamModeler_Model_Edges" )
                              || name == QStringLiteral( "ParamModeler_3D_Anchor" )
                              || name.startsWith( QStringLiteral( "External point cloud - " ) );
                        } ),
        layers.end() );
      s->setLayers( layers );
    }

    // 2. 清除 Qt3D 预览实体 + 从 QgsProject 移除图层
    ParamModelerScene3D::clearAll3DEntities( mIface );

    // 3. 确保点云图层彻底删除
    if ( m_pointCloudLayer )
    {
      QgsProject::instance()->removeMapLayer( m_pointCloudLayer->id() );
      m_pointCloudLayer = nullptr;
    }

    m_realtimeModelLoaded = false;
    m_modelLayer = nullptr;
    resetFitEvaluation();
  } );

  auto schedulePreview = [this]( int ) { schedulePreviewUpdate(); };
  auto schedulePreviewD = [this]( double ) { schedulePreviewUpdate(); };
  auto schedulePoseTranslationPreview = [this]( double ) {
    m_dimensionTranslationRemainder = QVector3D();
    if ( !m_anchorLockCompensating )
      retargetAnchorLockToCurrentPosition();
    schedulePreviewUpdate();
  };
  for ( QDoubleSpinBox *spin : ui->stackedWidgetParams->findChildren<QDoubleSpinBox *>() )
    connect( spin, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, schedulePreviewD );

  connect( ui->spinBoxROmega, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, schedulePreviewD );
  connect( ui->spinBoxRPhi, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, schedulePreviewD );
  connect( ui->spinBoxRKappa, QOverload<double>::of( &QDoubleSpinBox::valueChanged ), this, schedulePreviewD );
  connect( ui->spinBoxTX, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, schedulePoseTranslationPreview );
  connect( ui->spinBoxTY, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, schedulePoseTranslationPreview );
  connect( ui->spinBoxTZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, schedulePoseTranslationPreview );

  connect( ui->sliderCLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylRadius, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderLTotalLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderLTotalWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderLWingRatio, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderLWingWidthRatio, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderLHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderConeCylRadius, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderConeCylCylHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderConeCylConeHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderGRLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderGRWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderGRHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderGRHeightRoof, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderGRRidgeRatio, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderPRLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderPRWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderPRHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderPRHeightRoof, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRBottomLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRBottomWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRTopLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRTopWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTPRHeightRoof, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderHCRLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderHCRWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderHCRHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylHemiRadius, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylHemiHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylHemiDomeHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderCylHemiBulge, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICInnerLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICInnerWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICInnerHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICOffsetX, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderICOffsetY, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHRoofHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHRidgeLength, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderAGHRidgeOffset, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTBaseRadius, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTBodyHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTMiddleHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTMiddleTopRadius, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTMiddleRise, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderFTConeHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGLength1, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGLength2, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGWidth, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGHeightWall, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGRoofHeight, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGAngle, &QSlider::valueChanged, this, schedulePreview );
  connect( ui->sliderTGRidgeRatio, &QSlider::valueChanged, this, schedulePreview );

  connect( ui->comboPrimitive, QOverload<int>::of( &QComboBox::currentIndexChanged ), this, [this]( int ) { onPrimitiveChanged( this->primitiveType() ); } );
  connect( ui->comboPrimitive, &QComboBox::currentTextChanged, this, [this]( const QString & ) { onUpdatePreview(); } );
  connect( ui->btnRandomParams, &QPushButton::clicked, this, &ParamModelerDock::onRandomizeCurrentPrimitive );
  connect( ui->btnWorkflowEstimate, &QPushButton::clicked, this, &ParamModelerDock::onOpenPointCloudEstimateDialog );

  connect( ui->btnLoadPointCloud, &QPushButton::clicked, this, &ParamModelerDock::onLoadInputData );
  connect( ui->btnPointNetClassify, &QPushButton::clicked, this, &ParamModelerDock::onPointNetClassify );
  connect( ui->btnInverseParams, &QPushButton::clicked, this, &ParamModelerDock::onInverseParams );
}

void ParamModelerDock::initPreview()
{
  ui->checkBoxAutoSync->setChecked( false );
  ui->checkBoxAutoSync->setVisible( false );

  m_previewTimer = new QTimer( this );
  m_previewTimer->setSingleShot( true );
  m_previewTimer->setInterval( 33 );
  connect( m_previewTimer, &QTimer::timeout, this, [this]() {
    if ( !m_previewUpdatePending )
      return;
    onUpdatePreview();
  } );
}

void ParamModelerDock::initPointNet()
{
  m_fitTimer = new QTimer( this );
  m_fitTimer->setSingleShot( true );
  m_fitTimer->setInterval( 200 );
  connect( m_fitTimer, &QTimer::timeout, this, &ParamModelerDock::updateFitEvaluation );

  ui->widgetInversionPanel->setVisible( false );
  ui->widgetInversionPanel->setMinimumWidth( 0 );
  ui->widgetInversionPanel->setMaximumWidth( 0 );
  ui->frameInversion->setVisible( false );
  ui->btnWorkflowEstimate->setCheckable( false );
  ui->btnWorkflowEstimate->setFlat( false );
  ui->btnWorkflowEstimate->setStyleSheet( QString() );
  ui->btnWorkflowEstimate->setText( tr( "Model classification and parameter fitting" ) );
  ui->btnWorkflowEstimate->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mIconPointCloudLayer.svg" ) ) );
  ui->btnPointNetClassify->setText( tr( "Classify model" ) );
  ui->btnInverseParams->setText( tr( "Fit parameters" ) );
  ui->labelPointCloudWorkflowTitle->setText( tr( "Point Cloud Tools" ) );

  // 线框模式复选框：移至「点云工具」标题栏右侧，与下方四个并排工具按钮分离
  mWireframeModeCheckBox = ui->checkBoxWireframe;
  mWireframeModeCheckBox->setText( tr( "Wireframe" ) );
  mWireframeModeCheckBox->setChecked( false );
  mWireframeModeCheckBox->setToolTip( tr( "Show only model edges so the point cloud is fully visible during fine-tuning." ) );
  ui->layoutAlignmentButtons->removeWidget( mWireframeModeCheckBox );
  ui->layoutPointCloudWorkflow->removeWidget( ui->labelPointCloudWorkflowTitle );
  auto *workflowHeaderLayout = new QHBoxLayout();
  workflowHeaderLayout->setContentsMargins( 0, 0, 0, 0 );
  workflowHeaderLayout->setSpacing( 6 );
  workflowHeaderLayout->addWidget( ui->labelPointCloudWorkflowTitle );
  workflowHeaderLayout->addStretch( 1 );
  workflowHeaderLayout->addWidget( mWireframeModeCheckBox );
  ui->layoutPointCloudWorkflow->insertLayout( 0, workflowHeaderLayout );
  connect( mWireframeModeCheckBox, &QCheckBox::toggled, this, [this]( bool checked ) {
    ParamModelerScene3D::setWireframeMode( checked );
    if ( m_realtimeModelLoaded )
      onUpdatePreview();
  } );

  // 四个并排功能按钮：3D对齐、二维微调、三维微调、自动微调（样式、最小高度、伸缩比例完全一致）
  ui->layoutAlign3DControls->removeWidget( ui->btnAlign3D );
  ui->layoutAlignmentButtons->removeWidget( ui->widgetAlign3DControls );
  ui->widgetAlign3DControls->setVisible( false );
  ui->btnAlign3DMenu->setVisible( false );

  m_manualTranslate3DBtn = ui->btnAlign3D;
  m_manualTranslate3DBtn->setParent( ui->pointCloudWorkflow );
  m_manualTranslate3DBtn->setText( tr( "Align in 3D" ) );
  m_manualTranslate3DBtn->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/3d.svg" ) ) );
  m_manualTranslate3DBtn->setToolTip( tr( "Move the upper-corner red X (top center for round models) to a 3D cloud point. Right-click or Esc cancels." ) );
  m_manualTranslate3DBtn->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
  m_manualTranslate3DBtn->setMinimumHeight( 24 );
  connect( m_manualTranslate3DBtn, &QPushButton::clicked, this, &ParamModelerDock::startManualTranslate3D );

  ui->btnFaceFit->setText( tr( "2D face fit" ) );
  ui->btnFaceFit->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionScaleFeature.svg" ) ) );
  ui->btnFaceFit->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
  ui->btnFaceFit->setMinimumHeight( 24 );
  connect( ui->btnFaceFit, &QPushButton::clicked, this, &ParamModelerDock::showFaceFitView );

  m_fineTune3DBtn = new QPushButton( tr( "3D fine-tune" ), ui->pointCloudWorkflow );
  m_fineTune3DBtn->setCheckable( true );
  m_fineTune3DBtn->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionVertexTool.svg" ) ) );
  m_fineTune3DBtn->setToolTip( tr( "Drag or scroll on 3D orange handles in the 3D view to adjust model dimensions. Press Ctrl+Z to undo or Esc to exit." ) );
  m_fineTune3DBtn->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
  m_fineTune3DBtn->setMinimumHeight( 24 );
  connect( m_fineTune3DBtn, &QPushButton::clicked, this, &ParamModelerDock::toggleFineTune3D );

  m_autoFineTuneBtn = new QPushButton( tr( "Auto fine-tune" ), ui->pointCloudWorkflow );
  m_autoFineTuneBtn->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionOptions.svg" ) ) );
  m_autoFineTuneBtn->setToolTip( tr( "Select one parameter of the current model and optimize it using Simulated Annealing while keeping other parameters fixed." ) );
  m_autoFineTuneBtn->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
  m_autoFineTuneBtn->setMinimumHeight( 24 );
  connect( m_autoFineTuneBtn, &QPushButton::clicked, this, &ParamModelerDock::showAutoFineTuneDialog );

  ui->layoutAlignmentButtons->removeWidget( ui->btnFaceFit );
  ui->layoutAlignmentButtons->addWidget( m_manualTranslate3DBtn, 1 );
  ui->layoutAlignmentButtons->addWidget( ui->btnFaceFit, 1 );
  ui->layoutAlignmentButtons->addWidget( m_fineTune3DBtn, 1 );
  ui->layoutAlignmentButtons->addWidget( m_autoFineTuneBtn, 1 );

  // 「对齐与微调」一级菜单：3D 对齐子菜单 + 微调子菜单（含二维微调、三维微调、自动微调）
  auto *alignMenu = new QMenu( tr( "Align in 3D" ), this );
  alignMenu->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/3d.svg" ) ) );
  QAction *align3DAction = alignMenu->addAction( QgsApplication::getThemeIcon( QStringLiteral( "/3d.svg" ) ), tr( "Pick point to align" ) );
  connect( align3DAction, &QAction::triggered, this, &ParamModelerDock::startManualTranslate3D );
  auto *fitCornerAction = alignMenu->addAction( tr( "Fit corner from three faces..." ) );
  fitCornerAction->setToolTip( tr( "Available for Cuboid, TruncatedPyramidRoof, LHouse and IndentedCuboid. Select two walls and the flat top, then confirm the virtual corner." ) );
  alignMenu->addSeparator();
  auto *anchorMenu = alignMenu->addMenu( tr( "Anchor point" ) );
  auto *anchorGroup = new QActionGroup( anchorMenu );
  anchorGroup->setExclusive( true );
  auto addAnchorAction = [this, anchorMenu, anchorGroup]( const QString &text, AnchorPointMode mode, bool checked = false ) {
    QAction *action = anchorMenu->addAction( text );
    action->setCheckable( true );
    action->setChecked( checked );
    anchorGroup->addAction( action );
    connect( action, &QAction::triggered, this, [this, mode] {
      m_manualAlign3DAnchorMode = mode;
      if ( m_anchorLockMode != AnchorPointMode::None )
      {
        m_anchorLockMode = mode;
        retargetAnchorLockToCurrentPosition();
      }
    } );
  };
  addAnchorAction( tr( "Upper current anchor" ), AnchorPointMode::UpperOrigin, true );
  addAnchorAction( tr( "Top min X / min Y" ), AnchorPointMode::TopMinMin );
  addAnchorAction( tr( "Top max X / min Y" ), AnchorPointMode::TopMaxMin );
  addAnchorAction( tr( "Top min X / max Y" ), AnchorPointMode::TopMinMax );
  addAnchorAction( tr( "Top max X / max Y" ), AnchorPointMode::TopMaxMax );
  addAnchorAction( tr( "Top center" ), AnchorPointMode::TopCenter );
  alignMenu->setToolTipsVisible( true );
  connect( alignMenu, &QMenu::aboutToShow, this, [this, fitCornerAction] {
    const QString type = this->primitiveType();
    fitCornerAction->setEnabled( type == QStringLiteral( "FlatRoofHouse" ) ||
                                 type == QStringLiteral( "FlatTopHipRoofHouse" ) ||
                                 type == QStringLiteral( "LShapedHouse" ) ||
                                 type == QStringLiteral( "RecessedRoofHouse" ) );
  } );
  connect( fitCornerAction, &QAction::triggered, this, [this] {
    stopManualTranslate3D();
    startTranslate3D( true );
  } );
  m_manualTranslate3DBtn->setContextMenuPolicy( Qt::CustomContextMenu );
  connect( m_manualTranslate3DBtn, &QWidget::customContextMenuRequested, this, [this, alignMenu]( const QPoint &pos ) {
    alignMenu->exec( m_manualTranslate3DBtn->mapToGlobal( pos ) );
  } );

  auto *fineTuneMenu = new QMenu( tr( "Fine-tune" ), this );
  fineTuneMenu->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionVertexTool.svg" ) ) );
  QAction *faceFitAction = fineTuneMenu->addAction( QgsApplication::getThemeIcon( QStringLiteral( "/mActionScaleFeature.svg" ) ), tr( "2D face fit" ) );
  connect( faceFitAction, &QAction::triggered, this, &ParamModelerDock::showFaceFitView );
  QAction *fineTune3DAction = fineTuneMenu->addAction( QgsApplication::getThemeIcon( QStringLiteral( "/mActionVertexTool.svg" ) ), tr( "3D fine-tune" ) );
  fineTune3DAction->setCheckable( true );
  connect( fineTune3DAction, &QAction::triggered, this, &ParamModelerDock::toggleFineTune3D );
  connect( m_fineTune3DBtn, &QPushButton::toggled, fineTune3DAction, &QAction::setChecked );
  QAction *autoFineTuneAction = fineTuneMenu->addAction( QgsApplication::getThemeIcon( QStringLiteral( "/mActionOptions.svg" ) ), tr( "Auto fine-tune (Simulated Annealing)..." ) );
  connect( autoFineTuneAction, &QAction::triggered, this, &ParamModelerDock::showAutoFineTuneDialog );

  ui->menuAlignFineTune->addMenu( alignMenu );
  ui->menuAlignFineTune->addMenu( fineTuneMenu );

  // 「场景」菜单保留视图检查项（线框模式、拟合统计与容差），插在清理动作之前
  auto *wireframeAction = new QAction( tr( "Wireframe" ), this );
  wireframeAction->setCheckable( true );
  wireframeAction->setChecked( mWireframeModeCheckBox->isChecked() );
  connect( wireframeAction, &QAction::toggled, mWireframeModeCheckBox, &QCheckBox::setChecked );
  connect( mWireframeModeCheckBox, &QCheckBox::toggled, wireframeAction, &QAction::setChecked );
  ui->menuLoad3D->insertAction( ui->actClear3D, wireframeAction );
  auto *fitStatisticsAction = new QAction( tr( "Fit statistics and tolerance..." ), this );
  connect( fitStatisticsAction, &QAction::triggered, this, &ParamModelerDock::showFitEvaluationDetails );
  ui->menuLoad3D->insertAction( ui->actClear3D, fitStatisticsAction );
  ui->menuLoad3D->insertSeparator( ui->actClear3D );

  // DL预测值复位按钮：一键将所有参数恢复到深度学习推理结果
  m_resetAnchorBtn = new QPushButton( tr( "Reset prediction" ), this );
  m_resetAnchorBtn->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/mActionUndo.svg" ) ) );
  m_resetAnchorBtn->setToolTip( tr( "Restore all shape parameters to the last deep-learning inference result." ) );
  m_resetAnchorBtn->setEnabled( false );  // 初始禁用，等推理成功后再启用
  const auto randomRow = ui->formLayoutPrimitive->takeRow( ui->btnRandomParams );
  delete randomRow.labelItem;
  delete randomRow.fieldItem;
  ui->btnRandomParams->setText( tr( "Randomize" ) );
  ui->btnRandomParams->setIcon( QgsApplication::getThemeIcon( QStringLiteral( "/algorithms/mAlgorithmSelectRandom.svg" ) ) );
  auto *parameterActions = new QHBoxLayout();
  parameterActions->setSpacing( 6 );
  parameterActions->addWidget( ui->btnRandomParams, 1 );
  parameterActions->addWidget( m_resetAnchorBtn, 1 );
  ui->layoutParameters->insertLayout( 0, parameterActions );
  // Shape parameters are the primary editing surface; pose follows below them.
  ui->verticalLayoutScrollTab1->removeWidget( ui->groupBoxTransform );
  ui->verticalLayoutScrollTab1->insertWidget(
    ui->verticalLayoutScrollTab1->indexOf( ui->splitterParams ) + 1, ui->groupBoxTransform );
  ui->groupBoxTransform->setTitle( tr( "Position and Rotation" ) );
  ui->verticalLayoutScrollTab1->setAlignment( Qt::AlignTop );
  auto fitParameterPage = [this]( int ) {
    QWidget *page = ui->stackedWidgetParams->currentWidget();
    if ( !page ) return;
    const int height = std::max( page->sizeHint().height(), page->minimumSizeHint().height() );
    ui->stackedWidgetParams->setFixedHeight( height + 2 * ui->stackedWidgetParams->frameWidth() );
  };
  connect( ui->stackedWidgetParams, &QStackedWidget::currentChanged, this, fitParameterPage );
  fitParameterPage( ui->stackedWidgetParams->currentIndex() );
  connect( m_resetAnchorBtn, &QPushButton::clicked, this, &ParamModelerDock::resetToDlAnchor );
}

void ParamModelerDock::alignParameterAndTransformRows()
{
  constexpr int kRowSpacing = 6;
  constexpr int kDirectionSlotWidth = 24;
  constexpr int kOuterHorizMargin = 9;

  const QFontMetrics fm = fontMetrics();
  const int spinWidth = std::max( {
    96,
    fm.horizontalAdvance( QStringLiteral( "-999999.99" ) ) + 34,
    fm.horizontalAdvance( QStringLiteral( "0.000000" ) ) + 34
  } );

  ui->layoutParameters->setContentsMargins( kOuterHorizMargin, 6, kOuterHorizMargin, 6 );
  ui->stackedWidgetParams->setContentsMargins( 0, 0, 0, 0 );
  ui->verticalLayout->setContentsMargins( kOuterHorizMargin, 6, kOuterHorizMargin, 6 );
  ui->layoutRotationGroup->setContentsMargins( 0, 0, 0, 0 );

  auto normalizeRow = [&]( QHBoxLayout *row, QWidget *parentWidget ) {
    if ( !row )
      return;
    row->setContentsMargins( 0, 0, 0, 0 );
    row->setSpacing( kRowSpacing );

    QLabel *rowLabel = nullptr;
    QSlider *rowSlider = nullptr;
    QDoubleSpinBox *rowSpin = nullptr;
    QToolButton *dirButton = nullptr;

    for ( int idx = 0; idx < row->count(); ++idx )
    {
      QWidget *w = row->itemAt( idx )->widget();
      if ( !w )
        continue;
      if ( auto *lbl = qobject_cast<QLabel *>( w ) )
        rowLabel = lbl;
      else if ( auto *slider = qobject_cast<QSlider *>( w ) )
        rowSlider = slider;
      else if ( auto *spin = qobject_cast<QDoubleSpinBox *>( w ) )
        rowSpin = spin;
      else if ( auto *btn = qobject_cast<QToolButton *>( w ) )
        dirButton = btn;
    }

    if ( rowLabel )
    {
      rowLabel->setAlignment( Qt::AlignLeft | Qt::AlignVCenter );
      rowLabel->setSizePolicy( QSizePolicy::Fixed, QSizePolicy::Preferred );
      row->setStretchFactor( rowLabel, 0 );
    }

    if ( rowSlider )
    {
      if ( rowSlider == ui->sliderHCRRadius )
      {
        bool hasLeadingStretch = row->count() > 0 && row->itemAt( 0 )->spacerItem() != nullptr;
        if ( !hasLeadingStretch )
          row->insertStretch( 0, 1 );
      }
      else
      {
        rowSlider->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
        rowSlider->setMinimumWidth( 80 );
        row->setStretchFactor( rowSlider, 1 );
      }
    }

    if ( rowSpin )
    {
      rowSpin->setFixedWidth( spinWidth );
      rowSpin->setSizePolicy( QSizePolicy::Fixed, QSizePolicy::Fixed );
      row->setStretchFactor( rowSpin, 0 );
    }

    if ( dirButton )
    {
      dirButton->setFixedSize( kDirectionSlotWidth, 24 );
      row->setStretchFactor( dirButton, 0 );
    }
    else if ( !parentWidget->findChild<QWidget *>( QStringLiteral( "directionSlotPlaceholder_%1" ).arg( reinterpret_cast<quintptr>( row ) ), Qt::FindDirectChildrenOnly ) )
    {
      auto *slot = new QWidget( parentWidget );
      slot->setObjectName( QStringLiteral( "directionSlotPlaceholder_%1" ).arg( reinterpret_cast<quintptr>( row ) ) );
      slot->setFixedSize( kDirectionSlotWidth, 24 );
      slot->setSizePolicy( QSizePolicy::Fixed, QSizePolicy::Fixed );
      slot->setAttribute( Qt::WA_TransparentForMouseEvents, true );
      slot->setFocusPolicy( Qt::NoFocus );
      row->addWidget( slot, 0 );
    }
  };

  for ( int i = 0; i < ui->stackedWidgetParams->count(); ++i )
  {
    QWidget *page = ui->stackedWidgetParams->widget( i );
    auto *form = page ? qobject_cast<QFormLayout *>( page->layout() ) : nullptr;
    if ( !form )
      continue;
    form->setContentsMargins( 0, 4, 0, 4 );
    form->setHorizontalSpacing( kRowSpacing );
    form->setLabelAlignment( Qt::AlignLeft | Qt::AlignVCenter );
    form->setFieldGrowthPolicy( QFormLayout::AllNonFixedFieldsGrow );

    for ( int r = 0; r < form->rowCount(); ++r )
    {
      if ( QLayoutItem *labelItem = form->itemAt( r, QFormLayout::LabelRole ) )
      {
        if ( auto *lbl = qobject_cast<QLabel *>( labelItem->widget() ) )
        {
          lbl->setAlignment( Qt::AlignLeft | Qt::AlignVCenter );
          lbl->setSizePolicy( QSizePolicy::Fixed, QSizePolicy::Preferred );
        }
      }
      if ( QLayoutItem *fieldItem = form->itemAt( r, QFormLayout::FieldRole ) )
      {
        if ( auto *row = qobject_cast<QHBoxLayout *>( fieldItem->layout() ) )
          normalizeRow( row, page );
      }
    }
  }

  const QList<QHBoxLayout *> transformRows = {
    ui->layoutTranslateX,
    ui->layoutTranslateY,
    ui->layoutTranslateZ,
    ui->layoutROmega,
    ui->layoutRPhi,
    ui->layoutRKappa
  };
  for ( QHBoxLayout *row : transformRows )
    normalizeRow( row, ui->groupBoxTransform );

  connect( ui->stackedWidgetParams, &QStackedWidget::currentChanged, this, [this]( int ) {
    syncParameterLabelWidths();
  } );
  syncParameterLabelWidths();
}

void ParamModelerDock::syncParameterLabelWidths()
{
  QList<QLabel *> labels = {
    ui->labelTX,
    ui->labelTY,
    ui->labelTZ,
    ui->labelROmega,
    ui->labelRPhi,
    ui->labelRKappa
  };

  QWidget *page = ui->stackedWidgetParams->currentWidget();
  auto *form = page ? qobject_cast<QFormLayout *>( page->layout() ) : nullptr;
  if ( form )
  {
    for ( int r = 0; r < form->rowCount(); ++r )
    {
      if ( QLayoutItem *labelItem = form->itemAt( r, QFormLayout::LabelRole ) )
      {
        if ( auto *lbl = qobject_cast<QLabel *>( labelItem->widget() ) )
          labels.append( lbl );
      }
    }
  }

  int labelWidth = 80;
  for ( QLabel *lbl : labels )
  {
    if ( lbl )
      labelWidth = std::max( labelWidth, lbl->fontMetrics().horizontalAdvance( lbl->text() ) + 8 );
  }

  for ( QLabel *lbl : labels )
  {
    if ( lbl )
      lbl->setFixedWidth( labelWidth );
  }

  if ( page )
  {
    const int height = std::max( page->sizeHint().height(), page->minimumSizeHint().height() );
    ui->stackedWidgetParams->setFixedHeight( height + 2 * ui->stackedWidgetParams->frameWidth() );
  }
}

void ParamModelerDock::onPrimitiveChanged( const QString &prim )
{
  if ( prim != m_currentPrimitive )
  {
    m_fitBaseline.clear();
    clearAutoFineTuneHistory();
  }
  stopManualTranslate3D();
  clearAnchorLock();
  QString dbg = QString( "[ParamModeler] primitive changed: %1 -> %2\n" ).arg( m_currentPrimitive ).arg( prim );
  DEBUG_LOG( dbg.toStdWString().c_str() );


  if ( !m_currentPrimitive.isEmpty() )
  {
    m_poseMap[m_currentPrimitive] = {
      ui->spinBoxTX->value(),
      ui->spinBoxTY->value(),
      ui->spinBoxTZ->value(),
      ui->spinBoxROmega->value(),
      ui->spinBoxRPhi->value(),
      ui->spinBoxRKappa->value()
    };
  }


  static const QHash<QString, QWidget *( Ui::ParamModelerDock::* )> pageMap = {
    { "FlatRoofHouse", &Ui::ParamModelerDock::pageCuboid },
    { "RoundFlatRoofHouse", &Ui::ParamModelerDock::pageCylinder },
    { "LShapedHouse", &Ui::ParamModelerDock::pageLHouse },
    { "ConicalRoofHouse", &Ui::ParamModelerDock::pageConeCylinder },
    { "GableRoofHouse", &Ui::ParamModelerDock::pageGabledRoof },
    { "PyramidalRoofHouse", &Ui::ParamModelerDock::pagePyramidRoof },
    { "FlatTopHipRoofHouse", &Ui::ParamModelerDock::pageTPRoof },
    { "BarrelRoofHouse", &Ui::ParamModelerDock::pageHalfCylinderRoof },
    { "DomeRoofHouse", &Ui::ParamModelerDock::pageCylinderHemisphere },
    { "CylinderHemisphere", &Ui::ParamModelerDock::pageCylinderHemisphere },
    { "RecessedRoofHouse", &Ui::ParamModelerDock::pageIndentedCuboid },
    { "ShortRidgeHipRoofHouse", &Ui::ParamModelerDock::pageAsymmetricGableHouse },
    { "CurvedRoofRoundHouse", &Ui::ParamModelerDock::pageFourStageRoundTower },
    { "AngledGableHouse", &Ui::ParamModelerDock::pageTwoGableHouses },
  };

  auto it = pageMap.find( prim );
  if ( it != pageMap.end() )
    ui->stackedWidgetParams->setCurrentWidget( ui->*( it.value() ) );


  if ( m_poseMap.contains( prim ) )
  {
    const auto &p = m_poseMap[prim];
    ui->spinBoxTX->setValue( p[0] );
    ui->spinBoxTY->setValue( p[1] );
    ui->spinBoxTZ->setValue( p[2] );
    ui->spinBoxROmega->setValue( p[3] );
    ui->spinBoxRPhi->setValue( p[4] );
    ui->spinBoxRKappa->setValue( p[5] );
  }
  else
  {
    ui->spinBoxTX->setValue( 0.0 );
    ui->spinBoxTY->setValue( 0.0 );
    ui->spinBoxTZ->setValue( 0.0 );
    ui->spinBoxROmega->setValue( 0 );
    ui->spinBoxRPhi->setValue( 0 );
    ui->spinBoxRKappa->setValue( 0 );
  }

  // 切换基元后 DL 锚点失效（锚点参数与基元类型绑定），禁用复位按钮
  m_hasDlAnchor = false;
  m_dlAnchorParams.clear();
  m_evaluationRaw.clear();
  m_evaluationCorrected.clear();
  if ( m_resetAnchorBtn )
    m_resetAnchorBtn->setEnabled( false );

  m_currentPrimitive = prim;


  QString poseDbg = QString( "[ParamModeler] restore pose: tx=%1 ty=%2 tz=%3 omega=%4 phi=%5 kappa=%6\n" )
                      .arg( poseTranslateX(), 0, 'f', 2 )
                      .arg( poseTranslateY(), 0, 'f', 2 )
                      .arg( poseTranslateZ(), 0, 'f', 2 )
                      .arg( poseRotateX(), 0, 'f', 2 )
                      .arg( poseRotateY(), 0, 'f', 2 )
                      .arg( poseRotateZ(), 0, 'f', 2 );
  DEBUG_LOG( poseDbg.toStdWString().c_str() );
}


// ======================= Random Parameters ===================
void ParamModelerDock::onRandomizeCurrentPrimitive()
{
  clearAutoFineTuneHistory();
  randomizeCurrentPrimitiveParams( true );
}

void ParamModelerDock::randomizeCurrentPrimitiveParams( bool refreshPreview, bool randomizePose, int scaleBand )
{
  randomizePrimitiveParams( this, refreshPreview, randomizePose, scaleBand );
}


// ======================= Export Validation ===================
static bool checkMeshValid( const QString &primitiveType, ParamModelerDock *dock )
{
  MeshData mesh = BuildMesh::build( primitiveType, dock );
  if ( mesh.isEmpty() )
  {
    QMessageBox::warning( dock, QObject::tr( "Cannot export" ), QObject::tr( "Current parameters cannot generate a valid model. Adjust parameters until the preview is visible, then export." ) );
    return false;
  }
  return true;
}

void ParamModelerDock::onExportOBJClicked()
{
  QString primitiveType = this->primitiveType();
  DEBUG_LOG( QString( "[Export] OBJ export start, primitive: %1\n" ).arg( primitiveType ).toStdWString().c_str() );
  if ( !checkMeshValid( primitiveType, this ) )
    return;

  QString fileName = QFileDialog::getSaveFileName(
    this,
    tr( "Save OBJ file" ),
    "",
    tr( "OBJ Files (*.obj)" )
  );
  if ( fileName.isEmpty() )
    return;

  bool ok = ExportOBJ::exportOBJ( fileName, primitiveType, this );
  DEBUG_LOG( QString( "[Export] OBJ export %1: %2\n" ).arg( ok ? "success" : "failed" ).arg( fileName ).toStdWString().c_str() );

  if ( ok )
  {
    QMessageBox::information(
      this,
      tr( "Export succeeded" ),
      tr( "OBJ file exported to:\n%1" ).arg( fileName )
    );
  }
  else
  {
    QMessageBox::critical(
      this,
      tr( "Export failed" ),
      tr( "OBJ file could not be exported. Please check parameters or output path." )
    );
  }
}

void ParamModelerDock::onExportEvaluationCsv()
{
  const QString primitive = this->primitiveType();
  if ( !checkMeshValid( primitive, this ) )
    return;
  const bool hasPrediction = !m_evaluationRaw.isEmpty()
    && m_evaluationPrimitive == primitive
    && m_evaluationInput == QFileInfo( m_inputDataPath ).absoluteFilePath();
  QString path = QFileDialog::getSaveFileName( this, tr( "Export evaluation CSV" ),
    QFileInfo( m_inputDataPath ).completeBaseName() + QStringLiteral( "_evaluation.csv" ),
    tr( "CSV files (*.csv)" ) );
  if ( path.isEmpty() )
    return;
  if ( !path.endsWith( QStringLiteral( ".csv" ), Qt::CaseInsensitive ) )
    path += QStringLiteral( ".csv" );

  // Reuse physical parameter getters; widget values can be ratios instead of lengths.
  QJsonObject physical = ExportJSON::buildParams( this, primitive );
  if ( primitive == QStringLiteral( "FlatTopHipRoofHouse" ) )
  {
    physical.insert( QStringLiteral( "bottomLength" ), tpBottomLength() );
    physical.insert( QStringLiteral( "bottomWidth" ), tpBottomWidth() );
  }
  if ( primitive == QStringLiteral( "DomeRoofHouse" ) || primitive == QStringLiteral( "CylinderHemisphere" ) )
    physical.insert( QStringLiteral( "bulge" ), cylHemiBulge() );
  QMap<QString, double> physicalMap;
  for ( auto it = physical.constBegin(); it != physical.constEnd(); ++it )
    physicalMap.insert( it.key(), it.value().toDouble() );
  const auto current = pointNetParamsToUiParams( primitive, physicalMap );

  QSaveFile file( path );
  if ( !file.open( QIODevice::WriteOnly ) )
  {
    QMessageBox::warning( this, tr( "Export failed" ), file.errorString() );
    return;
  }
  QByteArray csv = QByteArray::fromHex( "efbbbf" );
  const auto number = []( double value ) {
    return std::isfinite( value ) ? QString::number( value, 'g', 15 ) : QString();
  };
  const QString timestamp = QDateTime::currentDateTimeUtc().toString( Qt::ISODateWithMs );
  const auto line = [&]( QStringList cells ) {
    for ( QString &cell : cells )
    {
      cell.replace( QLatin1Char( '"' ), QStringLiteral( "\"\"" ) );
      cell = QLatin1Char( '"' ) + cell + QLatin1Char( '"' );
    }
    csv += cells.join( QLatin1Char( ',' ) ).toUtf8() + "\r\n";
  };
  line( { "schema_version", "export_time_utc", "input_file", "primitive", "model",
          "checkpoint", "correction_enabled_at_inference", "correction_strength_at_inference", "section", "name",
          "raw_prediction", "corrected_prediction", "current_value",
          "correction_delta", "current_minus_corrected" } );
  const auto row = [&]( const QString &section, const QString &name, const QString &raw,
                        const QString &corrected, const QString &value,
                        const QString &correctionDelta = QString(), const QString &editDelta = QString() ) {
    line( { "2", timestamp, m_inputDataPath, primitive,
            hasPrediction ? m_evaluationModel : QString(),
            hasPrediction ? m_evaluationCheckpoint : QString(),
            hasPrediction ? QString::number( m_evaluationCorrectionEnabled ) : QString(),
            hasPrediction ? number( m_evaluationCorrectionStrength ) : QString(),
            section, name, raw, corrected, value, correctionDelta, editDelta } );
  };
  auto keys = current;
  if ( hasPrediction )
    for ( auto it = m_evaluationRaw.cbegin(); it != m_evaluationRaw.cend(); ++it )
      keys.insert( it.key(), it.value() );
  for ( auto it = keys.cbegin(); it != keys.cend(); ++it )
  {
    const QString key = it.key();
    const bool raw = hasPrediction && m_evaluationRaw.contains( key );
    const bool corrected = hasPrediction && m_evaluationCorrected.contains( key );
    row( "parameter_ui_semantics", key,
         raw ? number( m_evaluationRaw.value( key ) ) : QString(),
         corrected ? number( m_evaluationCorrected.value( key ) ) : QString(),
         current.contains( key ) ? number( current.value( key ) ) : QString(),
         raw && corrected ? number( m_evaluationCorrected.value( key ) - m_evaluationRaw.value( key ) ) : QString(),
         corrected && current.contains( key ) ? number( current.value( key ) - m_evaluationCorrected.value( key ) ) : QString() );
  }
  // Include the complete physical model snapshot, including non-regressed parameters.
  for ( auto it = physicalMap.cbegin(); it != physicalMap.cend(); ++it )
    row( "physical_parameter", it.key(), {}, {}, number( it.value() ) );
  const auto metric = [&]( const QString &name, double value ) {
    row( "current_alignment", name, {}, {}, number( value ) );
  };
  metric( "tx", poseTranslateX() );
  metric( "ty", poseTranslateY() );
  metric( "tz", poseTranslateZ() );
  metric( "rx_degrees", poseRotateX() );
  metric( "ry_degrees", poseRotateY() );
  metric( "rz_degrees", poseRotateZ() );
  const MeshData mesh = BuildMesh::build( primitive, this );
  const QMatrix4x4 rotation = modelRotationMatrix( this );
  const QVector3D translation( poseTranslateX(), poseTranslateY(), poseTranslateZ() );
  QVector3D modelMin = rotation.map( mesh.vertices.first() ) + translation;
  QVector3D modelMax = modelMin;
  for ( const QVector3D &vertex : mesh.vertices )
  {
    const QVector3D world = rotation.map( vertex ) + translation;
    for ( int axis = 0; axis < 3; ++axis )
    {
      modelMin[axis] = std::min( modelMin[axis], world[axis] );
      modelMax[axis] = std::max( modelMax[axis], world[axis] );
    }
  }
  const bool hasCloud = m_evaluationCloudAvailable && m_pointCloudLayer && m_hasDisplayCloudBBox
    && QFileInfo( m_displayCloudSourcePath ).absoluteFilePath() == QFileInfo( m_inputDataPath ).absoluteFilePath();
  row( "status", "cloud_bbox_source", {}, {}, hasCloud ? "displayed_cloud_full_robust_bbox" : "unavailable" );
  row( "status", "prediction", {}, {}, hasPrediction ? "available" : "unavailable" );
  row( "status", "ground_truth", {}, {}, "not_evaluated" );
  for ( int axis = 0; axis < 3; ++axis )
  {
    const QString suffix = QStringLiteral( "_" ) + QStringLiteral( "xyz" ).mid( axis, 1 );
    metric( "model_min" + suffix, modelMin[axis] );
    metric( "model_max" + suffix, modelMax[axis] );
    if ( hasCloud )
    {
      metric( "cloud_min" + suffix, m_evaluationCloudMin[axis] );
      metric( "cloud_max" + suffix, m_evaluationCloudMax[axis] );
      metric( "min_delta" + suffix, modelMin[axis] - m_evaluationCloudMin[axis] );
      metric( "max_delta" + suffix, modelMax[axis] - m_evaluationCloudMax[axis] );
      metric( "size_delta" + suffix, ( modelMax[axis] - modelMin[axis] ) - ( m_evaluationCloudMax[axis] - m_evaluationCloudMin[axis] ) );
      metric( "center_delta" + suffix, ( modelMin[axis] + modelMax[axis] - m_evaluationCloudMin[axis] - m_evaluationCloudMax[axis] ) * 0.5 );
    }
  }
  if ( file.write( csv ) != csv.size() || !file.commit() )
    QMessageBox::warning( this, tr( "Export failed" ), file.errorString() );
  else
    QMessageBox::information( this, tr( "Export succeeded" ), tr( "Evaluation CSV saved to:\n%1" ).arg( path ) );
}

void ParamModelerDock::onExportJSONClicked()
{
  QString primitiveType = this->primitiveType();
  DEBUG_LOG( QString( "[Export] JSON export start, primitive: %1\n" ).arg( primitiveType ).toStdWString().c_str() );
  if ( !checkMeshValid( primitiveType, this ) )
    return;
  ExportJSON::writeJSON( this );
  DEBUG_LOG( L"[Export] JSON export done\n" );
}

void ParamModelerDock::onExportPLYClicked()
{
  QString primitiveType = this->primitiveType();
  DEBUG_LOG( QString( "[Export] PLY export start, primitive: %1\n" ).arg( primitiveType ).toStdWString().c_str() );
  if ( !checkMeshValid( primitiveType, this ) )
    return;

  QString fileName = QFileDialog::getSaveFileName(
    this, tr( "Save point cloud file" ), "", tr( "PLY Files (*.ply)" )
  );
  if ( fileName.isEmpty() )
    return;

  ExportPointCloud::exportPLY( fileName, primitiveType, this );
}

void ParamModelerDock::onExportDLPointCloudClicked()
{
  QString primitiveType = this->primitiveType();
  DEBUG_LOG( QString( "[Export] DL TXT export start, primitive: %1\n" ).arg( primitiveType ).toStdWString().c_str() );
  if ( !checkMeshValid( primitiveType, this ) )
    return;

  QString fileName = QFileDialog::getSaveFileName(
    this, tr( "Save deep learning input point cloud" ), "", tr( "TXT Files (*.txt)" )
  );
  if ( fileName.isEmpty() )
    return;

  bool ok = ExportPointCloud::exportDLInputTXT( fileName, primitiveType, this, 2048 );
  if ( ok )
  {
    QMessageBox::information(
      this,
      tr( "Export succeeded" ),
      tr( "Deep learning input point cloud saved to:\n%1" ).arg( fileName )
    );
  }
}

static void normalizeDLPoints( QVector<QVector3D> &points )
{
  if ( points.isEmpty() )
    return;

  QVector3D center( 0, 0, 0 );
  for ( const QVector3D &p : points )
    center += p;
  center /= float( points.size() );

  float maxRadius = 0.0f;
  for ( const QVector3D &p : points )
    maxRadius = std::max( maxRadius, ( p - center ).length() );
  if ( maxRadius <= 1e-8f )
    maxRadius = 1.0f;

  for ( QVector3D &p : points )
    p = ( p - center ) / maxRadius;
}

static QVector<QVector3D> sampleFixedPointCount( const QVector<QVector3D> &source, int pointCount )
{
  QVector<QVector3D> sampled;
  if ( source.isEmpty() || pointCount <= 0 )
    return sampled;

  sampled.reserve( pointCount );
  for ( int i = 0; i < pointCount; ++i )
  {
    const int index = QRandomGenerator::global()->bounded( source.size() );
    sampled.append( source[index] );
  }
  return sampled;
}

static bool writeDLPointTXT( const QString &fileName, QVector<QVector3D> points )
{
  normalizeDLPoints( points );

  QFile file( fileName );
  if ( !file.open( QIODevice::WriteOnly | QIODevice::Text ) )
    return false;

  QTextStream out( &file );
  out.setRealNumberNotation( QTextStream::FixedNotation );
  out.setRealNumberPrecision( 8 );
  for ( const QVector3D &p : points )
    out << p.x() << " " << p.y() << " " << p.z() << "\n";
  return true;
}

void ParamModelerDock::onExportLoadedDLPointCloudClicked()
{
  if ( m_inputDataPath.isEmpty() )
  {
    QMessageBox::warning( this, tr( "Export failed" ), tr( "Please load an input point cloud first." ) );
    return;
  }

  const QString fileName = QFileDialog::getSaveFileName(
    this, tr( "Save PointNet Input TXT" ), "", tr( "TXT Files (*.txt)" )
  );
  if ( fileName.isEmpty() )
    return;

  PointCloud pc = PointCloudLoader::load( m_inputDataPath );
  if ( pc.points.isEmpty() )
  {
    QMessageBox::warning( this, tr( "Export failed" ), tr( "Cannot read points from the loaded input file." ) );
    return;
  }

  const int pointCount = 2048;
  QVector<QVector3D> sampled = sampleFixedPointCount( pc.points, pointCount );
  if ( !writeDLPointTXT( fileName, sampled ) )
  {
    QMessageBox::critical( this, tr( "Export failed" ), tr( "Cannot write PointNet input TXT file." ) );
    return;
  }

  QMessageBox::information(
    this,
    tr( "Export complete" ),
    tr( "PointNet input TXT saved.\nSource points: %1\nExported points: %2\nFile: %3" )
      .arg( pc.points.size() )
      .arg( pointCount )
      .arg( fileName )
  );
}
void ParamModelerDock::onExportDLDatasetClicked()
{
  generateFullDataset( this );
}

void ParamModelerDock::onExportCurrentPrimitiveDLDatasetClicked()
{
  generateSinglePrimitiveDataset( this );
}

void ParamModelerDock::onCompleteSelectedDLDatasetsClicked()
{
  completeSelectedPrimitiveDatasets( this );
}

// ========================Export Mesh====================
void ParamModelerDock::onExportMeshClicked()
{
  DEBUG_LOG( L"[Export] STL Mesh export start\n" );

  QString fileName = QFileDialog::getSaveFileName(
    this, tr( "Save Mesh file" ), "", tr( "STL Files (*.stl)" )
  );
  if ( fileName.isEmpty() )
    return;

  QString prim = this->primitiveType();

  MeshData mesh = BuildMesh::build( prim, this );
  if ( mesh.isEmpty() )
  {
    QMessageBox::warning( this, tr( "Export failed" ), tr( "Current model has no geometry data." ) );
    return;
  }

  QMatrix4x4 mat;
  mat.setToIdentity();
  mat.translate( poseTranslateX(), poseTranslateY(), poseTranslateZ() );
  mat.rotate( poseRotateX(), 1, 0, 0 );
  mat.rotate( poseRotateY(), 0, 1, 0 );
  mat.rotate( poseRotateZ(), 0, 0, 1 );

  QFile file( fileName );
  if ( !file.open( QIODevice::WriteOnly | QIODevice::Text ) )
    return;
  QTextStream out( &file );
  out << "solid ParamModelerMesh\n";

  const int safeCount = ( mesh.indices.size() / 3 ) * 3;
  for ( int i = 0; i < safeCount; i += 3 )
  {
    QVector3D v1 = mat.map( mesh.vertices[mesh.indices[i]] );
    QVector3D v2 = mat.map( mesh.vertices[mesh.indices[i + 1]] );
    QVector3D v3 = mat.map( mesh.vertices[mesh.indices[i + 2]] );

    QVector3D normal = QVector3D::crossProduct( v2 - v1, v3 - v1 ).normalized();
    out << "  facet normal " << normal.x() << " " << normal.y() << " " << normal.z() << "\n";
    out << "    outer loop\n";
    out << "      vertex " << v1.x() << " " << v1.y() << " " << v1.z() << "\n";
    out << "      vertex " << v2.x() << " " << v2.y() << " " << v2.z() << "\n";
    out << "      vertex " << v3.x() << " " << v3.y() << " " << v3.z() << "\n";
    out << "    endloop\n";
    out << "  endfacet\n";
  }
  out << "endsolid ParamModelerMesh\n";
  file.close();
  QMessageBox::information( this, tr( "Export succeeded" ), tr( "Mesh has been exported as STL." ) );
}


void ParamModelerDock::onLoadToQGIS3D( bool zoomToLayer )
{
  if ( m_isUpdating )
    return;
  m_isUpdating = true;


  QString primitiveType = this->primitiveType();
  DEBUG_LOG( QString( "[3D] load current model to QGIS 3D, primitive: %1\n" ).arg( primitiveType ).toStdWString().c_str() );
  MeshData mesh = BuildMesh::build( primitiveType, this );
  if ( mesh.isEmpty() )
  {
    DEBUG_LOG( L"[3D] model load failed, rolling back layer state\n" );
    if ( zoomToLayer )
      QMessageBox::warning( this, tr( "Load failed" ), tr( "Current parameters cannot generate a valid model." ) );
    m_isUpdating = false;
    return;
  }


  ParamModelerPose pose;
  pose.tx = poseTranslateX();
  pose.ty = poseTranslateY();
  pose.tz = poseTranslateZ();
  pose.rx = poseRotateX();
  pose.ry = poseRotateY();
  pose.rz = poseRotateZ();
  pose.scale = 1.0;  // model vertices are already in meters, no extra scaling needed

  if ( m_modelLayer )
  {
    QgsProject::instance()->removeMapLayer( m_modelLayer->id() );
    m_modelLayer = nullptr;
  }
  ParamModelerScene3D::removeLayerByName( QStringLiteral( "ParamModeler_Model" ) );
  ParamModelerScene3D::removeLayerByName( QStringLiteral( "ParamModeler_Model_Roof" ) );
  ParamModelerScene3D::removeLayerByName( QStringLiteral( "ParamModeler_Model_Edges" ) );
  for ( const QString &path : m_lastGpkgPath.split( '\n' ) )
  {
    const QString trimmed = path.trimmed();
    if ( !trimmed.isEmpty() )
      QFile::remove( trimmed );
  }
  m_lastGpkgPath.clear();

  QString errorMessage;
  // Keep the existing Qt3D preview entity alive so repeated loads and parameter
  // edits can update the same QBuffer instead of rebuilding the scene object.
  if ( !ParamModelerScene3D::updateRealtimePreviewMesh( mIface, mesh, pose, m_currentPrimitive, &errorMessage ) )
  {
    if ( zoomToLayer )
      QMessageBox::warning( this, tr( "Load failed" ), errorMessage );
    m_realtimeModelLoaded = false;
    scheduleFitEvaluation();
    m_isUpdating = false;
    return;
  }

  m_fitBaseline.clear();
  m_realtimeModelLoaded = true;
  scheduleFitEvaluation();

  if ( zoomToLayer )
    QMessageBox::information( this, tr( "Loaded to QGIS 3D" ), tr( "Realtime model loaded successfully.\nTriangles: %1" ).arg( mesh.indices.size() / 3 ) );

  m_isUpdating = false;
}

void ParamModelerDock::schedulePreviewUpdate()
{
  m_previewUpdatePending = true;

  if ( m_previewUpdateInProgress )
    return;

  if ( m_previewTimer && !m_previewTimer->isActive() )
    m_previewTimer->start();
}


void ParamModelerDock::onUpdatePreview()
{
  m_previewUpdatePending = false;
  m_previewUpdateInProgress = true;

  QString prim = this->primitiveType();
  MeshData mesh = BuildMesh::build( prim, this );
  applyAnchorLockCompensation( mesh );

  if ( m_manualTranslate3DTool )
  {
    anchorLocalPoint( m_manualAlign3DAnchorMode, mesh, m_manualTranslate3DLocalAnchor );
    m_manualTranslate3DTool->refreshMarkers();
  }
  refreshFineTune3D();

  if ( m_realtimeModelLoaded )
  {
    ParamModelerPose pose;
    pose.tx = poseTranslateX();
    pose.ty = poseTranslateY();
    pose.tz = poseTranslateZ();
    pose.rx = poseRotateX();
    pose.ry = poseRotateY();
    pose.rz = poseRotateZ();
    pose.scale = 1.0;  // model vertices are already in meters, no extra scaling needed

    QString errorMessage;
    if ( !ParamModelerScene3D::updateRealtimePreviewMesh( mIface, mesh, pose, m_currentPrimitive, &errorMessage ) )
      DEBUG_LOG( QString( "[3D] realtime Qt3D preview update failed: %1\n" ).arg( errorMessage ).toStdWString().c_str() );
  }

  m_previewUpdateInProgress = false;
  scheduleFitEvaluation();
  if ( m_previewUpdatePending && m_previewTimer && !m_previewTimer->isActive() )
    m_previewTimer->start();
}
