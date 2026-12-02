/***************************************************************************
  parammodeler.cpp
  ParamModeler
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

#include "parammodeler.h"
#include "parammodeler_dock.h"
#include "qgisinterface.h"
#include <QIcon>
#include <QMenu>
#include <QDockWidget>
#include <QMessageBox>
#include <QCoreApplication>
#include <QLocale>
#include "qgsapplication.h"

// ========================================================================
// ==================== 静态常量定义（插件元数据）=======================
// ========================================================================
static const QString sName = QObject::tr( "Parametric Modeler" );
static const QString sDescription = QObject::tr( "Generate 3D building models from parameters" );
static const QString sCategory = QObject::tr( "3D" );
static const QString sPluginVersion = QStringLiteral( "Version 2.6.2" );
static const QgisPlugin::PluginType sPluginType = QgisPlugin::UI;
static const QString sPluginIcon = QStringLiteral( ":/parammodeler/plugin_icon.png" );
// ========================================================================
// ========================= 插件类实现 =================================
// ========================================================================
ParamModeler::ParamModeler( QgisInterface *iface )
  : QgisPlugin( sName, sDescription, sCategory, sPluginVersion, sPluginType )
  , mIface( iface )
  , mAction( nullptr )
  , mDock( nullptr )
{
}
ParamModeler::~ParamModeler()
{
  QCoreApplication::removeTranslator( &mTranslator );
  // 不要 delete mIface 或 mDock，QGIS 会管理
  mAction = nullptr;
  mDock = nullptr;
}
// 注册插件菜单、工具栏
void ParamModeler::initGui()
{
  // Use QGIS's interface language, not its independently configurable number locale.
  const auto app = QgsApplication::instance();
  const QLocale language( app ? app->translation() : QStringLiteral( "en" ) );
  if ( language.language() == QLocale::Chinese && language.script() != QLocale::TraditionalHanScript
       && mTranslator.load( QStringLiteral( ":/parammodeler/i18n/parammodeler_zh_CN.qm" ) ) )
    QCoreApplication::installTranslator( &mTranslator );
  QIcon icon( sPluginIcon );
  mAction = new QAction( icon, tr( "Open ParamModeler" ), this );
  mAction->setObjectName( "paramModelerAction" );
  mAction->setCheckable( true );

  connect( mAction, &QAction::triggered, this, &ParamModeler::showOrHide );

  mIface->addToolBarIcon( mAction );
  mIface->addPluginToMenu( tr( "Parametric Modeler" ), mAction );
}
// 卸载插件
void ParamModeler::unload()
{
  if ( mDock )
  {
    if ( mIface )
      mIface->removeDockWidget( mDock );
    delete mDock.data();
    mDock = nullptr;
  }
  if ( mAction )
  {
    if ( mIface )
    {
      mIface->removePluginMenu( tr( "Parametric Modeler" ), mAction );
      mIface->removeToolBarIcon( mAction );
    }
    delete mAction;
    mAction = nullptr;
  }
  QCoreApplication::removeTranslator( &mTranslator );
}
// 点击插件按钮
void ParamModeler::showOrHide()
{
  if ( !mDock )
  {
    mDock = new ParamModelerDock( mIface );
    mIface->addDockWidget( Qt::RightDockWidgetArea, mDock );
    connect( mDock, &QDockWidget::visibilityChanged, mAction, &QAction::setChecked );
  }

  if ( mAction->isChecked() )
    mDock->show();
  else
    mDock->hide();
}
// ========================================================================
// ==================== C风格导出函数（QGIS 插件接口）==================
// ========================================================================

QGISEXTERN QgisPlugin *classFactory( QgisInterface *qgisInterfacePointer )
{
  return new ParamModeler( qgisInterfacePointer );
}
QGISEXTERN const QString *name()
{
  return &sName;
}
QGISEXTERN const QString *description()
{
  return &sDescription;
}
QGISEXTERN int type()
{
  return sPluginType;
}
QGISEXTERN const QString *category()
{
  return &sCategory;
}
QGISEXTERN const QString *version()
{
  return &sPluginVersion;
}
QGISEXTERN const QString *icon()
{
  return &sPluginIcon;
}
QGISEXTERN void unload( QgisPlugin *pluginPointer )
{
  delete pluginPointer;
}
