#include "model_selection_generated.h"
#include <QApplication>
#include <QDialog>
#include <QFont>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QgsSettings.h>
#include <cstdlib>
#include <iostream>

static int checks = 0;
static void check( bool ok, const char *message )
{
  ++checks;
  if ( !ok ) { std::cerr << message << '\n'; std::exit( 1 ); }
}

int main( int argc, char **argv )
{
  QApplication app( argc, argv );
  app.setFont( QFont( QStringLiteral( "Microsoft YaHei" ), 9 ) );
  QTemporaryDir isolated;
  check( isolated.isValid(), "isolated settings directory" );
  QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, isolated.path() );
  QgsSettings settings;
  const QString towerKey = QStringLiteral( "parammodeler/ptv3TowerRegressionSuffix" );
  const QString commonKey = QStringLiteral( "parammodeler/ptv3RegressionSuffix" );
  const QString clsKey = QStringLiteral( "parammodeler/ptv3ClassifyLogDir" );
  const QString v14ClsMigrationKey = QStringLiteral( "parammodeler/ptv3ClassifyDefaultsV14" );
  const QString v16ClsMigrationKey = QStringLiteral( "parammodeler/ptv3ClassifyDefaultsV16" );
  const QString towerMigrationKey = QStringLiteral( "parammodeler/ptv3TowerDefaultsV14ClearHeight" );
  const QString v14RegMigrationKey = QStringLiteral( "parammodeler/ptv3ModelDefaultsV14" );
  const QString v16Dir = ParamModelerConfig::pointnetBaseDir() + QStringLiteral( "ptv3_simple/logs/ptv3_cls_v16" );
  const QString v14Dir = ParamModelerConfig::pointnetBaseDir() + QStringLiteral( "ptv3_simple/logs/ptv3_cls_v14_actual_points" );
  const QString v13Dir = ParamModelerConfig::pointnetBaseDir() + QStringLiteral( "ptv3_simple/logs/ptv3_cls_v13" );
  const QString oldBaseline = QStringLiteral( "_v13_normals" );
  const QString oldTowerDefault = QStringLiteral( "_v14_clear_height_normals" );
  const QString baseline = QStringLiteral( "_v14_normals" );
  const QString bboxResidualV15 = QStringLiteral( "_v15_normals" );
  const QString alignV16 = QStringLiteral( "_v16_align_normals" );
  const QString towerDefault = QStringLiteral( "_v14_normals" );
  check( ParamModelerConfig::ptv3RegressionSuffix() == baseline, "common default is v14" );
  check( ParamModelerConfig::ptv3TowerRegressionSuffix() == towerDefault, "tower default is v14" );

  for ( int i = 0; i < 13; ++i )
  {
    const auto &entry = ParamModelerPrimitiveNames::entries()[i];
    const QString name = QString::fromLatin1( entry.name );
    const bool isV16AlignClass = name == QStringLiteral( "LShapedHouse" ) ||
                                 name == QStringLiteral( "GableRoofHouse" ) ||
                                 name == QStringLiteral( "FlatTopHipRoofHouse" ) ||
                                 name == QStringLiteral( "RecessedRoofHouse" ) ||
                                 name == QStringLiteral( "ShortRidgeHipRoofHouse" );
    const bool isV15Class = name == QStringLiteral( "FlatRoofHouse" ) ||
                            name == QStringLiteral( "PyramidalRoofHouse" );
    const QString suffix = isV16AlignClass
      ? alignV16
      : ( isV15Class ? bboxResidualV15 : baseline );
    for ( const QString &alias : { name, QString::fromLatin1( entry.legacy ) } )
    {
      const auto config = regressionConfig( PointNetBackend::PTv3, alias );
      const QString expected = ParamModelerConfig::regressionLogBase( PointNetBackend::PTv3 ) +
                               QStringLiteral( "ptv3_reg_" ) + QString::fromLatin1( entry.slug ) + suffix;
      check( config.logDir == expected, "per-class local checkpoint path" );
      check( config.className == name, "canonical regression class" );
      check( modelPayload( config ).value( QStringLiteral( "model_suffix" ) ).toString() == suffix,
             "remote suffix matches the selected local checkpoint" );
    }
  }
  check( ParamModelerConfig::ptv3ClassifyLogDir() == v16Dir, "classification is v16" );
  settings.setValue( QStringLiteral( "parammodeler/ptv3ModelDefaultsV13" ), false );
  settings.setValue( v14ClsMigrationKey, false );
  settings.setValue( v16ClsMigrationKey, false );
  settings.setValue( towerMigrationKey, false );
  settings.setValue( v14RegMigrationKey, false );
  settings.setValue( clsKey, QStringLiteral( "E:/pointnet/ptv3_simple/logs/ptv3_cls_v10" ) );
  settings.setValue( commonKey, QStringLiteral( "_v10_normals" ) );
  settings.setValue( towerKey, QStringLiteral( "_v12_tower_baseline_normals" ) );
  check( ParamModelerConfig::ptv3TowerRegressionSuffix() == towerDefault, "old tower setting migrates on direct access" );
  check( ParamModelerConfig::ptv3RegressionSuffix() == baseline, "old common setting migrates to v14" );
  check( ParamModelerConfig::ptv3ClassifyLogDir() == v16Dir, "old classifier migrates to v16" );
  settings.setValue( v16ClsMigrationKey, false );
  const QString previousDir = v14Dir + QLatin1Char( '/' );
  settings.setValue( clsKey, previousDir );
  settings.setValue( towerKey, QStringLiteral( "_v12_tower_baseline_normals" ) );
  check( ParamModelerConfig::ptv3ClassifyLogDir() == v16Dir, "saved v14 default migrates to v16" );
  check( ParamModelerConfig::ptv3TowerRegressionSuffix() == QStringLiteral( "_v12_tower_baseline_normals" ),
         "classifier migration preserves a tower override" );
  settings.setValue( clsKey, v13Dir );
  check( ParamModelerConfig::ptv3ClassifyLogDir() == v13Dir, "classification may be switched back after migration" );
  settings.setValue( v16ClsMigrationKey, false );
  const QString customClsDir = QStringLiteral( "E:/pointnet/custom_classifier" );
  settings.setValue( clsKey, customClsDir );
  check( ParamModelerConfig::ptv3ClassifyLogDir() == customClsDir, "classifier migration preserves custom paths" );
  settings.setValue( v14RegMigrationKey, false );
  settings.setValue( towerKey, QStringLiteral( "_v12_tower_baseline_normals" ) );
  check( ParamModelerConfig::ptv3TowerRegressionSuffix() == QStringLiteral( "_v12_tower_baseline_normals" ),
         "v14 migration preserves a custom tower checkpoint" );
  settings.setValue( v14RegMigrationKey, false );
  settings.setValue( commonKey, oldBaseline );
  settings.setValue( towerKey, oldTowerDefault );
  check( ParamModelerConfig::ptv3RegressionSuffix() == baseline, "saved v13 common default migrates to v14" );
  check( ParamModelerConfig::ptv3TowerRegressionSuffix() == towerDefault, "saved v14 clear_height tower default migrates to v14" );
  settings.setValue( towerKey, oldBaseline );
  settings.setValue( commonKey, QStringLiteral( "_v9_normals" ) );
  check( ParamModelerConfig::ptv3RegressionSuffix( QStringLiteral( "CurvedRoofRoundHouse" ) ) == QStringLiteral( "_v9_normals" ),
         "CurvedRoofRoundHouse follows common suffix even if old tower key exists" );
  const auto inherited = regressionConfig( PointNetBackend::PTv3, QStringLiteral( "FourStageRoundTower" ) );
  check( inherited.logDir.endsWith( QStringLiteral( "/ptv3_reg_fourstage_v9_normals" ) ), "CurvedRoofRoundHouse uses common suffix and legacy slug for v9" );
  check( modelPayload( inherited ).value( QStringLiteral( "model_suffix" ) ).toString() == QStringLiteral( "_v9_normals" ), "uses common suffix remotely" );
  settings.setValue( commonKey, QStringLiteral( "_v10_normals" ) );
  check( regressionConfig( PointNetBackend::PTv3, QStringLiteral( "CurvedRoofRoundHouse" ) ).logDir.endsWith(
           QStringLiteral( "/ptv3_reg_curvedround_v10_normals" ) ), "switching common suffix to v10 selects curvedround v10" );
  const auto selected = regressionConfig( PointNetBackend::PTv3, QStringLiteral( "CurvedRoofRoundHouse" ) );
  settings.setValue( commonKey, QStringLiteral( "_manual_trial_normals" ) );
  check( modelPayload( selected ).value( QStringLiteral( "model_suffix" ) ).toString() == QStringLiteral( "_v10_normals" ),
         "an in-flight request retains its selected checkpoint" );
  check( regressionConfig( PointNetBackend::PTv3, QStringLiteral( "CurvedRoofRoundHouse" ) ).logDir.endsWith(
           QStringLiteral( "/ptv3_reg_curvedround_manual_trial_normals" ) ), "custom common setting applies to the next selection without fallback" );

  settings.setValue( commonKey, QStringLiteral( "_v10_normals" ) );
  QTimer::singleShot( 0, [&] {
    auto *dialog = qobject_cast<QDialog *>( QApplication::activeModalWidget() );
    check( dialog != nullptr, "actual settings dialog opened" );
    check( dialog->findChild<QLineEdit *>( QStringLiteral( "ptv3TowerSuffixEdit" ) ) == nullptr,
           "separate tower suffix row is removed from the settings dialog" );
    auto *hint = dialog->findChild<QLabel *>( QStringLiteral( "ptv3RoutingHintLabel" ) );
    check( hint && hint->text().contains( alignV16 ) && hint->text().contains( bboxResidualV15 ) && hint->text().contains( baseline ),
           "routing hint explains v16_align, v15, and v14 routing" );
    auto *edit = dialog->findChild<QLineEdit *>( QStringLiteral( "ptv3CommonSuffixEdit" ) );
    check( edit && edit->text() == QStringLiteral( "_v10_normals" ) && edit->isVisible(), "common suffix edit is visible in the settings dialog" );
    if ( argc > 1 )
      check( dialog->grab().save( QDir( QString::fromLocal8Bit( argv[1] ) ).filePath( QStringLiteral( "model_settings.png" ) ) ), "settings preview saved" );
    edit->setText( QStringLiteral( "_v9_normals" ) );
    for ( auto *button : dialog->findChildren<QPushButton *>() )
      if ( button->text() == QStringLiteral( "确定" ) ) { button->click(); return; }
    check( false, "settings save button found" );
  } );
  ParamModelerConfig::showSettingsDialog( nullptr );
  check( ParamModelerConfig::ptv3RegressionSuffix() == QStringLiteral( "_v9_normals" ), "saving common suffix persists" );
  check( ParamModelerConfig::ptv3RegressionSuffix( QStringLiteral( "CurvedRoofRoundHouse" ) ) == QStringLiteral( "_v9_normals" ), "CurvedRoofRoundHouse follows saved common suffix" );

  QTimer::singleShot( 0, [&] {
    auto *dialog = qobject_cast<QDialog *>( QApplication::activeModalWidget() );
    check( dialog != nullptr, "settings reopen" );
    auto *edit = dialog->findChild<QLineEdit *>( QStringLiteral( "ptv3CommonSuffixEdit" ) );
    for ( auto *button : dialog->findChildren<QPushButton *>() )
      if ( button->text() == QStringLiteral( "恢复默认值" ) ) button->click();
    check( edit && edit->text() == baseline, "reset restores the common v14 default" );
    dialog->reject();
  } );
  ParamModelerConfig::showSettingsDialog( nullptr );
  check( ParamModelerConfig::ptv3RegressionSuffix() == QStringLiteral( "_v9_normals" ), "cancel does not save a reset" );

  settings.setValue( commonKey, baseline );
  const auto live = regressionConfig( PointNetBackend::PTv3, QStringLiteral( "CurvedRoofRoundHouse" ) );
  if ( argc > 1 )
  {
    QFile file( QDir( QString::fromLocal8Bit( argv[1] ) ).filePath( QStringLiteral( "model_payload.json" ) ) );
    check( file.open( QIODevice::WriteOnly ), "route payload file" );
    file.write( QJsonDocument( modelPayload( live ) ).toJson() );
  }
  std::cout << checks << " model routing/settings checks passed\n";
}
