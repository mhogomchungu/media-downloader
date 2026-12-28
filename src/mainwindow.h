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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QMenu>

#include "tabmanager.h"
#include "engines.h"
#include "logger.h"
#include "logwindow.h"

#include <QApplication>

namespace Ui
{
	class MainWindow ;
}

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow( QApplication&,settings&,translator&,const engines::enginePaths&,const utility::cliArguments& ) ;
	void retranslateUi() ;
	void setTitle( const QString& m ) ;
	void resetTitle() ;
	void Show() ;
	void processEvent( const QByteArray& e ) ;
	Q_INVOKABLE void quitApp() ;
	void saveData() ;
	void notifyOnDownloadComplete( const QString& = {} ) ;
	void notifyOnAllDownloadComplete( const QString& ) ;
	void showTrayIcon( bool ) ;
	void keyPressEvent( QKeyEvent * ) override ;
	~MainWindow() override ;
private:
	void showNotification( const QString&,const QString& ) ;
	signals:
	void processEventSignal( const QByteArray& ) ;
private:
	auto showTrayCounter()
	{
		class meaw
		{
		public:
			meaw( MainWindow * parent ) : m_parent( parent )
			{
			}
			bool operator()( int counter )
			{
				if( !m_parent || !m_parent->m_showTrayIcon ){

					return true ;
				}

				if( QSystemTrayIcon::isSystemTrayAvailable() ){

					m_parent->m_trayIcon.show() ;

					return true ;
				}else{
					if( counter == 5 ){
						/*
						 * We have waited for system tray to become
						 * available and we can wait no longer, display
						 * it and hope for the best.
						 */
						m_parent->m_trayIcon.show() ;

						return true ;
					}else{
						return false ;
					}
				}
			}
		private:
			QPointer< MainWindow > m_parent ;
		} ;

		return meaw( this ) ;
	}
	void processEventSlot( const QByteArray& ) ;

	static void signalHandler( int ) ;
	static void setUpSignal( int ) ;
	template< typename Int,typename ... INTS >
	static void setUpSignal( Int sig,INTS ... sigs )
	{
		MainWindow::setUpSignal( sig ) ;
		MainWindow::setUpSignal( sigs ... ) ;
	}
	static void setUpSignals( MainWindow * ) ;
	static void tearDownSignals() ;

	class setUpMainWindow
	{
	public:
		setUpMainWindow( QMainWindow * mw )
		{
			m_ui.setupUi( mw ) ;
		}
		Ui::MainWindow& get()
		{
			return m_ui ;
		}
		QPlainTextEdit& plainTextEditLogger()
		{
			return *m_ui.plainTextEditLogger ;
		}
		int currentIndex()
		{
			return m_ui.tabWidget->currentIndex() ;
		}
		void retranslateUi( QMainWindow * mw )
		{
			m_ui.retranslateUi( mw ) ;
		}
	private:
		Ui::MainWindow m_ui ;
	} ;

	bool m_dataNotSaved = true ;
	QSystemTrayIcon m_trayIcon ;
	QTimer m_hideTrayIcon ;
	QString m_appName ;
	setUpMainWindow m_ui ;
	Logger m_logger ;
	engines m_engines ;
	utility::printOutPut m_printOutPut ;
	settings& m_settings ;
	bool m_showTrayIcon ;
	tabManager m_tabManager ;
	void closeEvent( QCloseEvent * ) override ;
private slots:
	void handleSignal() ;
};

#endif // MAINWINDOW_H
