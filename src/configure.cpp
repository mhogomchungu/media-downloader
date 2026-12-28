/*
 *
 *  Copyright (c) 2021
 *  name : Francis Banyikwa
 *  email: mhogomchungu@gmail.com
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "configure.h"
#include "tabmanager.h"
#include "mainwindow.h"
#include "networkAccess.h"
#include "utility.h"
#include "themes.h"
#include "versionInfo.h"

#include <array>

#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QDesktopServices>
#include <QClipboard>
#include <QSignalBlocker>
#include <QUrl>

configure::configure( const Context& ctx ) :
	m_ctx( ctx ),
	m_settings( m_ctx.Settings() ),
	m_ui( m_ctx.Ui() ),
	m_mainWindow( m_ctx.mainWidget() ),
	m_tabManager( m_ctx.TabManager() ),
	m_engines( m_ctx.Engines() ),
	m_tablePresetOptions( *m_ui.tableWidgetConfigurePresetOptions,0,m_ctx.mainWidget().font() ),
	m_tableUrlToDefaultEngine( *m_ui.tableWidgetConfigureUrl,0,m_ctx.mainWidget().font() ),
	m_tableDefaultDownloadOptions( *m_ui.tableWidgetEnginesDefaultOptions,0,m_ctx.mainWidget().font() ),
	m_presetOptions( m_ctx,m_settings ),
	m_downloadDefaultOptions( m_ctx,true,"downloadDefaultOptions.json" ),
	m_downloadEngineDefaultOptions( m_ctx,false,"downloadEngineDefaultOptions.json" )
{
	m_ui.pbConfigureSetPathToCookieFile->setIcon( m_settings.getIcon( "cookie" ) ) ;
	m_ui.pbOpenThemeFolder->setIcon( m_settings.getIcon( "extensions" ) ) ;
	m_ui.pbOpenBinFolder->setIcon( m_settings.getIcon( "executable" ) ) ;
	m_ui.pbConfigureDownloadPath->setIcon( m_settings.getIcon( "folder" ) ) ;
	m_ui.pbOpenExtensionFolder->setIcon( m_settings.getIcon( "folder" ) ) ;

	m_ui.pbConfigureAddToPresetList->setObjectName( "Add" ) ;
	m_ui.pbConfigureAddToPresetList->setText( tr( "Add" ) ) ;

	m_ui.pbConfigureSetPresetDefaults->setText( tr( "Set Defaults" ) ) ;
	m_ui.pbConfigureSetPresetDefaults->setObjectName( "Set Defaults" ) ;

	this->confirmResetMakeVisible( false ) ;
	this->setVisibilityEditConfigFeature( false ) ;
	m_ui.cbDenoEnableAutoDownload->setChecked( m_settings.denoEnableAutoDownload() ) ;

	auto scaleFactor = QString::number( m_settings.highDpiScalingFactorValue() ) ;

	if( scaleFactor == "1" ){

		scaleFactor = "1.0" ;
	}

	auto scaleFactorString = tr( "Current Ui Scale Factor: %1" ) ;

	m_ui.labelUIScaleCurrentValue->setText( scaleFactorString.arg( scaleFactor ) ) ;

	m_ui.tableWidgetConfigureUrl->setColumnWidth( 0,180 ) ;

	m_ui.tabWidgetConfigure->setCurrentIndex( 0 ) ;

	auto themesFolderPath = m_engines.engineDirPaths().themePath() ;

	themes ths( themesFolderPath ) ;

	auto themeName = m_settings.themeName() ;
	ths.setComboBox( *m_ui.comboBoxConfigureDarkTheme,themeName ) ;

	if( themeName.contains( "dark",Qt::CaseInsensitive ) ){

		if( utility::platformIsWindows() ){

			utility::windowsSetDarkModeTitleBar( m_ctx ) ;
		}
	}

	m_tablePresetOptions.setCurrentItemChanged( 0 ) ;

	m_tableUrlToDefaultEngine.setCurrentItemChanged( 0 ) ;

	m_tableDefaultDownloadOptions.setCurrentItemChanged( 0 ) ;

	connect( m_ui.pbConfigureConfirmResetYes,&QPushButton::clicked,[ this ](){

		this->confirmResetMakeVisible( false ) ;

		m_presetOptions.setDefaults() ;
		m_tablePresetOptions.clear() ;

		this->showOptions() ;
	} ) ;

	m_ui.cbUseArchiveFile->setChecked( m_ctx.Settings().useInternalArchiveFile() ) ;

	connect( m_ui.cbUseArchiveFile,&QCheckBox::toggled,[ this ]( bool e ){

		m_ctx.Settings().setUseInternalArchiveFile( e ) ;
	} ) ;

	connect( m_ui.pbConfigureConfirmResetNo,&QPushButton::clicked,[ this ](){

		this->confirmResetMakeVisible( false ) ;
	} ) ;

	connect( m_ui.pbConfigureSaveEditOption,&QPushButton::clicked,[ this ](){

		auto row = m_tableDefaultDownloadOptions.currentRow() ;

		if( row != -1 ){

			auto Old = m_tableDefaultDownloadOptions.item( row,1 ).text() ;

			auto New = m_ui.textEditConfigureEditOption->toPlainText() ;

			auto mm = m_ui.cbConfigureEngines->currentText() ;

			m_downloadEngineDefaultOptions.replace( mm,Old,New ) ;

			const auto& s = m_ctx.Engines().getEngineByName( mm ) ;

			if( s ){

				this->populateOptionsTable( s.value(),row ) ;
			}
		}

		this->setVisibilityEditConfigFeature( false ) ;
	} ) ;

	connect( m_ui.pbConfigureSaveEditOptionCancel,&QPushButton::clicked,[ this ](){

		this->setVisibilityEditConfigFeature( false ) ;
	} ) ;

	connect( m_ui.pbOpenThemeFolder,&QPushButton::clicked,[ themesFolderPath ](){

		QDesktopServices::openUrl( QUrl::fromLocalFile( themesFolderPath ) ) ;
	} ) ;

	connect( m_ui.pbOpenBinFolder,&QPushButton::clicked,[ this ](){

		const auto& m = m_engines.engineDirPaths().binPath() ;

		QDesktopServices::openUrl( QUrl::fromLocalFile( m ) ) ;
	} ) ;

	connect( m_ui.pbOpenExtensionFolder,&QPushButton::clicked,[ this ](){

		const auto& m = m_engines.engineDirPaths().enginePath() ;

		QDesktopServices::openUrl( QUrl::fromLocalFile( m ) ) ;
	} ) ;

	class scaleUi
	{
	public:
		enum class action{ up,down,reset } ;
		scaleUi( configure& parent,scaleUi::action s ) : m_parent( parent ),m_action( s )
		{
		}
		void operator()()
		{
			m_parent.m_scaleButtonPressed = true ;

			m_parent.m_ui.pbConfigureScaleDown->setEnabled( false ) ;
			m_parent.m_ui.pbConfigureScaleUp->setEnabled( false ) ;
			m_parent.m_ui.pbConfigureScaleReset->setEnabled( false ) ;

			auto s = m_parent.m_settings.highDpiScalingFactorValue() ;

			auto interval = m_parent.m_settings.highDpiScalingFactorInterval() ;

			if( m_action == scaleUi::action::up ){

				s = qMin( 4.0,s + interval ) ;

			}else if( m_action == scaleUi::action::down ){

				s = qMax( 0.5,s - interval ) ;
			}else{
				s = 1.0 ;
			}

			s = qRound( s * 100.0 ) / 100.0 ;

			auto m = QString::number( s ) ;

			if( m == "1" ){

				m = "1.0" ;
			}

			auto w = QObject::tr( "New Ui Scale Factor: %1" ) ;

			m_parent.m_ui.labelUIScaleCurrentValue->setText( w.arg( m ) ) ;

			m_parent.m_settings.setHighDpiScalingFactorValue( s ) ;
		}
	private:
		configure& m_parent ;
		scaleUi::action m_action ;
	} ;

	connect( m_ui.pbConfigureScaleDown,&QPushButton::clicked,scaleUi( *this,scaleUi::action::down ) ) ;

	connect( m_ui.pbConfigureScaleUp,&QPushButton::clicked,scaleUi( *this,scaleUi::action::up ) ) ;

	connect( m_ui.pbConfigureScaleReset,&QPushButton::clicked,scaleUi( *this,scaleUi::action::reset ) ) ;

	auto cc = static_cast< void ( QComboBox::* )( int ) >( &QComboBox::currentIndexChanged ) ;

	connect( m_ui.comboBoxConfigureDarkTheme,cc,[ this,themesFolderPath ]( int index ){

		if( index != -1 ){

			themes t( themesFolderPath ) ;

			if( index < t.typesUntranslated().size() ){

				m_settings.setThemeName( t.unTranslatedAt( index ) ) ;
			}
		}
	} ) ;

	if( m_settings.showVersionInfoAndAutoDownloadUpdates() ){

		m_ui.comboBoxActionsWhenStarting->setCurrentIndex( 0 ) ;

	}else if( m_settings.showLocalAndLatestVersionInformation() ){

		m_ui.comboBoxActionsWhenStarting->setCurrentIndex( 1 ) ;

	}else if( m_settings.showLocalVersionInformationOnly() ){

		m_ui.comboBoxActionsWhenStarting->setCurrentIndex( 2 ) ;
	}else{
		m_ui.comboBoxActionsWhenStarting->setCurrentIndex( 3 ) ;
	}

	connect( m_ui.comboBoxActionsWhenStarting,cc,[ this ]( int index ){

		m_settings.setShowVersionInfoAndAutoDownloadUpdates( index == 0 ) ;
		m_settings.setShowLocalAndLatestVersionInformation( index == 1 ) ;
		m_settings.setShowLocalVersionInformationOnly( index == 2 ) ;
	} ) ;

	connect( m_ui.pbConfigureAddToPresetList,&QPushButton::clicked,[ this ](){

		auto a = m_ui.lineEditConfigureWebsite->text() ;
		auto b = m_ui.lineEditConfigureUiName->text() ;
		auto c = m_ui.lineEditConfigurePresetOptions->text() ;

		if( !a.isEmpty() && !b.isEmpty() ){

			auto action = m_ui.pbConfigureAddToPresetList->objectName() ;

			if( action == "Add" ){

				m_tablePresetOptions.add( a,b,c ) ;
				m_tablePresetOptions.selectLast() ;
			}else{
				auto row = m_tablePresetOptions.currentRow() ;

				if( row != -1 ){

					m_tablePresetOptions.replace( row,a,b,c ) ;
				}

				m_ui.pbConfigureAddToPresetList->setObjectName( "Add" ) ;
				m_ui.pbConfigureAddToPresetList->setText( tr( "Add" ) ) ;

				m_tablePresetOptions.setEnabled( true ) ;

				m_ui.pbConfigureSetPresetDefaults->setText( tr( "Set Defaults" ) ) ;
				m_ui.pbConfigureSetPresetDefaults->setObjectName( "Set Defaults" ) ;
			}

			m_ui.lineEditConfigureUiName->clear() ;
			m_ui.lineEditConfigurePresetOptions->clear() ;
			m_ui.lineEditConfigureWebsite->clear() ;
		}
	} ) ;

	m_tableUrlToDefaultEngine.connect( &QTableWidget::customContextMenuRequested,[ this ]( QPoint ){

		QMenu m ;

		connect( m.addAction( tr( "Remove" ) ),&QAction::triggered,[ this ](){

			auto m = m_tableUrlToDefaultEngine.currentRow() ;

			if( m != -1 ){

				const auto& s = m_tableUrlToDefaultEngine.stuffAt( m ) ;
				m_downloadDefaultOptions.removeDownloadDefaultOptions( s ) ;
				m_tableUrlToDefaultEngine.removeRow( m ) ;
				m_tableUrlToDefaultEngine.selectLast() ;
			}
		} ) ;

		m.exec( QCursor::pos() ) ;
	} ) ;

	m_tableDefaultDownloadOptions.connect( &QTableWidget::customContextMenuRequested,[ this ]( QPoint ){

		QMenu m ;

		connect( m.addAction( tr( "Set As Default" ) ),&QAction::triggered,[ this ](){

			auto m = m_tableDefaultDownloadOptions.currentRow() ;

			if( m != -1 ){

				auto mm = m_ui.cbConfigureEngines->currentText() ;

				const auto& s = m_ctx.Engines().getEngineByName( mm ) ;

				if( s ){
					auto obj = m_tableDefaultDownloadOptions.stuffAt( m ) ;

					m_downloadEngineDefaultOptions.setAsDefault( obj ) ;

					this->populateOptionsTable( s.value(),m ) ;
				}
			}
		} ) ;

		connect( m.addAction( tr( "Remove" ) ),&QAction::triggered,[ this ](){

			auto m = m_tableDefaultDownloadOptions.currentRow() ;

			if( m != -1 ){

				auto obj = m_tableDefaultDownloadOptions.stuffAt( m ) ;
				m_downloadEngineDefaultOptions.remove( obj ) ;

				auto mm = m_ui.cbConfigureEngines->currentText() ;

				const auto& s = m_ctx.Engines().getEngineByName( mm ) ;

				if( s ){

					this->populateOptionsTable( s.value() ) ;
				}
			}
		} ) ;

		connect( m.addAction( tr( "Copy" ) ),&QAction::triggered,[ this ](){

			auto s = m_tableDefaultDownloadOptions.currentRow() ;

			auto m = QApplication::clipboard() ;

			if( s != -1 && m ){

				auto obj = m_tableDefaultDownloadOptions.stuffAt( s ) ;

				auto str = obj.value( "options" ).toString() ;

				if( !str.isEmpty() ){

					m->setText( str ) ;
				}
			}
		} ) ;

		connect( m.addAction( tr( "Edit" ) ),&QAction::triggered,[ this ](){

			auto row = m_tableDefaultDownloadOptions.currentRow() ;

			if( row != -1 ){

				auto m = m_tableDefaultDownloadOptions.item( row,1 ).text() ;

				m_ui.textEditConfigureEditOption->setText( m ) ;

				this->setVisibilityEditConfigFeature( true ) ;
			}
		} ) ;

		m.exec( QCursor::pos() ) ;
	} ) ;

	connect( m_ui.pbAddDefaultDownloadOption,&QPushButton::clicked,[ this ](){

		auto m = m_ui.lineEditAddDefaultDownloadOption->text() ;

		if( !m.isEmpty() ){

			auto mm = m_ui.cbConfigureEngines->currentText() ;

			const auto& s = m_ctx.Engines().getEngineByName( mm ) ;

			if( s ){

				m_downloadEngineDefaultOptions.addOpt( s->name(),m ) ;

				this->populateOptionsTable( s.value() ) ;

				m_ui.lineEditAddDefaultDownloadOption->clear() ;
			}
		}
	} ) ;

	connect( m_ui.pbConfigureManageUrl,&QPushButton::clicked,[ this ](){

		auto a = m_ui.lineEditConfigureManageUrl->text() ;
		auto b = m_ui.lineEditConfigureManageOptions->text() ;
		auto c = m_ui.cbConfigureEnginesUrlManager->currentText() ;

		if( !a.isEmpty() ){

			m_ui.lineEditConfigureManageUrl->clear() ;
			m_ui.lineEditConfigureManageOptions->clear() ;

			auto obj = m_downloadDefaultOptions.add( a,b,c ) ;

			m_tableUrlToDefaultEngine.add( std::move( obj ),a,b ) ;

			m_tableUrlToDefaultEngine.selectLast() ;
		}
	} ) ;

	m_tablePresetOptions.connect( &QTableWidget::customContextMenuRequested,[ this ]( QPoint ){

		QMenu m ;

		connect( m.addAction( tr( "Remove" ) ),&QAction::triggered,[ this ](){

			auto row = m_tablePresetOptions.currentRow() ;

			if( row != -1 ){

				m_tablePresetOptions.removeRow( row ) ;
			}
		} ) ;

		connect( m.addAction( tr( "Copy" ) ),&QAction::triggered,[ this ](){

			auto row = m_tablePresetOptions.currentRow() ;
			auto col = m_tablePresetOptions.columnClicked() ;

			if( row != -1 && col != -1 ){

				auto mm = QApplication::clipboard() ;

				if( mm ){

					mm->setText( m_tablePresetOptions.item( row,col ).text() ) ;
				}
			}
		} ) ;

		connect( m.addAction( tr( "Edit" ) ),&QAction::triggered,[ this ](){

			auto row = m_tablePresetOptions.currentRow() ;

			if( row != -1 ){

				m_tablePresetOptions.setEnabled( false ) ;

				auto a = m_tablePresetOptions.item( row,0 ).text() ;
				auto b = m_tablePresetOptions.item( row,1 ).text() ;
				auto c = m_tablePresetOptions.item( row,2 ).text() ;

				m_ui.lineEditConfigureWebsite->setText( a ) ;
				m_ui.lineEditConfigureUiName->setText( b ) ;
				m_ui.lineEditConfigurePresetOptions->setText( c ) ;

				m_ui.pbConfigureAddToPresetList->setText( tr( "Edit" ) ) ;
				m_ui.pbConfigureAddToPresetList->setObjectName( "Edit" ) ;

				m_ui.pbConfigureSetPresetDefaults->setText( tr( "Cancel" ) ) ;
				m_ui.pbConfigureSetPresetDefaults->setObjectName( "Cancel" ) ;
			}
		} ) ;

		m.exec( QCursor::pos() ) ;
	} ) ;

	connect( m_ui.cbConfigureEngines,cc,[ this ]( int index ){

		if( index != -1 ){

			auto m = m_ui.cbConfigureEngines->itemText( index ) ;

			auto s = m_engines.getEngineByName( m ) ;

			if( s ){

				this->populateOptionsTable( s.value() ) ;
			}

			this->setEngineOptions( m,engineOptions::options ) ;
		}
	} ) ;

	connect( m_ui.cbConfigureEnginesUrlManager,cc,[ this ]( int index ){

		if( index != -1 ){

			auto m = m_ui.cbConfigureEnginesUrlManager->itemText( index ) ;

			this->setEngineOptions( m,engineOptions::url ) ;
		}
	} ) ;

	connect( m_ui.pbConfigureQuit,&QPushButton::clicked,[ this ](){

		//this->saveOptions() ;
		m_ctx.mainWindow().quitApp() ;
	} ) ;

	connect( m_ui.pbConfigureSave,&QPushButton::clicked,[ this ](){

		this->saveOptions() ;
	} ) ;

	utility::connectQCheckBox( m_ui.cbShowTrayIcon,[ this ]( bool checked ){

		m_settings.setshowTrayIcon( checked ) ;

		m_ctx.mainWindow().showTrayIcon( checked ) ;
	} ) ;

	m_ui.pbConfigureAddAPlugin->setMenu( this->addExtenion() ) ;

	this->updateExtensionsRemoveList() ;

	connect( &m_menu,&QMenu::triggered,[ & ]( QAction * ac ){

		auto m = ac->objectName() ;

		if( !m.isEmpty() ){

			auto id = utility::loggerID() ;

			if( m == m_ctx.appName() ){

				class meaw : public networkAccess::status
				{
				public:
					meaw( const Context& ctx,int id ) :
						m_ctx( ctx ),m_id( id )
					{
					}
					void done()
					{
						m_ctx.TabManager().enableAll() ;
					}
					int id()
					{
						return m_id ;
					}
				private:
					const Context& m_ctx ;
					int m_id ;
				} ;

				auto tt = util::types::type_identity< meaw >() ;

				m_ctx.network().updateMediaDownloader( { tt,m_ctx,id } ) ;
			}else{
				const auto& engine = m_ctx.Engines().defaultEngine( m,id ) ;

				this->downloadFromGitHub( { engine,id } ) ;
			}
		}
	} ) ;

	this->resetMenu() ;

	auto s = static_cast< void( QComboBox::* )( int ) >( &QComboBox::activated ) ;

	connect( m_ui.cbConfigureLanguage,s,[ & ]( int s ){

		const auto& languages = m_settings.localizationLanguages() ;

		if( s != -1 && s < languages.size() ){

			const auto& m = languages.at( s ) ;

			m_settings.setLocalizationLanguage( m ) ;

			m_ctx.Translator().setLanguage( m ) ;

			m_ctx.mainWindow().retranslateUi() ;

			m_tabManager.reTranslateUi() ;

			m_ctx.logger().reTranslateLogWindow() ;
		}
	} ) ;

	connect( m_ui.pbConfigureSetPresetDefaults,&QPushButton::clicked,[ this ](){

		if( m_ui.pbConfigureSetPresetDefaults->objectName() == "Set Defaults" ){

			this->confirmResetMakeVisible( true ) ;
		}else{
			m_ui.lineEditConfigureWebsite->clear() ;
			m_ui.lineEditConfigureUiName->clear() ;
			m_ui.lineEditConfigurePresetOptions->clear() ;

			m_ui.pbConfigureSetPresetDefaults->setText( tr( "Set Defaults" ) ) ;
			m_ui.pbConfigureSetPresetDefaults->setObjectName( "Set Defaults" ) ;

			m_ui.pbConfigureAddToPresetList->setObjectName( "Add" ) ;
			m_ui.pbConfigureAddToPresetList->setText( tr( "Add" ) ) ;

			m_tablePresetOptions.setEnabled( true ) ;
		}
	} ) ;

	connect( m_ui.pbConfigureDownloadPath,&QPushButton::clicked,[ this ](){

		auto a = tr( "Set Download Folder" ) ;
		auto b = m_settings.downloadFolder() ;
		auto c = QFileDialog::ShowDirsOnly ;

		auto e = QFileDialog::getExistingDirectory( &m_mainWindow,a,b,c ) ;

		if( !e.isEmpty() ){

			m_ui.lineEditConfigureDownloadPath->setText( e ) ;
		}
	} ) ;

	connect( m_ui.pbConfigureEngineDefaultOptions,&QPushButton::clicked,[ & ](){

		auto mm = m_ui.cbConfigureEngines->currentText() ;

		const auto& s = m_engines.getEngineByName( mm ) ;

		if( s ){

			m_downloadEngineDefaultOptions.removeAll( s->name() ) ;

			this->populateOptionsTable( s.value() ) ;
		}
	} ) ;

	connect( m_ui.pbConfigureSetPathToCookieFile,&QPushButton::clicked,[ this ](){

		auto a = tr( "Select A Cookie File" ) ;
		auto b = utility::homePath() ;

		auto m = QFileDialog::getOpenFileName( &m_ctx.mainWidget(),a,b ) ;

		if( !m.isEmpty() ){

			m_ui.lineEditConfigureCookieBrowserName->setText( m ) ;
		}
	} ) ;

	m_ui.cbCookieSource->setChecked( m_settings.cookieSourceSetToBrowerName() ) ;

	utility::connectQCheckBox( m_ui.cbCookieSource,[ this ]( bool checked ){

		m_settings.setCookieSourceSetToBrowerName( checked ) ;

		this->setCookieSourceLabel( checked ) ;
	} ) ;

	m_ui.lineEditConfigureDownloadPath->setText( m_settings.downloadFolder() ) ;

	m_ui.cbAutoHideDownloadCompleted->setChecked( m_settings.autoHideDownloadWhenCompleted() ) ;

	m_ui.cbconfigureAutoDownload->setChecked( m_settings.autoDownloadWhenAddedInBatchDownloader() ) ;

	m_ui.cbConfigureNotifyWhenAllDownloadCompltes->setChecked( m_settings.desktopNotifyOnAllDownloadComplete() ) ;
	m_ui.cbConfigureNotifyWhenDownloadComplete->setChecked( m_settings.desktopNotifyOnDownloadComplete() ) ;

	m_ui.cbConfigureUseSystemEngine->setChecked( m_settings.useSystemEngine() ) ;
	m_ui.cbConfigureUseSystemSupportingEngine->setChecked( m_settings.useSystemSupportingEngine() ) ;

	auto ss = m_settings.showMetaDataInBatchDownloader() ;

	m_ui.cbConfigureShowMetaDataInBatchDownloader->setChecked( ss ) ;

	m_ui.cbAutoSaveNotDownloadedMedia->setChecked( m_settings.autoSavePlaylistOnExit() ) ;

	m_ui.cbShowTrayIcon->setChecked( m_settings.showTrayIcon() ) ;

	auto mm = QString::number( m_settings.maxConcurrentDownloads() ) ;

	m_ui.lineEditConfigureMaximuConcurrentDownloads->setText( mm ) ;

	const auto proxy      = m_ctx.Settings().getProxySettings() ;
	const auto proxy_type = proxy.types() ;

	if( !utility::platformIsWindows() ){

		auto systemProxyHeight = m_ui.rbUseSystemProxy->height() ;
		m_ui.rbUseSystemProxy->hide() ;

		const auto& fromEnv = m_ui.rbGetFromEnv ;

		fromEnv->move( fromEnv->x(),fromEnv->y() - systemProxyHeight ) ;

		const auto& manual = m_ui.rbUseManualProxy ;
		manual->move( manual->x(),manual->y() - systemProxyHeight ) ;
	}

	if( proxy_type.manual() ){

		m_ui.rbUseManualProxy->setChecked( true ) ;
		m_ui.lineEditCustormProxyAddress->setEnabled( true ) ;
		m_ui.labelProxy->setEnabled( true ) ;
	}else{
		m_ui.lineEditCustormProxyAddress->setEnabled( false ) ;
		m_ui.labelProxy->setEnabled( false ) ;

		if( proxy_type.env() ){

			m_ui.rbGetFromEnv->setChecked( true ) ;

		}else if( proxy_type.system() ){

			m_ui.rbUseSystemProxy->setChecked( true ) ;

		}else if( proxy_type.none() ){

			m_ui.rbNoProxy->setChecked( true ) ;
		}
	}

	m_ui.lineEditCustormProxyAddress->setText( proxy.proxyAddress() ) ;

	connect( m_ui.rbNoProxy,&QRadioButton::toggled,[ this ]( bool s ){

		if( s ){

			this->updateProxySettings( settings::proxySettings::Type::none ) ;
		}
	} ) ;

	connect( m_ui.rbUseManualProxy,&QRadioButton::toggled,[ this ]( bool s ){

		m_ui.lineEditCustormProxyAddress->setEnabled( s ) ;
		m_ui.labelProxy->setEnabled( s ) ;

		if( s ){

			auto a = settings::proxySettings::Type::manual ;
			auto e = m_ui.lineEditCustormProxyAddress->text() ;
			auto m = m_settings.getProxySettings() ;

			m_ctx.TabManager().setProxy( m.setProxySettings( a,e ),a ) ;
		}
	} ) ;

	connect( m_ui.rbUseSystemProxy,&QRadioButton::toggled,[ this ]( bool s ){

		if( s ){

			this->updateProxySettings( settings::proxySettings::Type::system ) ;
		}
	} ) ;

	connect( m_ui.rbGetFromEnv,&QRadioButton::toggled,[ this ]( bool s ){

		if( s ){

			this->updateProxySettings( settings::proxySettings::Type::env ) ;
		}
	} ) ;

	this->showOptions() ;
}

void configure::keyPressed( utility::mainWindowKeyCombo )
{
}

void configure::updateProxySettings( settings::proxySettings::Type s )
{
	m_ui.lineEditCustormProxyAddress->setEnabled( false ) ;
	m_ui.labelProxy->setEnabled( false ) ;
	m_ctx.TabManager().setProxy( m_settings.getProxySettings().setProxySettings( s ),s ) ;
}

void configure::confirmResetMakeVisible( bool e )
{
	m_ui.labelBaseConfirmResetPreset->setVisible( e ) ;
	m_ui.labelBaseConfirmResetPresetText->setVisible( e ) ;
	m_ui.pbConfigureConfirmResetNo->setVisible( e ) ;
	m_ui.pbConfigureConfirmResetYes->setVisible( e ) ;
}

void configure::setCookieSourceLabel( bool e )
{
	auto name = m_ui.cbConfigureEngines->currentText() ;

	if( e ){

		auto m = m_settings.cookieBrowserName( name ) ;

		m_ui.lineEditConfigureCookieBrowserName->setText( m ) ;

		m_ui.labelPathToCookieFile->setText( tr( "Name Of Web Browser To Get Cookies From" ) ) ;
	}else{
		auto m = m_settings.cookieBrowserTextFilePath( name ) ;

		m_ui.lineEditConfigureCookieBrowserName->setText( m ) ;

		m_ui.labelPathToCookieFile->setText( tr( "Set Path To Cookie File" ) ) ;
	}

	m_ui.pbConfigureSetPathToCookieFile->setEnabled( !e ) ;
}

void configure::downloadExtension( const QString& name )
{
	auto url = this->setUrl( name ) ;

	m_ctx.TabManager().basicDownloader().setAsActive() ;

	auto id = utility::loggerID() ;

	m_ctx.logger().add( QObject::tr( "Downloading" ) + ": " + url,id ) ;

	class woof
	{
	public:
		woof( configure& p,const QString& name,int id ) :
			m_parent( p ),m_name( name ),m_id( id )
		{
		}
		void operator()( const utils::network::reply& reply )
		{
			if( reply.success() ){

				m_parent.addEngine( reply.data(),m_name ) ;
			}else{
				auto mm = QObject::tr( "Download Failed" ) ;

				mm += ": " + reply.errorString() ;

				m_parent.m_ctx.logger().add( mm,m_id ) ;
			}
		}
	private:
		configure& m_parent ;
		QString m_name ;
		int m_id ;
	} ;

	m_ctx.network().get( url,woof( *this,name,id ) ) ;
}

QString configure::setUrl( const QString& e )
{
	QString hash = "81372c8ac7f1997e717f4fe30f06ef835783a80f" ;

	QString url = "https://raw.githubusercontent.com/mhogomchungu/media-downloader/" ;

	return url + hash + "/extensions/" + e ;
}

void configure::checkExtensionUpdate()
{
	class updates
	{
	public:
		struct entry
		{
			entry( const char * n,int m ) : name( n ),minVersion( m )
			{
			}
			QString name ;
			int minVersion ;
		} ;
		auto begin()
		{
			return m_updates.begin() ;
		}
		auto end()
		{
			return m_updates.end() ;
		}
		updates()
		{
			m_updates.emplace_back( "yt-dlp",4 ) ;
			m_updates.emplace_back( "yt-dlp-nightly",4 ) ;
			m_updates.emplace_back( "ytdl-patched",1 ) ;
			m_updates.emplace_back( "gallery-dl",3 ) ;
			m_updates.emplace_back( "svtplay-dl",2 ) ;
			m_updates.emplace_back( "you-get",1 ) ;
			m_updates.emplace_back( "yt-dlp-aria2c",3 ) ;
			m_updates.emplace_back( "yt-dlp-ffmpeg",3 ) ;
		}
	private:
		std::vector< entry > m_updates ;
	} ;

	for( const auto& it : updates() ){

		const auto& m = m_ctx.Engines().getEngineByName( it.name ) ;

		if( m ){

			const auto& engine = m.value() ;

			const auto& configVersion = engine.configFileVersion() ;

			auto v = configVersion.isEmpty() ? 0 : configVersion.toInt() ;

			if( v < it.minVersion ){

				this->downloadExtension( engine.name() + ".json" ) ;
			}
		}
	}
}

void configure::clearFlatpakTmpFiles( const QString& s )
{
	class woof
	{
	public:
		woof( const QString& e ) : m_path( e )
		{
		}
		void operator()( const QString& e  )
		{
			if( e.endsWith( ".m3u8" ) ){

				QFile::remove( m_path + "/" + e ) ;
			}
		}
	private:
		QString m_path ;
	} ;

	auto ee = s + "/tmp" ;

	directoryManager::readAll( ee ).forEachFile( woof( ee ) ) ;
}

void configure::clearStuff()
{
	class meaw
	{
	public:
		meaw( configure& s ) :
			m_parent( &s ),
			m_settings( s.m_ctx.Settings() ),
			m_basePath( s.m_ctx.Engines().engineDirPaths().basePath() )
		{
		}
		void bg()
		{
			if( utility::platformIsWindows() ){

				this->deleteOldUpdatedVersions() ;

			}else if( utility::platformisFlatPak() ){

				configure::clearFlatpakTmpFiles( m_basePath ) ;

				m_settings.flatpakIntance().getVLC().checkAvailability() ;
			}
		}
		void fg()
		{
			if( m_parent && !m_parent->m_exiting ){

				m_parent->checkExtensionUpdate() ;
			}
		}
	private:
		void deleteOldUpdatedVersions()
		{
			class woof
			{
			public:
				woof( const QString& e ) : m_path( e )
				{
				}
				void operator()( const QString& e  )
				{
					auto a = "markedForDeletion-" ;
					auto b = "update-" ;

					if( utils::misc::startsWithAny( e,a,b ) ){

						QDir( m_path + "/" + e ).removeRecursively() ;
					}
				}
			private:
				const QString& m_path ;
			} ;

			directoryManager::readAll( m_basePath ).forEachFolder( woof( m_basePath ) ) ;
		}
		QPointer< configure > m_parent ;
		settings& m_settings ;
		QString m_basePath ;
	} ;

	utils::qthread::run( meaw( *this ) ) ;
}

void configure::init_done()
{
	this->setCookieSourceLabel( m_settings.cookieSourceSetToBrowerName() ) ;

	m_tablePresetOptions.selectLast() ;

	this->clearStuff() ;
}

void configure::retranslateUi()
{
	this->resetMenu() ;

	this->setUpdateMenu() ;

	QSignalBlocker block( m_ui.comboBoxConfigureDarkTheme ) ;

	themes( m_engines.engineDirPaths().themePath() ).setComboBox( *m_ui.comboBoxConfigureDarkTheme,m_settings.themeName() ) ;
}

void configure::setUpdateMenu()
{
	m_menu.clear() ;

	auto ac = m_menu.addAction( m_ctx.appName() ) ;

	ac->setObjectName( m_ctx.appName() ) ;

	ac->setEnabled( utility::platformIsWindows() ) ;

	m_menu.addSeparator() ;

	for( const auto& it : m_ctx.Engines().getEngines() ){

		if( !it.supportingEngine() || it.updatableSupportingEngine() ){

			auto ac = m_menu.addAction( it.name() ) ;

			ac->setObjectName( it.name() ) ;

			ac->setEnabled( it.validDownloadUrl() ) ;
		}
	}

	m_ui.pbConfigureUpdateExtensions->setMenu( &m_menu ) ;
}

void configure::downloadFromGitHub( const engines::Iterator& iter )
{
	struct meaw : public networkAccess::report
	{
		void done() override
		{
			//?????
		}
		void failed() override
		{
			//?????
		}
	} ;

	m_ctx.network().download( iter,util::types::type_identity< meaw >() ) ;
}

void configure::tabEntered()
{
	this->setUpdateMenu() ;

	auto mm = m_ui.cbConfigureEngines->currentText() ;

	auto s = m_engines.getEngineByName( mm ) ;

	if( s ){

		this->populateOptionsTable( s.value() ) ;
	}
}

void configure::populateOptionsTable( const engines::engine& s,int selectRow )
{
	auto enable = !s.supportingEngine() ;

	m_ui.lineEditConfigureTextEncoding->setEnabled( enable ) ;

	m_ui.pbAddDefaultDownloadOption->setEnabled( enable ) ;

	m_ui.lineEditAddDefaultDownloadOption->setEnabled( enable ) ;

	m_ui.pbConfigureEngineDefaultOptions->setEnabled( enable ) ;

	m_tableDefaultDownloadOptions.setEnabled( enable ) ;

	m_ui.labelConfigureOptionsToAdd->setEnabled( enable ) ;

	m_ui.lineEditConfigureTextEncoding->setText( m_settings.textEncoding( s.name() ) ) ;

	m_ui.lineEditConfigureTextEncoding->setEnabled( s.supportsTextEnconding() ) ;

	m_tableDefaultDownloadOptions.clear() ;

	m_ui.labelConfigureTextEncoding->setText( tr( "Text Encoding" ) ) ;

	if( s.supportingEngine() ){

		if( s.name() == "deno" ){

			m_ui.lineEditConfigureTextEncoding->setVisible( false ) ;

			m_ui.cbDenoEnableAutoDownload->setVisible( true ) ;

			m_ui.labelConfigureTextEncoding->setText( tr( "Enable AutoDownloading" ) ) ;
		}

		return ;
	}

	m_ui.lineEditConfigureTextEncoding->setVisible( true ) ;
	m_ui.cbDenoEnableAutoDownload->setVisible( false ) ;

	m_downloadEngineDefaultOptions.forEach( [ &s,this ]( const configure::downloadDefaultOptions::qOpts& opts ){

		if( s.name() == opts.engineName() ){

			m_tableDefaultDownloadOptions.add( opts.toJson(),opts.inUseStr(),opts.opts() ) ;
		}

		return false ;
	} ) ;

	if( m_tableDefaultDownloadOptions.rowCount() == 0 ){

		const auto& e = s.defaultDownLoadCmdOptions() ;

		if( !e.isEmpty() ){

			auto b = e.join( " " ) ;

			auto obj = m_downloadEngineDefaultOptions.addOpt( s.name(),b ) ;

			m_tableDefaultDownloadOptions.add( std::move( obj ),"yes",b ) ;
		}
	}

	if( selectRow == -1 ){

		m_tableDefaultDownloadOptions.selectLast() ;
	}else{
		m_tableDefaultDownloadOptions.selectRow( selectRow ) ;
	}
}

void configure::tabExited()
{
	//this->saveOptions() ;
}

void configure::updateEnginesList( const QStringList& e )
{
	auto& cb = *m_ui.cbConfigureEngines ;
	auto& xb = *m_ui.cbConfigureEnginesUrlManager ;

	cb.clear() ;
	xb.clear() ;

	for( const auto& it : e ){

		cb.addItem( it ) ;
		xb.addItem( it ) ;

		this->setEngineOptions( it,engineOptions::both ) ;
	}

	if( cb.count() ){

		cb.setCurrentIndex( 0 ) ;

		const auto& m = m_ctx.Engines().getEngineByName( "deno" ) ;

		if( m ){

			cb.addItem( m->name() ) ;
		}
	}

	if( xb.count() ){

		xb.setCurrentIndex( 0 ) ;
	}

	this->setEngineOptions( cb.currentText(),engineOptions::both ) ;
}

QString configure::engineDefaultDownloadOptions( const QString& engineName )
{
	QString options ;

	m_downloadEngineDefaultOptions.forEach( [ & ]( const configure::downloadDefaultOptions::qOpts& opts ){

		if( opts.engineName() == engineName && opts.inUse() ){

			options = opts.opts() ;

			return true ;
		}else{
			return false ;
		}
	} ) ;

	return options ;
}

void configure::engineSetDefaultDownloadOptions( const engines::engine& engine )
{
	std::vector< configure::downloadDefaultOptions::qOpts > options ;

	const auto& engineName = engine.name() ;

	m_downloadEngineDefaultOptions.forEach( [ & ]( configure::downloadDefaultOptions::qOpts obj ){

		if( obj.engineName() == engineName ){

			options.emplace_back( obj.move() ) ;
		}

		return false ;
	} ) ;

	if( options.empty() ){

		auto m = engine.defaultDownLoadCmdOptions() ;

		if( !m.isEmpty() ){

			using mm = configure::downloadDefaultOptions::qOpts ;

			options.emplace_back( mm::obj( m.join( " " ),engineName ) ) ;
		}
	}

	QMenu m ;

	for( const auto& it : options ){

		const auto& e = it.opts() ;

		auto s = m.addAction( e ) ;

		s->setObjectName( e ) ;
		s->setCheckable( true ) ;
		s->setChecked( it.inUse() ) ;
	}

	connect( &m,&QMenu::triggered,[ &options,this ]( QAction * ac ){

		for( const auto& it : options ){

			if( it.opts() == ac->objectName() ){

				m_downloadEngineDefaultOptions.setAsDefault( it.toJson() ) ;
				m_downloadEngineDefaultOptions.save() ;

				break ;
			}
		}
	} ) ;

	m.exec( QCursor::pos() ) ;
}

QString configure::defaultDownloadOption()
{
	return "bestvideo[ext=mp4][vcodec^=av]+bestaudio[ext=m4a]/bestvideo[ext=mp4]+bestaudio[ext=m4a]/bestvideo+bestaudio/best[ext=mp4]/best" ;
}

void configure::setDownloadOptions( int row,tableWidget& table )
{
	m_downloadDefaultOptions.setDownloadOptions( row,table ) ;
}

QString configure::getEngineNameFromUrlManager( const QString& u )
{
	return m_downloadDefaultOptions.engineNameFromUrl( u ) ;
}

void configure::addAction( QMenu * m,const Context& ctx,const QString& name,const QString& configName )
{
	auto ac = m->addAction( name ) ;
	ac->setObjectName( configName ) ;

	const auto& engine = ctx.Engines().getEngineByName( name ) ;

	if( engine ){

		ac->setEnabled( !engine->bundledEngine() ) ;
	}else{
		ac->setEnabled( true ) ;
	}
}

QMenu * configure::addExtenion()
{
	auto m = new QMenu( &m_ctx.mainWidget() ) ;

	this->addAction( m,m_ctx,"yt-dlp","yt-dlp.json" ) ;
	this->addAction( m,m_ctx,"yt-dlp-nightly","yt-dlp-nightly.json" ) ;
	this->addAction( m,m_ctx,"yt-dlp-aria2c","yt-dlp-aria2c.json" ) ;
	this->addAction( m,m_ctx,"yt-dlp-ffmpeg","yt-dlp-ffmpeg.json" ) ;

	this->addAction( m,m_ctx,"gallery-dl","gallery-dl.json" ) ;
	this->addAction( m,m_ctx,"you-get","you-get.json" ) ;
	this->addAction( m,m_ctx,"getsauce","getsauce.json" ) ;

	this->addAction( m,m_ctx,"svtplay-dl","svtplay-dl.json" ) ;

	this->addAction( m,m_ctx,"aria2c","aria2c.json" ) ;
	this->addAction( m,m_ctx,"wget2","wget2.json" ) ;
	this->addAction( m,m_ctx,"wget","wget1.json" ) ;

	m->addSeparator() ;

	this->addAction( m,m_ctx,"custom","custom" ) ;

	class meaw
	{
	public:
		meaw( const Context& ctx,configure& p ) :
			m_ctx( ctx ),m_parent( p )
		{
		}
		void operator()( QAction * ac )
		{
			auto name = ac->objectName() ;

			if( name == "custom" ){

				this->downloadCustom() ;
			}else{
				this->downloadNamed( name ) ;
			}
		}
	private:
		void downloadNamed( const QString& name )
		{
			m_parent.downloadExtension( name ) ;
		}
		void downloadCustom()
		{
			auto mm = tr( "Select An Engine File" ) ;
			auto ee = utility::homePath() ;

			auto n = QFileDialog::getOpenFileName( &m_ctx.mainWidget(),mm,ee ) ;

			if( !n.isEmpty() ){

				auto d = engines::file( n,m_ctx.logger() ).readAll() ;

				if( d.isEmpty() ){

					return ;
				}

				const auto fileName = QFileInfo( n ).fileName() ;

				if( !fileName.isEmpty() ){

					m_parent.addEngine( d,fileName ) ;
				}
			}
		}
		const Context& m_ctx ;
		configure& m_parent ;
	} ;

	connect( m,&QMenu::triggered,meaw( m_ctx,*this ) ) ;

	return m ;
}

QMenu * configure::removeExtenion()
{
	auto m = new QMenu( &m_ctx.mainWidget() ) ;

	for( const auto& engine : m_ctx.Engines().getEngines() ){

		if( !engine.supportingEngine() ){

			auto ac = m->addAction( engine.name() ) ;

			ac->setObjectName( engine.name() ) ;

			if( engine.bundledEngine() || !engine.engineRemovable() ){

				ac->setEnabled( false ) ;
			}
		}
	}

	connect( m,&QMenu::triggered,[ & ]( QAction * ac ){

		auto id = utility::loggerID() ;

		m_ctx.Engines().removeEngine( ac->objectName(),id ) ;

		ac->setEnabled( false ) ;

		m_ctx.TabManager().setDefaultEngines() ;
	} ) ;

	return m ;
}

void configure::updateExtensionsRemoveList()
{
	auto oldMenu = m_ui.pbConfigureRemoveAPlugin->menu() ;

	m_ui.pbConfigureRemoveAPlugin->setMenu( this->removeExtenion() ) ;

	if( oldMenu ){

		oldMenu->deleteLater() ;
	}
}

void configure::addEngine( const QByteArray& d,const QString& n )
{
	auto id = utility::loggerID() ;

	auto name = m_ctx.Engines().addEngine( d,n,id ) ;

	if( name.isEmpty() ){

		return ;
	}

	m_ctx.TabManager().basicDownloader().setAsActive() ;

	const auto& engine = m_ctx.Engines().getEngineByName( name ) ;

	if( engine ){

		const auto& eng = engine.value() ;

		class woof : public networkAccess::report
		{
		public:
			woof( const Context& ctx,const engines::engine& engine ) :
				m_ctx( ctx ),m_engine( engine )
			{
			}
			void done() override
			{
				if( m_success && !m_engine.supportingEngine() ){

					utility::setDefaultEngine( m_ctx,m_engine.name() ) ;
				}
			}
			void failed() override
			{
				m_success = false ;
			}
		private:
			const Context& m_ctx ;
			const engines::engine& m_engine ;
			bool m_success = true ;
		} ;

		auto tt = util::types::type_identity< woof >() ;

		m_ctx.getVersionInfo().check( { eng,id },{ tt,m_ctx,eng },true ) ;
	}
}

void configure::saveOptions()
{
	m_downloadDefaultOptions.save() ;
	m_downloadEngineDefaultOptions.save() ;

	auto m = m_ui.cbConfigureShowMetaDataInBatchDownloader->isChecked() ;

	m_ctx.TabManager().batchDownloader().setShowMetaData( m ) ;

	m_settings.setShowMetaDataInBatchDownloader( m ) ;
	m_settings.setDownloadFolder( m_ui.lineEditConfigureDownloadPath->text() ) ;
	m_settings.setAutoSavePlaylistOnExit( m_ui.cbAutoSaveNotDownloadedMedia->isChecked() ) ;
	m_settings.setAutoHideDownloadWhenCompleted( m_ui.cbAutoHideDownloadCompleted->isChecked() ) ;
	m_settings.setAutoDownloadWhenAddedInBatchDownloader( m_ui.cbconfigureAutoDownload->isChecked() ) ;
	m_settings.setDesktopNotifyOnAllDownloadComplete( m_ui.cbConfigureNotifyWhenAllDownloadCompltes->isChecked() ) ;
	m_settings.setDesktopNotifyOnDownloadComplete( m_ui.cbConfigureNotifyWhenDownloadComplete->isChecked() ) ;
	m_settings.setDenoEnableAutoDownload( m_ui.cbDenoEnableAutoDownload->isChecked() ) ;
	m_settings.setUseSystemSupportingEngine( m_ui.cbConfigureUseSystemSupportingEngine->isChecked() ) ;
	m_settings.setUseSystemEngine( m_ui.cbConfigureUseSystemEngine->isChecked() ) ;
	auto s = m_ui.lineEditConfigureMaximuConcurrentDownloads->text() ;

	if( s.isEmpty() ){

		m_settings.setMaxConcurrentDownloads( 4 ) ;
	}else{
		bool ok ;

		auto m = s.toInt( &ok ) ;

		if( ok ){

			if( m <= 0 ){

				m_settings.setMaxConcurrentDownloads( 4 ) ;
			}else{
				m_settings.setMaxConcurrentDownloads( m ) ;
			}
		}
	}

	auto mm = m_ui.cbConfigureEngines->currentText() ;

	auto e = m_ui.lineEditConfigureTextEncoding->text() ;

	m_settings.setTextEncoding( e,mm ) ;

	auto b = m_ui.lineEditConfigureCookieBrowserName->text() ;

	if( m_ui.cbCookieSource->isChecked() ){

		m_settings.setCookieBrowserName( mm,b ) ;

		m_settings.setCookieTextFilePath( mm,"" ) ;
	}else{
		m_settings.setCookieTextFilePath( mm,b ) ;

		m_settings.setCookieBrowserName( mm,"" ) ;
	}

	settings::proxySettings::Type type = settings::proxySettings::Type::none ;

	if( m_ui.rbNoProxy->isChecked() ){

		type = settings::proxySettings::Type::none ;

	}else if( m_ui.rbUseSystemProxy->isChecked() ){

		type = settings::proxySettings::Type::system ;

	}else if( m_ui.rbGetFromEnv->isChecked() ){

		type = settings::proxySettings::Type::env ;

	}else if( m_ui.rbUseManualProxy->isChecked() ){

		type = settings::proxySettings::Type::manual ;
	}

	auto p = m_settings.getProxySettings() ;

	if( type == settings::proxySettings::Type::manual ){

		auto s = m_ui.lineEditCustormProxyAddress->text() ;

		m_ctx.TabManager().setProxy( p.setProxySettings( type,s ),type ) ;
	}else{
		m_ctx.TabManager().setProxy( p.setProxySettings( type ),type ) ;
	}

	this->savePresetOptions() ;
	m_ctx.TabManager().resetMenu() ;
}

void configure::setEngineOptions( const QString& e,engineOptions tab )
{
	const auto& s = m_engines.getEngineByName( e ) ;

	if( s ){

		auto _setUpUrl = [ & ](){

			const auto& engineName = s->name() ;

			m_tableUrlToDefaultEngine.clear() ;

			using mm = downloadDefaultOptions::opts ;

			auto& ss = m_downloadDefaultOptions ;

			ss.forEach( [ this,&engineName ]( const mm& e,QJsonObject obj ){

				if( engineName.isEmpty() || engineName == e.engine ){

					const auto& a = e.url ;
					const auto& b = e.downloadOptions ;

					m_tableUrlToDefaultEngine.add( std::move( obj ),a,b ) ;
				}

				return false ;
			} ) ;

			m_tableUrlToDefaultEngine.selectLast() ;
		} ;

		auto _setUpDownloadOptions = [ & ](){

			auto enable = !s->cookieArgument().isEmpty() ;

			this->setCookieSourceLabel( m_ui.cbCookieSource->isChecked() ) ;
			m_ui.lineEditConfigureCookieBrowserName->setEnabled( enable ) ;
			m_ui.cbCookieSource->setEnabled( enable ) ;
			m_ui.pbConfigureSetPathToCookieFile->setEnabled( enable && !m_ui.cbCookieSource->isChecked() ) ;
		} ;

		if( tab == engineOptions::url ){

			_setUpUrl() ;

		}else if( tab == engineOptions::options ){

			_setUpDownloadOptions() ;
		}else{
			_setUpUrl() ;
			_setUpDownloadOptions() ;
		}
	}
}

void configure::savePresetOptions()
{
	auto& table = m_tablePresetOptions.get() ;

	auto rowCount = table.rowCount() ;

	m_presetOptions.clear() ;

	for( int i = 0 ; i < rowCount ; i++ ){

		auto website = table.item( i,0 )->text() ;
		auto uiName  = table.item( i,1 )->text() ;
		auto options = table.item( i,2 )->text() ;

		const auto& e = m_tablePresetOptions.stuffAt( i ).value() ;

		if( e.isEmpty() ){

			m_presetOptions.add( uiName,options,website ) ;
		}else{
			m_presetOptions.add( e,options,website ) ;
		}
	}

	m_presetOptions.save() ;
}

void configure::showOptions()
{
	m_presetOptions.forEach( [ this ]( const configure::presetEntry& e ){

		m_tablePresetOptions.add( String{ e.uiName },e.website,e.uiNameTranslated,e.options ) ;
	} ) ;

	m_tablePresetOptions.selectLast() ;
}

void configure::resetMenu()
{
	const auto& languages = m_settings.localizationLanguages() ;

	const auto& language  = m_settings.localizationLanguage() ;

	auto& translator = m_ctx.Translator() ;

	m_ui.cbConfigureLanguage->clear() ;

	int index = 0 ;

	for( int i = 0 ; i < languages.size() ; i++ ){

		auto& e = languages[ i ] ;

		if( e == language ){

			index = i ;
		}

		m_ui.cbConfigureLanguage->addItem( translator.UIName( e ) ) ;
	}

	m_ui.cbConfigureLanguage->setCurrentIndex( index ) ;
}

void configure::exiting()
{
	m_exiting = true ;

	if( utility::platformisFlatPak() ){

		auto m = m_ctx.Engines().engineDirPaths().basePath() ;

		this->clearFlatpakTmpFiles( m ) ;
	}
}

void configure::enableAll()
{
	bool cookieSupported = true ;
	bool nonSupporting = true ;

	const auto& s = m_engines.getEngineByName( m_ui.cbConfigureEngines->currentText() ) ;

	if( s ){

		cookieSupported = !s->cookieArgument().isEmpty() ;
		nonSupporting   = !s->supportingEngine() ;

		m_ui.lineEditConfigureCookieBrowserName->setEnabled( cookieSupported ) ;
		m_ui.lineEditConfigureTextEncoding->setEnabled( s->supportsTextEnconding() ) ;
	}

	m_ui.rbUseManualProxy->setEnabled( true ) ;
	m_ui.rbNoProxy->setEnabled( true ) ;
	m_ui.rbUseSystemProxy->setEnabled( utility::platformIsWindows() ) ;
	m_ui.rbGetFromEnv->setEnabled( true ) ;
	m_ui.cbUseArchiveFile->setEnabled( true ) ;

	m_ui.lineEditCustormProxyAddress->setEnabled( m_ui.rbUseManualProxy->isChecked() ) ;
	m_ui.labelProxy->setEnabled( m_ui.rbUseManualProxy->isChecked() ) ;

	m_ui.cbConfigureUseSystemSupportingEngine->setEnabled( true ) ;
	m_ui.cbConfigureUseSystemEngine->setEnabled( true ) ;

	m_ui.pbOpenExtensionFolder->setEnabled( true ) ;
	m_ui.labelConfigureOptionsToAdd->setEnabled( nonSupporting ) ;
	m_ui.label_3->setEnabled( true ) ;
	m_ui.label_4->setEnabled( true ) ;
	m_ui.label_5->setEnabled( true ) ;
	m_ui.labelConfigureTextEncoding->setEnabled( true ) ;
	m_ui.pbOpenThemeFolder->setEnabled( true ) ;
	m_ui.pbOpenBinFolder->setEnabled( true ) ;
	m_ui.cbConfigureEnginesUrlManager->setEnabled( true ) ;
	m_ui.tableWidgetConfigureUrl->setEnabled( true ) ;
	m_ui.pbConfigureSetPathToCookieFile->setEnabled( cookieSupported && !m_ui.cbCookieSource->isChecked() ) ;
	m_ui.labelConfigureEngines_2->setEnabled( true ) ;
	m_ui.pbConfigureManageUrl->setEnabled( true ) ;
	m_ui.lineEditConfigureManageUrl->setEnabled( true ) ;
	m_ui.lineEditConfigureManageOptions->setEnabled( true ) ;
	m_ui.lineEditAddDefaultDownloadOption->setEnabled( nonSupporting ) ;
	m_ui.tableWidgetEnginesDefaultOptions->setEnabled( nonSupporting ) ;
	m_ui.pbAddDefaultDownloadOption->setEnabled( nonSupporting ) ;
	m_ui.tableWidgetConfigurePresetOptions->setEnabled( true ) ;
	m_ui.lineEditConfigurePresetOptions->setEnabled( true ) ;
	m_ui.lineEditConfigureUiName->setEnabled( true ) ;
	m_ui.labelConfugureUiName->setEnabled( true ) ;
	m_ui.labelConfigureOptionsPresetOptiions->setEnabled( true ) ;
	m_ui.pbConfigureAddToPresetList->setEnabled( true ) ;
	m_ui.pbConfigureEngineDefaultOptions->setEnabled( nonSupporting ) ;
	m_ui.cbConfigureEngines->setEnabled( true ) ;
	m_ui.labelConfigureEngines->setEnabled( true ) ;
	m_ui.pbConfigureSave->setEnabled( true ) ;
	m_ui.lineEditConfigureMaximuConcurrentDownloads->setEnabled( true ) ;
	m_ui.comboBoxConfigureDarkTheme->setEnabled( true ) ;
	m_ui.pbConfigureUpdateExtensions->setEnabled( true ) ;
	m_ui.labelConfigureTheme->setEnabled( true ) ;
	m_ui.cbAutoSaveNotDownloadedMedia->setEnabled( true ) ;
	m_ui.cbConfigureLanguage->setEnabled( true ) ;
	m_ui.labelConfigureLanguage->setEnabled( true ) ;
	m_ui.lineEditConfigureDownloadPath->setEnabled( true ) ;
	m_ui.lineEditConfigureDownloadPath->setEnabled( true ) ;
	m_ui.pbConfigureDownloadPath->setEnabled( true ) ;
	m_ui.pbConfigureSetPresetDefaults->setEnabled( true ) ;
	m_ui.labelConfigureDownloadPath->setEnabled( true ) ;
	m_ui.pbConfigureQuit->setEnabled( true ) ;
	m_ui.pbConfigureAddAPlugin->setEnabled( true ) ;
	m_ui.pbConfigureRemoveAPlugin->setEnabled( true ) ;
	m_ui.cbConfigureShowMetaDataInBatchDownloader->setEnabled( true ) ;
	m_ui.labelMaximumConcurrentDownloads->setEnabled( true ) ;
	m_ui.cbShowTrayIcon->setEnabled( true ) ;
	m_ui.lineEditConfigureWebsite->setEnabled( true ) ;
	m_ui.labelConfugureWebSite->setEnabled( true ) ;
	m_ui.cbAutoHideDownloadCompleted->setEnabled( true ) ;
	m_ui.labelActionsAtStartup->setEnabled( true ) ;
	m_ui.comboBoxActionsWhenStarting->setEnabled( true ) ;
	m_ui.cbCookieSource->setEnabled( cookieSupported ) ;
	m_ui.labelPathToCookieFile->setEnabled( true ) ;
	m_ui.cbconfigureAutoDownload->setEnabled( true ) ;
	m_ui.cbConfigureNotifyWhenAllDownloadCompltes->setEnabled( true ) ;
	m_ui.cbConfigureNotifyWhenDownloadComplete->setEnabled( true ) ;
	m_ui.labelUIScale->setEnabled( true ) ;
	m_ui.labelUIScaleCurrentValue->setEnabled( true ) ;

	if( !m_scaleButtonPressed ){

		m_ui.pbConfigureScaleDown->setEnabled( true ) ;
		m_ui.pbConfigureScaleUp->setEnabled( true ) ;
		m_ui.pbConfigureScaleReset->setEnabled( true ) ;
	}
}

void configure::textAlignmentChanged( Qt::LayoutDirection z )
{
	auto a = m_ui.labelProxy ;
	auto b = m_ui.label_3 ;
	auto c = m_ui.label_4 ;
	auto d = m_ui.label_5 ;
	auto e = m_ui.labelConfigureOptionsToAdd ;
	auto f = m_ui.labelConfigureTextEncoding ;
	auto g = m_ui.labelConfigureEngines_2 ;
	auto h = m_ui.labelConfugureUiName ;
	auto i = m_ui.labelConfigureOptionsPresetOptiions ;
	auto j = m_ui.labelConfigureTheme ;
	auto k = m_ui.labelMaximumConcurrentDownloads ;
	auto l = m_ui.labelConfigureLanguage ;
	auto m = m_ui.labelConfigureDownloadPath ;
	auto n = m_ui.labelConfugureWebSite ;
	auto o = m_ui.labelActionsAtStartup ;

	utility::alignText( z,a,b,c,d,e,f,g,h,i,j,k,l,m,n,o ) ;

	b->setAlignment( Qt::AlignmentFlag::AlignCenter ) ;
}

void configure::disableAll()
{
	m_ui.pbOpenExtensionFolder->setEnabled( false ) ;
	m_ui.cbConfigureUseSystemSupportingEngine->setEnabled( false ) ;
	m_ui.cbConfigureUseSystemEngine->setEnabled( false ) ;
	m_ui.rbUseManualProxy->setEnabled( false ) ;
	m_ui.rbNoProxy->setEnabled( false ) ;
	m_ui.cbUseArchiveFile->setEnabled( false ) ;
	m_ui.rbUseSystemProxy->setEnabled( false ) ;
	m_ui.rbGetFromEnv->setEnabled( false ) ;
	m_ui.lineEditCustormProxyAddress->setEnabled( false ) ;
	m_ui.labelProxy->setEnabled( false ) ;
	m_ui.label_3->setEnabled( false ) ;
	m_ui.label_4->setEnabled( false ) ;
	m_ui.label_5->setEnabled( false ) ;
	m_ui.labelConfigureOptionsToAdd->setEnabled( false ) ;
	m_ui.lineEditConfigureTextEncoding->setEnabled( false ) ;
	m_ui.labelConfigureTextEncoding->setEnabled( false ) ;
	m_ui.pbOpenThemeFolder->setEnabled( false ) ;
	m_ui.labelConfigureEngines_2->setEnabled( false ) ;
	m_ui.cbConfigureEnginesUrlManager->setEnabled( false ) ;
	m_ui.lineEditConfigureManageUrl->setEnabled( false ) ;
	m_ui.tableWidgetConfigureUrl->setEnabled( false ) ;
	m_ui.pbConfigureManageUrl->setEnabled( false ) ;
	m_ui.pbOpenBinFolder->setEnabled( false ) ;
	m_ui.pbConfigureSetPathToCookieFile->setEnabled( false ) ;
	m_ui.cbCookieSource->setEnabled( false ) ;
	m_ui.lineEditAddDefaultDownloadOption->setEnabled( false ) ;
	m_ui.tableWidgetEnginesDefaultOptions->setEnabled( false ) ;
	m_ui.cbShowTrayIcon->setEnabled( false ) ;
	m_ui.pbAddDefaultDownloadOption->setEnabled( false ) ;
	m_ui.lineEditConfigureManageOptions->setEnabled( false ) ;
	m_ui.tableWidgetConfigurePresetOptions->setEnabled( false ) ;
	m_ui.lineEditConfigurePresetOptions->setEnabled( false ) ;
	m_ui.lineEditConfigureUiName->setEnabled( false ) ;
	m_ui.labelConfugureUiName->setEnabled( false ) ;
	m_ui.labelConfigureOptionsPresetOptiions->setEnabled( false ) ;
	m_ui.pbConfigureAddToPresetList->setEnabled( false ) ;
	m_ui.tableWidgetConfigurePresetOptions->setEnabled( false ) ;
	m_ui.labelPathToCookieFile->setEnabled( false ) ;
	m_ui.lineEditConfigureCookieBrowserName->setEnabled( false ) ;
	m_ui.pbConfigureEngineDefaultOptions->setEnabled( false ) ;
	m_ui.cbAutoSaveNotDownloadedMedia->setEnabled( false ) ;
	m_ui.cbConfigureEngines->setEnabled( false ) ;
	m_ui.labelConfigureEngines->setEnabled( false ) ;
	m_ui.pbConfigureSave->setEnabled( false ) ;
	m_ui.comboBoxConfigureDarkTheme->setEnabled( false ) ;
	m_ui.pbConfigureUpdateExtensions->setEnabled( false ) ;
	m_ui.labelConfigureTheme->setEnabled( false ) ;
	m_ui.lineEditConfigureMaximuConcurrentDownloads->setEnabled( false ) ;
	m_ui.labelMaximumConcurrentDownloads->setEnabled( false ) ;
	m_ui.pbConfigureAddAPlugin->setEnabled( false ) ;
	m_ui.pbConfigureRemoveAPlugin->setEnabled( false ) ;
	m_ui.cbConfigureLanguage->setEnabled( false ) ;
	m_ui.labelConfigureLanguage->setEnabled( false ) ;
	m_ui.pbConfigureQuit->setEnabled( false ) ;
	m_ui.lineEditConfigureDownloadPath->setEnabled( false ) ;
	m_ui.lineEditConfigureDownloadPath->setEnabled( false ) ;
	m_ui.pbConfigureDownloadPath->setEnabled( false ) ;
	m_ui.pbConfigureSetPresetDefaults->setEnabled( false ) ;
	m_ui.labelConfigureDownloadPath->setEnabled( false ) ;
	m_ui.cbConfigureShowMetaDataInBatchDownloader->setEnabled( false ) ;
	m_ui.lineEditConfigureWebsite->setEnabled( false ) ;
	m_ui.labelConfugureWebSite->setEnabled( false ) ;
	m_ui.cbAutoHideDownloadCompleted->setEnabled( false ) ;
	m_ui.labelActionsAtStartup->setEnabled( false ) ;
	m_ui.comboBoxActionsWhenStarting->setEnabled( false ) ;
	m_ui.cbconfigureAutoDownload->setEnabled( false ) ;
	m_ui.cbConfigureNotifyWhenAllDownloadCompltes->setEnabled( false ) ;
	m_ui.cbConfigureNotifyWhenDownloadComplete->setEnabled( false ) ;
	m_ui.labelUIScale->setEnabled( false ) ;
	m_ui.labelUIScaleCurrentValue->setEnabled( false ) ;

	if( !m_scaleButtonPressed ){

		m_ui.pbConfigureScaleDown->setEnabled( false ) ;
		m_ui.pbConfigureScaleUp->setEnabled( false ) ;
		m_ui.pbConfigureScaleReset->setEnabled( false ) ;
	}
}

configure::presetOptions::presetOptions( const Context& ctx,settings& ) :
	m_path( ctx.Engines().engineDirPaths().dataPath( "presetOptions.json" ) )
{
	QByteArray data ;

	if( QFile::exists( m_path ) ){

		QFile f( m_path ) ;

		if( f.open( QIODevice::ReadOnly ) ){

			data = f.readAll() ;
		}
	}else{
		data = this->defaultData() ;
	}

	std::array< const char *,8 > resolutions{ "144","240","360","480","720","1080","1440","2160" } ;

	QByteArray a = "bestvideo[height=" ;
	QByteArray b = "bestvideo[format_note*=" ;

	for( const auto& it : resolutions ){

		auto x = a + it + "]" ;
		auto y = b + it + "p]" ;

		data.replace( x,y ) ;
	}

	auto aa = "bestvideo[ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[ext=mp4]+bestaudio[ext=m4a]/bestvideo+bestaudio/best[ext=mp4]/best" ;
	auto bb = "bestvideo[ext=mp4][vcodec^=av]+bestaudio[ext=m4a]/bestvideo[ext=mp4]+bestaudio[ext=m4a]/bestvideo+bestaudio/best[ext=mp4]/best" ;

	data.replace( aa,bb ) ;

	auto json = utility::jsonDoc( data ) ;

	if( json.valid() ){

		auto arr = json.toArray() ;

		if( arr.size() ){

			auto value = arr[ 0 ].toObject().value( "options" ) ;

			if( value.isUndefined() ){

				m_array = utility::formatConfigDataFromSaving( arr,"website","uiName","options" ) ;
			}else{
				m_array = std::move( arr ) ;
			}
		}
	}
}

void configure::presetOptions::save()
{
	QSaveFile f( m_path ) ;

	if( f.open( QIODevice::WriteOnly ) ){

		auto m = utility::formatConfigDataForSaving( m_array,"website" ) ;
		auto data = QJsonDocument( m ).toJson( QJsonDocument::Indented ) ;

		if( f.write( data ) == data.size() ){

			f.commit() ;
		}
	}
}

void configure::presetOptions::clear()
{
	auto s = m_array.size() ;

	for( int i = 0 ; i < s ; i++ ){

		m_array.removeAt( 0 ) ;
	}
}

void configure::presetOptions::setDefaults()
{
	this->clear() ;

	auto json = utility::jsonDoc( this->defaultData() ) ;

	if( json.valid() ){

		m_array = json.toArray() ;
	}
}

QString configure::presetOptions::optionsTranslated( const QString& e )
{
	for( const auto s : util::asConst( m_array ) ) {

		auto obj = s.toObject() ;

		if( obj.value( "options" ).toString() == e ){

			auto mm = obj.value( "uiName" ).toString() ;

			return configure::presetEntry( mm,"","" ).uiNameTranslated ;
		}
	}

	return e ;
}

void configure::presetOptions::add( const QString& uiName,const QString& options,const QString& website )
{
	QJsonObject o ;

	o.insert( "uiName",uiName ) ;
	o.insert( "options",options ) ;
	o.insert( "website",website ) ;

	m_array.append( o ) ;
}

QString configure::optionsTranslated( const QString& e )
{
	return m_presetOptions.optionsTranslated( e ) ;
}

QByteArray configure::presetOptions::defaultData()
{
	return R"R([
    {
	"options": "-f bestvideo[height=144][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=144]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 144p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=240][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=240]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 240p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=360][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=360]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 360p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=480][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=480]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 480p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=720][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=720]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 720p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=1080][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=1080]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 1080p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=1440][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=1440]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 1440p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[height=2160][ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[height=2160]+bestaudio",
	"uiName": "Best Audio With Video Resolution Of 2160p",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[ext=mp4]+bestaudio[ext=m4a]/bestvideo+bestaudio/best[ext=mp4]/best",
	"uiName": "Best Available Audio Video",
	"website": "Youtube"
    },
    {
	"options": "-f bestaudio --extract-audio --audio-quality 0 --audio-format mp3 --embed-thumbnail",
	"uiName": "Best Available Audio Only(MP3)",
	"website": "Youtube"
    },
    {
	"options": "-f bestaudio --format-sort acodec:m4a",
	"uiName": "Best Available Audio Only",
	"website": "Youtube"
    },
    {
	"options": "-f bestaudio --extract-audio --audio-quality 0 --embed-thumbnail",
	"uiName": "Best Available Audio Only+Thumbnail",
	"website": "Youtube"
    },
    {
	"options": "-f bestvideo[ext=mp4][vcodec^=avc]+bestaudio[ext=m4a]/bestvideo[ext=mp4]+bestaudio[ext=m4a]/bestvideo+bestaudio/best[ext=mp4]/best",
	"uiName": "Best Available Audio Video",
	"website": "Other Websites"
    },
    {
	"options": "-f bestaudio/worst --embed-thumbnail --extract-audio --audio-quality 0 --audio-format mp3",
	"uiName": "Extract Audio As MP3",
	"website": "Other Websites"
    },
    {
	"options": "-f bestaudio/worst --extract-audio --audio-quality 0 --embed-thumbnail",
	"uiName": "Extract Audio",
	"website": "Other Websites"
    }
])R";
}

configure::presetEntry::presetEntry( const QString& ui,const QString& op,const QString& wb ) :
	uiName( ui ),options( op ),website( wb ),websiteTranslated( wb )
{
	if( uiName == "Extract Audio" ){

		uiNameTranslated = QObject::tr( "Extract Audio" ) ;

	}else if( uiName == "Extract Audio As MP3" ){

		uiNameTranslated = QObject::tr( "Extract Audio As MP3" ) ;

	}else if( uiName == "Best Available Audio Only" ){

		uiNameTranslated = QObject::tr( "Best Available Audio Only" ) ;

	}else if( uiName == "Best Available Audio Only(MP3)" ){

		uiNameTranslated = QObject::tr( "Best Available Audio Only(MP3)" ) ;

	}else if( uiName == "Best Available Audio Video" ){

		uiNameTranslated = QObject::tr( "Best Available Audio Video" ) ;

	}else if( uiName.startsWith( "Best Audio With Video Resolution Of" ) ){

		auto m = QObject::tr( "Best Audio With Video Resolution Of %1" ) ;

		uiNameTranslated = m.arg( uiName.mid( uiName.lastIndexOf( ' ' ) + 1 ) ) ;

	}else if( uiName == "Best Available Audio Only+Thumbnail" ){

		uiNameTranslated = QObject::tr( "Best Available Audio Only+Thumbnail" ) ;
	}else{
		uiNameTranslated = uiName ;
	}

	if( website == "Other Websites" ){

		websiteTranslated = QObject::tr( "Other Websites" ) ;

	}else if( website == "Youtube" ){

		websiteTranslated = QObject::tr( "Youtube" ) ;
	}
}

configure::downloadDefaultOptions::downloadDefaultOptions( const Context& ctx,bool s,const QString& name ) :
	m_path( ctx.Engines().engineDirPaths().dataPath( name ) ),
	m_downloadDefaultOptions( s )
{
	if( QFile::exists( m_path ) ){

		QFile f( m_path ) ;

		if( f.open( QIODevice::ReadOnly ) ){

			auto json = utility::jsonDoc( f.readAll() ) ;

			if( json.valid() ){

				auto array = json.toArray() ;

				if( array.size() ){

					auto type = m_downloadDefaultOptions ? "url" : "options" ;

					auto value = array[ 0 ].toObject().value( type ) ;

					if( value.isUndefined() ){

						this->readNewFormat( array ) ;
					}else{
						m_array = std::move( array ) ;
					}
				}
			}
		}
	}
}

void configure::downloadDefaultOptions::readNewFormat( const QJsonArray& array )
{
	if( m_downloadDefaultOptions ){

		m_array = utility::formatConfigDataFromSaving( array,"engine","downloadOption","url" ) ;
	}else{
		m_array = utility::formatConfigDataFromSaving( array,"engine","default","options" ) ;
	}
}

void configure::downloadDefaultOptions::save()
{
	QSaveFile f( m_path ) ;

	if( f.open( QIODevice::WriteOnly ) ){

		auto m = utility::formatConfigDataForSaving( m_array,"engine" ) ;
		auto data = QJsonDocument( m ).toJson( QJsonDocument::Indented ) ;

		if( f.write( data ) == data.size() ){

			f.commit() ;
		}
	}
}

void configure::setVisibilityEditConfigFeature( bool e )
{
	m_ui.pbConfigureSaveEditOption->setVisible( e ) ;
	m_ui.textEditConfigureEditOption->setVisible( e ) ;
	m_ui.labelEditConfigOptions->setVisible( e ) ;
	m_ui.pbConfigureSaveEditOptionCancel->setVisible( e ) ;
}

bool configure::downloadDefaultOptions::isEmpty( const QString& m )
{
	for( const auto it : util::asConst( m_array ) ){

		auto s = it.toObject().value( "engine" ).toString() ;

		if( s == m ){

			return false ;
		}
	}

	return true ;
}

void configure::downloadDefaultOptions::replace( const QString& engineName,
						 const QString& oldOptions,
						 const QString& newOptions )
{
	for( int i = 0 ; i < m_array.size() ; i++ ){

		qOpts obj( m_array,i ) ;

		if( obj.engineName() == engineName && obj.opts() == oldOptions ){

			m_array[ i ] = obj.replaceOptions( newOptions ) ;
		}
	}
}

QJsonObject configure::downloadDefaultOptions::addOpt( const QString& engineName,const QString& options )
{
	for( int i = 0 ; i < m_array.size() ; i++ ){

		qOpts obj( m_array,i ) ;

		if( obj.engineName() == engineName ){

			m_array[ i ] = obj.setAsDefault( "no" ) ;
		}
	}

	auto obj = qOpts::obj( options,engineName ).toJson() ;

	m_array.append( obj ) ;

	return obj ;
}

QJsonObject configure::downloadDefaultOptions::add( const QString& url,
						    const QString& opts,
						    const QString& engineName )
{
	return this->add( { opts,engineName,url } ) ;
}

QJsonObject configure::downloadDefaultOptions::add( const configure::downloadDefaultOptions::opts& e )
{
	QJsonObject obj ;

	obj.insert( "downloadOption",e.downloadOptions ) ;
	obj.insert( "engine",e.engine ) ;
	obj.insert( "url",e.url ) ;

	m_array.append( obj ) ;

	return obj ;
}

void configure::downloadDefaultOptions::remove( const QJsonObject& e )
{
	for( int i = 0 ; i < m_array.size() ; i++ ){

		if( m_array[ i ].toObject() == e ){

			m_array.removeAt( i ) ;
			break ;
		}
	}

	qOpts xbj = e ;

	for( int i = 0 ; i < m_array.size() ; i++ ){

		qOpts obj( m_array,i ) ;

		if( xbj.engineName() == obj.engineName() ){

			if( obj.inUse() ){

				return ;
			}
		}
	}

	for( int i = 0 ; i < m_array.size() ; i++ ){

		qOpts obj( m_array,i ) ;

		if( xbj.engineName() == obj.engineName() ){

			m_array[ i ] = qOpts( m_array,i ).setAsDefault( "yes" ) ;

			break ;
		}
	}
}

void configure::downloadDefaultOptions::removeDownloadDefaultOptions( const QJsonObject& e )
{
	for( int i = 0 ; i < m_array.size() ; i++ ){

		if( m_array[ i ].toObject() == e ){

			m_array.removeAt( i ) ;
			break ;
		}
	}
}

void configure::downloadDefaultOptions::removeAll( const QString& e )
{
	while( [ this,&e ](){

		for( int i = 0 ; i < m_array.size() ; i++ ){

			qOpts s( m_array,i ) ;

			if( s.engineName() == e ){

				m_array.removeAt( i ) ;
				return true ;
			}
		}

		return false ;
	}() ){}
}

void configure::downloadDefaultOptions::setAsDefault( const QJsonObject& ee )
{
	configure::downloadDefaultOptions::qOpts e = ee ;

	const auto& engineName = e.engineName() ;
	const auto& options    = e.opts() ;

	for( int i = 0 ; i < m_array.size() ; i++ ){

		configure::downloadDefaultOptions::qOpts obj( m_array,i ) ;

		if( obj.engineName() == engineName ){

			m_array[ i ] = obj.setAsDefault( "no" ) ;
		}
	}

	for( int i = 0 ; i < m_array.size() ; i++ ){

		configure::downloadDefaultOptions::qOpts obj( m_array,i ) ;

		if( obj.engineName() == engineName && obj.opts() == options ){

			m_array[ i ] = obj.setAsDefault( "yes" ) ;

			break ;
		}
	}
}

configure::downloadDefaultOptions::urlType::urlType( const QString& u )
{
	if( u.startsWith( "*" ) && !u.endsWith( "*" ) ){

		m_type = type::endsWith ;

		m_url = u.mid( 1 ) ;

	}else if( !u.startsWith( "*" ) && u.endsWith( "*" ) ){

		m_type = type::startsWith ;

		m_url = u.mid( 0,u.size() - 1 ) ;

	}else if( u.startsWith( "*" ) && u.endsWith( "*" ) ){

		m_type = type::contain ;

		m_url = u.mid( 1 ) ;

		m_url = m_url.mid( 0,m_url.size() - 1 ) ;
	}else{
		m_type = type::contain ;

		m_url = u ;
	}
}
