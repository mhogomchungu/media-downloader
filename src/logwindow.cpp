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

#include "logwindow.h"
#include "ui_logwindow.h"

#include "settings.h"
#include "utility.h"
#include "logger.h"
#include "context.hpp"

#include <functional>

logWindow::logWindow( QWidget * parent,settings& s,Logger& logger ) :
	QWidget( parent ),
	m_ui( new Ui::logWindow ),
	m_settings( s ),
	m_logger( logger )
{
	m_ui->setupUi( this ) ;

	this->window()->setWindowIcon( m_settings.getIcon( "media-downloader" ) ) ;

	m_ui->plainTextEdit->setReadOnly( true ) ;

	m_ui->plainTextEdit->installEventFilter( this ) ;

	connect( m_ui->pbClose,&QPushButton::clicked,[ this ](){		

		this->Hide() ;
	} ) ;

	connect( m_ui->pbShowAll,&QPushButton::clicked,[ this ](){

		if( m_showDownloadHistory ){

			if( m_logger.clearDownloadHistory() ){

				m_ui->plainTextEdit->clear() ;
			}
		}else{
			m_logger.showAllLogs() ;
		}
	} ) ;

	utility::connectQCheckBox( m_ui->cbEnableDownloadHistory,[ this ]( bool s ){

		auto ctx = m_logger.ctx() ;

		if( ctx ){

			ctx->Settings().setSaveDownloadHistory( s ) ;
		}
	} ) ;
}

logWindow::~logWindow()
{
	delete m_ui ;
}

void logWindow::setText( const QByteArray& e )
{
	m_ui->plainTextEdit->setPlainText( e ) ;
	m_ui->plainTextEdit->moveCursor( QTextCursor::End ) ;
}

void logWindow::update( const QByteArray& e )
{
	if( !m_showDownloadHistory ){

		this->setText( e ) ;
	}
}

void logWindow::Hide()
{
	const auto& r = this->window()->geometry() ;

	auto x = QString::number( r.x() ) ;
	auto y = QString::number( r.y() ) ;
	auto w = QString::number( r.width() ) ;
	auto h = QString::number( r.height() ) ;

	m_settings.setWindowDimensions( "LogWindow",x + "," + y + "," + w + "," + h ) ;

	this->hide() ;
	this->clear() ;
	m_logger.showAllLogs() ;
}

void logWindow::Show( bool s )
{
	m_showDownloadHistory = s ;

	m_ui->cbEnableDownloadHistory->setVisible( m_showDownloadHistory ) ;

	if( m_showDownloadHistory ){

		m_ui->pbShowAll->setText( tr( "Clear" ) ) ;

		if( m_logger.ctx() ){

			m_ui->cbEnableDownloadHistory->setChecked( m_logger.ctx()->Settings().saveDownloadHistory() ) ;
		}
	}else{
		m_ui->pbShowAll->setText( tr( "Show All" ) ) ;
	}

	auto w = m_settings.windowsDimensions( "LogWindow" ) ;

	if( !w.isEmpty() ){

		auto sep = w.contains( ',' ) ? ',' : '-' ;
		auto m = util::split( w,sep,true ) ;

		if( m.size() == 4 ){

			bool ok0 = false, ok1 = false, ok2 = false, ok3 = false ;

			auto rx = m.at( 0 ).toInt( &ok0 ) ;
			auto ry = m.at( 1 ).toInt( &ok1 ) ;
			auto rw = m.at( 2 ).toInt( &ok2 ) ;
			auto rh = m.at( 3 ).toInt( &ok3 ) ;

			if( ok0 && ok1 && ok2 && ok3 && rw > 0 && rh > 0 ){

				this->window()->setGeometry( QRect( rx,ry,rw,rh ) ) ;
			}
		}
	}

	this->show() ;
}

void logWindow::clear()
{
	m_ui->plainTextEdit->clear() ;
}

void logWindow::retranslateUi()
{
	m_ui->retranslateUi( this ) ;
}

bool logWindow::eventFilter( QObject * obj,QEvent * event )
{
	class meaw
	{
	public:
		meaw( Logger& parent,QPlainTextEdit * edit,bool showHistory ) :
			m_logger( parent ),m_edit( edit ),m_showHistory( showHistory )
		{
		}
		bool hasHistory()
		{
			return false ;
		}
		std::function< void() > clear()
		{
			if( m_showHistory ){

				Logger * logger = &m_logger ;
				QPlainTextEdit * edit = m_edit ;

				return [ logger,edit ](){

					if( logger->clearDownloadHistory() ){

						edit->clear() ;
					}
				} ;
			}

			return m_logger.clearFunction() ;
		}
		auto showDownloadHistory()
		{
			return [](){} ;
		}
	private:
		Logger& m_logger ;
		QPlainTextEdit * m_edit ;
		bool m_showHistory ;
	} ;

	return utility::showContextMenuLogWidget( obj,event,m_ui->plainTextEdit,meaw( m_logger,m_ui->plainTextEdit,m_showDownloadHistory ) ) ;
}

void logWindow::closeEvent( QCloseEvent * e )
{
	e->ignore() ;
	this->Hide() ;
}
