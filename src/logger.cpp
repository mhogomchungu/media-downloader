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

#include "logger.h"

#include "engines.h"

#include "utility.h"

#include "engines/yt-dlp.h"

#include "context.hpp"

#include <algorithm>

Logger::Logger( QPlainTextEdit& e,QWidget *,settings& s ) :
	m_logWindow( nullptr,s,*this ),
	m_textEdit( e ),
	m_processOutPuts( true,s.getLogsLimits() ),
	m_settings( s ),
	m_qobj( *this )
{
	m_textEdit.setReadOnly( true ) ;

	m_textEdit.installEventFilter( &m_qobj ) ;
}

void Logger::registerDone( int id )
{
	if( m_processOutPuts.registerDone( id ) ){

		this->update() ;
	}
}

void Logger::add( const QByteArray& s,int id )
{
	if( s.startsWith( "[media-downloader]" ) ){

		m_processOutPuts.add( s,id ) ;
	}else{
		m_processOutPuts.add( "[media-downloader] " + s,id ) ;
	}

	this->update() ;
}

void Logger::clear()
{
	if( m_id == -1 || !m_logWindow.isVisible() ){

		m_processOutPuts.clear() ;
		m_textEdit.clear() ;
	}else{
		m_processOutPuts.clear( m_id ) ;
		this->update() ;
	}

	m_logWindow.clear() ;
}

void Logger::setMaxProcessLog( int s )
{
	m_processOutPuts.removeExtraLogs() ;

	m_maxProcessLog = s ;
}

void Logger::showLogWindow( int id )
{
	m_id = id ;

	if( m_id == -1 ){

		m_logWindow.setText( m_processOutPuts.toLines() ) ;
	}else{
		m_logWindow.setText( m_processOutPuts.toLines( m_id ) ) ;
	}

	m_logWindow.Show() ;
}

void Logger::showDownloadHistoryWindow()
{
	class meaw
	{
	public:
		meaw( Logger& p ) : m_parent( p ),m_guard( &p.m_qobj )
		{
		}
		void bg()
		{
			m_data = utility::archiveData::logHistoryData( *m_parent.m_ctx ) ;
		}
		void fg()
		{
			if( m_guard ){

				m_parent.m_logWindow.setText( m_data ) ;

				m_parent.m_logWindow.Show( true ) ;
			}
		}
	private:
		QByteArray m_data ;
		Logger& m_parent ;
		QPointer< QObject > m_guard ;
	} ;

	if( m_ctx ){

		utils::qthread::run( meaw( *this ) ) ;
	}
}

void Logger::showAllLogs()
{
	m_id = -1 ;

	if( m_logWindow.isVisible() ){

		m_logWindow.setText( m_processOutPuts.toLines() ) ;
	}
}

bool Logger::clearDownloadHistory()
{
	if( m_ctx ){

		const auto& e = m_ctx->Engines().engineDirPaths().downloadHistoryFilePath() ;

		if( QFile::exists( e ) ){

			return QFile::remove( e ) ;
		}else{
			return false ;
		}
	}else{
		return false ;
	}
}

void Logger::reTranslateLogWindow()
{
	m_logWindow.retranslateUi() ;
}

void Logger::updateView( bool e )
{
	m_updateView = e ;
	this->update() ;
}

void Logger::update()
{
	auto s = m_settings.maxLoggerProcesses() ;

	auto e = std::max( m_maxProcessLog,s ) ;

	while( true ){

		int current_amount = static_cast< int >( m_processOutPuts.size() ) ;

		if( current_amount > e ){

			if( !m_processOutPuts.removeFirstFinished() ){

				break ;
			}
		}else{
			break ;
		}
	}

	if( m_updateView ){

		auto m = m_processOutPuts.toLines() ;

		m_textEdit.setPlainText( m ) ;
		m_textEdit.moveCursor( QTextCursor::End ) ;

		if( m_logWindow.isVisible() ){

			if( m_id == -1 ){

				m_logWindow.update( m ) ;
			}else{
				m_logWindow.update( m_processOutPuts.toLines( m_id ) ) ;
			}
		}
	}else{
		if( m_logWindow.isVisible() ){

			if( m_id == -1 ){

				m_logWindow.update( m_processOutPuts.toLines() ) ;
			}else{
				m_logWindow.update( m_processOutPuts.toLines( m_id ) ) ;
			}
		}
	}
}

bool Logger::Data::registerDone( int id )
{
	for( auto& it : m_processOutputs ){

		if( it.processId() == id ){

			it.setProcessAsFinished() ;

			return true ;
		}
	}

	return false ;
}

QByteArray Logger::Data::debugOutPut() const
{
	QByteArray m ;

	for( const auto& it : m_processOutputs ){

		auto s = "Process ID: " + QString::number( it.processId() ).toUtf8() ;

		const auto& ee = it.entries() ;

		if( ee.empty() ){

			s += "\n<EMPTY>" ;
		}else{
			for( const auto& xt : ee ){

				s += "\n" + xt.text() + "\n----------" ;
			}
		}

		s += "\n*******************************\n" ;

		m += s ;
	}

	return m ;
}

QByteArray Logger::Data::join( const QByteArray& joiner ) const
{
	QByteArray m ;

	for( const auto& it : m_processOutputs ){

		const auto& ee = it.entries() ;

		if( !ee.empty() ){

			if( m.isEmpty() ){

				m = ee[ 0 ].text() ;
			}else{
				m += joiner + ee[ 0 ].text() ;
			}

			for( size_t i = 1 ; i < ee.size() ; i++ ){

				m += joiner + ee[ i ].text() ;
			}
		}
	}

	return m ;
}

QByteArray Logger::Data::join( const QByteArray& joiner,int id ) const
{
	QByteArray m ;

	for( const auto& it : m_processOutputs ){

		if( it.processId() == id ){

			const auto& ee = it.entries() ;

			if( !ee.empty() ){

				if( m.isEmpty() ){

					m = ee[ 0 ].text() ;
				}else{
					m += joiner + ee[ 0 ].text() ;
				}

				for( size_t i = 1 ; i < ee.size() ; i++ ){

					m += joiner + ee[ i ].text() ;
				}
			}
		}
	}

	return m ;
}

bool Logger::Data::processOutput::extraLogs::operator()( const Logger::Data::processOutput& e ) const
{
	const auto& s = e.entries() ;

	if( s.empty() ){

		return true ;
	}else{
		return !s[ 0 ].text().startsWith( "[media-downloader] cmd: " ) ;
	}
}

void Logger::Data::removeExtraLogs()
{
	auto& v = m_processOutputs ;
	auto m = Logger::Data::processOutput::extraLogs() ;

	v.erase( std::remove( v.begin(),v.end(),m ),v.end() ) ;
}

bool Logger::Data::removeFirstFinished()
{
	for( auto it = m_processOutputs.begin() ; it != m_processOutputs.end() ; it++ ){

		if( it->processFinished() ){

			m_processOutputs.erase( it ) ;

			return true ;
		}
	}

	return false ;
}

void Logger::Data::manageLogSize( std::vector< processOutput::outputEntry >& ee )
{
	if( ee.size() > m_maxLogEntries && ee.size() > 1 ){

		auto removable = std::min( m_longEntriesToRemove,ee.size() - 1 ) ;

		auto begin = ee.begin() + 1 ;
		auto end   = begin + static_cast< std::ptrdiff_t >( removable ) ;

		ee.erase( begin,end ) ;
	}
}

bool Logger::Data::doneDownloadingText( const QByteArray& data )
{
	return utility::stringConstants::doneDownloadingText( data ) ;
}

QString Logger::locale::locale::formattedDataSize( qint64 s ) const
{
#if QT_VERSION >= QT_VERSION_CHECK( 5,14,0 )
	return m_locale.formattedDataSize( s ) ;
#else
	if( s == 0 ){

		return "0 B" ;
	}

	std::array< const char *,7 > sizes = { "EiB", "PiB", "TiB", "GiB", "MiB", "KiB", "B" } ;

	qint64  multiplier = 1024ULL * 1024ULL * 1024ULL * 1024ULL * 1024ULL * 1024ULL ;

	QString result ;

	for( size_t i = 0 ; i < sizes.size() ; i++,multiplier /= 1024 ){

		if( s < multiplier ){

			continue ;
		}

		if( s % multiplier == 0 ){

			auto a = QString::number( s / multiplier ) ;
			auto b = sizes[ i ] ;

			result = QString( "%1 %2" ).arg( a,b ) ;
		}else{
			auto a = static_cast< double >( s ) / static_cast< double >( multiplier ) ;
			auto b = sizes[ i ] ;
			auto c = QString::number( a,'f',2 ) ;

			result = QString( "%1 %2" ).arg( c,b ) ;
		}

		return result ;
	}

	return {} ;
#endif
}

bool Logger::meaw::eventFilter( QObject * obj,QEvent * event )
{
	class woof
	{
	public:
		woof( Logger& parent ) : m_parent( parent )
		{
		}
		bool hasHistory()
		{
			return true ;
		}
		auto clear()
		{
			return m_parent.clearFunction() ;
		}
		auto showDownloadHistory()
		{
			return [ this ](){ m_parent.showDownloadHistoryWindow() ; } ;
		}
	private:
		Logger& m_parent ;
	} ;

	return utility::showContextMenuLogWidget( obj,event,&m_parent.m_textEdit,woof( m_parent ) ) ;
}
