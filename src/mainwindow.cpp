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

#include "mainwindow.h"
#include "utility.h"
#include "tabmanager.h"

#include "context.hpp"
#include "settings.h"
#include "translator.h"

#include <csignal>

#ifdef Q_OS_WIN
#include <atomic>
#else
#include <QSocketNotifier>
#include <fcntl.h>
#include <unistd.h>
#endif

MainWindow::MainWindow( QApplication& app,
			settings& s,
			translator& t,
			const engines::enginePaths& paths,
			const utility::cliArguments& args ) :
	m_trayIcon( s.getIcon( "media-downloader" ) ),
	m_appName( "Media Downloader" ),
	m_ui( this ),
	m_logger( m_ui.plainTextEditLogger(),this,s ),
	m_engines( m_logger,paths,s,utility::loggerID() ),
	m_printOutPut( args ),
	m_settings( s ),
	m_showTrayIcon( s.showTrayIcon() ),
	m_tabManager( s,t,m_engines,m_logger,m_ui.get(),*this,*this,m_appName,m_printOutPut )
{
	Q_UNUSED( app )

	m_logger.setContext( m_tabManager.ctx() ) ;

	MainWindow::setUpSignals( this ) ;

	this->setTitle( m_appName ) ;

	qRegisterMetaType< utility::networkReply >() ;
	qRegisterMetaType< reportFinished >() ;

	m_settings.setMainWindowDimensions( this->window() ) ;

	this->window()->setWindowIcon( m_trayIcon.icon() ) ;

	auto debugAction = new QAction( this ) ;

	debugAction->setShortcut( QKeySequence( Qt::CTRL | Qt::SHIFT | Qt::Key_D ) ) ;

	connect( debugAction,&QAction::triggered,[](){

		utility::cliArguments::setDebug( true ) ;
	} ) ;

	this->addAction( debugAction ) ;

	auto m = new QMenu( this ) ;

	auto ac = t.addAction( m,{ tr( "Quit" ),"Quit","Quit" },true ) ;

	connect( ac,&QAction::triggered,[ this ](){

		this->quitApp() ;
	} ) ;

	m_trayIcon.setContextMenu( m ) ;

	auto qe = Qt::QueuedConnection ;

	connect( this,&MainWindow::processEventSignal,this,&MainWindow::processEventSlot,qe ) ;

	connect( &m_trayIcon,&QSystemTrayIcon::activated,[ this ]( QSystemTrayIcon::ActivationReason e ){

		if( e != QSystemTrayIcon::Trigger ){

			// The context menu must not toggle the window and
			// a double click has already been reported as a single one
			return ;
		}

		if( this->isVisible() ){

			if( m_showTrayIcon ){

				this->hide() ;
			}
		}else{
			this->show() ;
		}
	} ) ;

	m_hideTrayIcon.setSingleShot( true ) ;

	connect( &m_hideTrayIcon,&QTimer::timeout,this,[ this ](){

		m_trayIcon.setVisible( m_showTrayIcon ) ;
	} ) ;

	if( m_showTrayIcon ){

		if( QSystemTrayIcon::isSystemTrayAvailable() ){

			m_trayIcon.show() ;
		}else{
			util::Timer( 1000,this->showTrayCounter() ) ;
		}
	}

	paths.confirmPaths( m_logger ) ;
}

void MainWindow::showTrayIcon( bool e )
{
	m_showTrayIcon = e ;

	if( e ){

		m_trayIcon.show() ;
	}else{
		m_trayIcon.hide() ;
	}
}

void MainWindow::keyPressEvent( QKeyEvent * e )
{
	auto key = static_cast< Qt::Key >( e->key() ) ;

	if( e->modifiers() & Qt::CTRL ){

		if( key == Qt::Key_D ){

			m_tabManager.keyPressed( utility::mainWindowKeyCombo::CTRL_D ) ;

		}else if( key == Qt::Key_A ){

			m_tabManager.keyPressed( utility::mainWindowKeyCombo::CTRL_A ) ;
		}
	}else{
		if( key == Qt::Key_Enter || key == Qt::Key_Return ){

			m_tabManager.keyPressed( utility::mainWindowKeyCombo::ENTER ) ;
		}
	}

	QWidget::keyPressEvent( e ) ;
}

void MainWindow::retranslateUi()
{
	m_ui.retranslateUi( this ) ;
}

void MainWindow::setTitle( const QString& m )
{
	if( m.isEmpty() ){

		this->resetTitle() ;
	}else{
		this->window()->setWindowTitle( m ) ;
	}
}

void MainWindow::resetTitle()
{
	this->setTitle( m_appName ) ;
}

void MainWindow::Show()
{
	this->show() ;
}

void MainWindow::processEvent( const QByteArray& m )
{
	emit this->processEventSignal( m ) ;
}

void MainWindow::processEventSlot( const QByteArray& e )
{
	m_tabManager.gotEvent( e ) ;
}

void MainWindow::quitApp()
{
	m_settings.setTabNumber( m_ui.currentIndex() ) ;

	m_tabManager.exiting() ;

	if( m_dataNotSaved ){

		m_dataNotSaved = false ;
		this->saveData() ;
	}

	QCoreApplication::quit() ;
}

void MainWindow::saveData()
{
	m_tabManager.batchDownloader().saveData() ;
	m_tabManager.playlistDownloader().saveData() ;
}

void MainWindow::notifyOnDownloadComplete( const QString& e )
{
	this->showNotification( "Download Complete",e ) ;
}

void MainWindow::notifyOnAllDownloadComplete( const QString& e )
{
	this->showNotification( "All Downloads Complete",e ) ;
}

void MainWindow::showNotification( const QString& title,const QString& e )
{
	auto m = QSystemTrayIcon::Information ;
	auto s = m_settings.desktopNotificationTimeOut() ;

	if( !m_trayIcon.isVisible() ){

		// A hidden tray icon ignores showMessage()
		m_trayIcon.show() ;
	}

	if( !m_showTrayIcon ){

		m_hideTrayIcon.start( s + 1000 ) ;
	}

	m_trayIcon.showMessage( title,e,m,s ) ;
}

MainWindow::~MainWindow()
{
	MainWindow::tearDownSignals() ;
	m_settings.saveMainWindowDimensions( this->window()->geometry() ) ;
}

#ifdef Q_OS_WIN

static std::atomic_flag s_signalLock = ATOMIC_FLAG_INIT ;
static MainWindow * s_mainWindow = nullptr ;

void MainWindow::setUpSignals( MainWindow * m )
{
	while( s_signalLock.test_and_set( std::memory_order_acquire ) ){
	}
	s_mainWindow = m ;
	s_signalLock.clear( std::memory_order_release ) ;

	MainWindow::setUpSignal( SIGTERM,SIGINT ) ;
}

void MainWindow::tearDownSignals()
{
	std::signal( SIGTERM,SIG_DFL ) ;
	std::signal( SIGINT,SIG_DFL ) ;

	while( s_signalLock.test_and_set( std::memory_order_acquire ) ){
	}
	s_mainWindow = nullptr ;
	s_signalLock.clear( std::memory_order_release ) ;
}

void MainWindow::signalHandler( int )
{
	while( s_signalLock.test_and_set( std::memory_order_acquire ) ){
	}
	if( s_mainWindow && QCoreApplication::instance() ){

		QMetaObject::invokeMethod( s_mainWindow,"quitApp",Qt::QueuedConnection ) ;
	}
	s_signalLock.clear( std::memory_order_release ) ;
}

void MainWindow::handleSignal()
{
	this->quitApp() ;
}

#else

static std::atomic< int > s_sigPipe[ 2 ] = { { -1 },{ -1 } } ;

void MainWindow::setUpSignals( MainWindow * m )
{
	int fds[ 2 ] = { -1,-1 } ;

	if( ::pipe( fds ) == 0 ){

		for( int fd : fds ){

			int flags = ::fcntl( fd,F_GETFL ) ;
			if( flags != -1 ){

				::fcntl( fd,F_SETFL,flags | O_NONBLOCK ) ;
			}
			int fdFlags = ::fcntl( fd,F_GETFD ) ;
			if( fdFlags != -1 ){

				::fcntl( fd,F_SETFD,fdFlags | FD_CLOEXEC ) ;
			}
		}

		s_sigPipe[ 0 ].store( fds[ 0 ],std::memory_order_release ) ;
		s_sigPipe[ 1 ].store( fds[ 1 ],std::memory_order_release ) ;

		auto * sn = new QSocketNotifier( fds[ 0 ],QSocketNotifier::Read,m ) ;

		#if QT_VERSION >= QT_VERSION_CHECK( 6,0,0 )
			QObject::connect( sn,&QSocketNotifier::activated,m,&MainWindow::handleSignal ) ;
		#else
			QObject::connect( sn,SIGNAL( activated( int ) ),m,SLOT( handleSignal() ) ) ;
		#endif

		MainWindow::setUpSignal( SIGTERM,SIGINT ) ;
	}
}

void MainWindow::tearDownSignals()
{
	std::signal( SIGTERM,SIG_DFL ) ;
	std::signal( SIGINT,SIG_DFL ) ;

	for( auto& fdAtom : s_sigPipe ){

		const int fd = fdAtom.exchange( -1,std::memory_order_acq_rel ) ;

		if( fd != -1 ){

			::close( fd ) ;
		}
	}
}

void MainWindow::signalHandler( int )
{
	const int fd = s_sigPipe[ 1 ].load( std::memory_order_acquire ) ;

	if( fd != -1 ){

		char b = 1 ;
		if( ::write( fd,&b,1 ) < 0 ){
		}
	}
}

void MainWindow::handleSignal()
{
	if( auto * sn = qobject_cast< QSocketNotifier * >( this->sender() ) ){

		sn->setEnabled( false ) ;
	}

	const int fd = s_sigPipe[ 0 ].load( std::memory_order_acquire ) ;

	if( fd != -1 ){

		char buf[ 16 ] ;
		while( ::read( fd,buf,sizeof( buf ) ) > 0 ){
		}
	}

	this->quitApp() ;
}

#endif

void MainWindow::setUpSignal( int sig )
{
	std::signal( sig,MainWindow::signalHandler ) ;
}

void MainWindow::closeEvent( QCloseEvent * e )
{
	if( m_showTrayIcon ){

		// An accepted event closes the last window and that quits the application
		e->ignore() ;

		this->hide() ;
	}else{
		this->quitApp() ;
	}
}
