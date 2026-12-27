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

#ifndef UTILITY_H
#define UTILITY_H

#include <QStringList>
#include <QString>
#include <QProcess>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QThread>
#include <QDebug>
#include <QTime>
#include <QNetworkProxy>
#include <QMutex>

#include <type_traits>
#include <memory>
#include <iostream>
#include <vector>

#include "ui_mainwindow.h"

#include "translator.h"

#include "engines.h"

#include "tableWidget.h"

#include "util.hpp"

#include "networkAccess.h"

class Context ;
class ContextWinId ;
class QWidget ;

class tabManager ;

namespace Ui
{
	class MainWindow ;
}

namespace utility
{
	namespace impl
	{
		class postEvent : public QObject
		{
			Q_OBJECT
		public:
			postEvent()
			{
				auto conn = Qt::QueuedConnection ;
				connect( this,&postEvent::post,this,&postEvent::slot,conn ) ;
			}
			virtual void execEvent() = 0 ;
			virtual ~postEvent() ;
		signals:
			void post() ;
		private:
			void slot()
			{
				this->execEvent() ;
			}
		} ;

		void qJsonArrJoin( QJsonArray& ) ;

		template< typename First,typename ... Rest >
		static void qJsonArrJoin( QJsonArray& arr,const First& f,Rest&& ... rest )
		{
			arr.append( f ) ;
			impl::qJsonArrJoin( arr,std::forward< Rest >( rest ) ... ) ;
		}
	}
	template< typename T >
	QJsonObject QJsonObj( const QString& key,const T& t )
	{
		QJsonObject obj ;
		obj.insert( key,t ) ;
		return obj ;
	}
	template< typename ... Args >
	static QJsonArray QJsonArrayJoin( Args&& ... args )
	{
		QJsonArray arr ;
		impl::qJsonArrJoin( arr,std::forward< Args >( args ) ... ) ;
		return arr ;
	}
	template< typename Function >
	void postEvent( Function function )
	{
		class meaw : public utility::impl::postEvent
		{
		public:
			meaw( Function function ) : m_function( std::move( function ) )
			{
				emit this->post() ;
			}
			void execEvent() override
			{
				m_function() ;

				this->deleteLater() ;
			}
		private:
			Function m_function ;
		} ;

		new meaw( std::move( function ) ) ;
	}
	template< typename T >
	class vector
	{
	public:
		utility::vector< T > move()
		{
			return std::move( *this ) ;
		}
		void pop_back()
		{
			m_vector.pop_back() ;
		}
		template< typename E >
		void addAsIterator( E&& e )
		{
			for( auto it = e.begin() ; it != e.end() ; it++ ){

				m_vector.emplace_back( it ) ;
			}
		}
		template< typename E >
		void add( const E& e )
		{
			for( const auto& it : e ){

				m_vector.emplace_back( it ) ;
			}
		}
		template< typename E >
		void sort( const E& e )
		{
			std::sort( m_vector.begin(),m_vector.end(),e ) ;
		}
		template< typename ... E >
		void emplace_back( E&& ... e )
		{
			m_vector.emplace_back( std::forward< E >( e ) ... ) ;
		}
		void clear()
		{
			m_vector.clear() ;
		}
		const T& back() const
		{
			return m_vector.back() ;
		}
		auto size() const
		{
			return m_vector.size() ;
		}
		template< typename Function >
		void rEach( Function&& function ) const
		{
			for( auto it = m_vector.rbegin() ; it != m_vector.rend() ; it++ ){

				function( *it ) ;
			}
		}
		template< typename Function,
			  typename std::enable_if< std::is_void< util::types::result_of< Function,T > >::value,int >::type = 0 >
		void each( Function&& function ) const
		{
			for( const auto& it : m_vector ){

				function( it ) ;
			}
		}
		template< typename Function,
			  typename std::enable_if< std::is_same< util::types::result_of< Function,T >,bool >::value,int >::type = 0 >
		void each( Function&& function ) const
		{
			for( const auto& it : m_vector ){

				if( function( it ) ){

					break ;
				}
			}
		}
	private:
		std::vector< T > m_vector ;
	};

	class debug
	{
	public:
		debug( const QString& e ) :
			m_switch( e )
		{
		}
		template< typename T >
		debug& operator<<( const T& e )
		{
			return _print( e ) ;
		}
		debug& operator<<( const QString& e ) ;
		debug& operator<<( const QByteArray& e ) ;
		debug& operator<<( const QStringList& e ) ;
		debug& operator<<( const QList<QByteArray>& e ) ;
	private:
		template< typename T >
		debug& _print( const T& e )
		{
			if( !m_switch.isEmpty() ){

				if( m_switch == "--debug" ){

					std::cout << e << std::endl ;

				}else if( m_switch == "--qdebug" ){

					qDebug() << e ;
				}
			}
			return *this ;
		}
		QString m_switch ;
	};

	class stringConstants
	{
	public:
		static QString mediaDownloaderDataPath()
		{
			return "{MediaDownloaderDataPath}" ;
		}
		static QString mediaDownloaderDefaultDownloadPath()
		{
			return "{MediaDownloaderDefaultDownloadPath}" ;
		}
		static QString mediaDownloaderCWD()
		{
			return "{MediaDownloaderCWD}" ;
		}
		static QString defaultPath()
		{
			return "${default}" ;
		}
		static QString backendPath()
		{
			return "${BackendPath}" ;
		}
		static QString commandName()
		{
			return "${CommandName}" ;
		}
		static QString postProcessMarker()
		{
			return "DoneDownloading" ;
		}
		static QByteArray doneDownloadingText( const engines::ProcessExitState& p )
		{
			if( p.cancelled() ){

				return "[media-downloader] Download Cancelled" ;

			}else if( p.success() ){

				return "[media-downloader] Download Completed Successfully" ;
			}else{
				using st = engines::ProcessExitState::ExitStatus ;
				auto m = p.exitStatus() ;

				if( m == st::NormalExit ){

					auto m = QString::number( p.exitCode() ).toUtf8() ;

					return "[media-downloader] Download Failed(ErrorCode=" + m + ")" ;

				}else if( m == st::FailedToStart ){

					return "[media-downloader] Download Failed, Engine failed to start" ;
				}else{
					return "[media-downloader] Download Failed, Engine crashed" ;
				}
			}
		}
		static bool doneDownloadingText( const QByteArray& e )
		{
			return e.startsWith( "[media-downloader] Download " ) ;
		}
		static bool downloadFailed( const QByteArray& e )
		{
			return e.startsWith( "[media-downloader] Download Failed" ) ;
		}
		static QString uploadDate()
		{
			return QObject::tr( "Upload Date:" ) ;
		}
		static QString duration()
		{
			return QObject::tr( "Duration:" ) ;
		}
		static QString engineName()
		{
			return QObject::tr( "Engine Name:" ) + " " ;
		}
		static QString subtitle()
		{
			return QObject::tr( "Subtitle Name" ) ;
		}
		static QString downloadOptions()
		{
			return QObject::tr( "Download Options" ) ;
		}
		static QString downloadExtendedOptions()
		{
			return QObject::tr( "Extra Downloading Options" ) ;
		}
		static QString downloadTimeInterval()
		{
			return QObject::tr( "Download Time Interval" ) ;
		}
		static QString downloadChapters()
		{
			return QObject::tr( "Download Chapters" ) ;
		}
		static QString splitByChapters()
		{
			return QObject::tr( "Split By Chapters" ) ;
		}
	private:
	};

	class args
	{
	public:
		args( const QString& uiOptions,const QString& otherOptions,const engines::engine& ) ;
		const QStringList& uiDownloadOptions() const
		{
			return m_uiDownloadOptions ;
		}
		const QStringList& otherOptions() const
		{
			return m_otherOptions ;
		}
		const QString& credentials() const
		{
			return m_credentials ;
		}
		QStringList options() const ;
	private:
		QStringList parseOptions( const QString&,const engines::engine& ) ;
		QString m_credentials ;
		QStringList m_uiDownloadOptions ;
		QStringList m_otherOptions ;
	} ;
	class arguments
	{
	public:
		arguments( QStringList& args ) : m_args( args )
		{
		}
		template< typename T >
		bool hasOption( const T& opt,bool remove = false ) const
		{
			for( int i = 0 ; i < m_args.size() ; i++ ){

				if( m_args[ i ] == opt ){

					if( remove ){

						m_args.removeAt( i ) ;
					}

					return true ;
				}
			}

			return false ;
		}
		template< typename T >
		void removeOptionWithArgument( const T& opt ) const
		{
			this->hasValue( opt,true ) ;
		}
		template< typename T >
		void removeOption( const T& opt ) const
		{
			this->hasOption( opt,true ) ;
		}
		template< typename T >
		QString hasValue( const T& opt,bool remove = false ) const
		{
			QString result ;

			for( int i = 0 ; i < m_args.size() ; i++ ){

				if( m_args[ i ] == opt ){

					if( i + 1 < m_args.size() ){

						result = m_args[ i + 1 ] ;

						if( remove ){

							m_args.removeAt( i + 1 ) ;
						}
					}

					if( remove ){

						m_args.removeAt( i ) ;
						i-- ;
					}
				}
			}

			return result ;
		}
	private:
		QStringList& m_args ;
	};

	template< typename T >
	void removeArgument( QStringList& s,const T& e )
	{
		s.removeAll( e ) ;
	}

	template< typename T >
	void removeArgumentWithOption( QStringList& s,const T& e )
	{
		for( int i = 0 ; i < s.size() ; i++ ){

			if( s[ i ] == e ){

				if( i + 1 < s.size() ){

					s.removeAt( i + 1 ) ;
				}

				s.removeAt( i ) ;

				break ;
			}
		}
	}
	template< typename Function >
	QJsonObject parseJsonDataFromGitHub( const QJsonDocument& doc,Function function )
	{
		const auto array = doc.object().value( "assets" ).toArray() ;

		for( const auto it : array ){

			auto obj = it.toObject() ;

			if( function( obj ) ){

				auto hash = obj.value( "digest" ).toString() ;

				if( hash.startsWith( "sha256:" ) ){

					hash.replace( "sha256:","" ) ;

					obj.insert( "digest",hash.toLower() ) ;
				}

				return obj ;
			}
		}

		return {} ;
	}
	class PretendPlatform
	{
	public:
		PretendPlatform( const QStringList& m )
		{
			if( this->isWindows() ){

				m_pretend32Bit = m.contains( "--pretend-x86" ) ;

				m_pretendWindows7 = m.contains( "--pretend-win7" ) ;

				m_pretendLegacyWindows = m.contains( "--pretend-winLegacy" ) ;

				m_pretendModernWindows = m.contains( "--pretend-winModern" ) ;
			}
		}
		bool isWindows7() const
		{
			return m_pretendWindows7 ;
		}
		bool is32Bit() const
		{
			return m_pretend32Bit ;
		}
		bool isLegacyWindows() const
		{
			return m_pretendLegacyWindows ;
		}
		bool isModernWindows() const
		{
			return m_pretendModernWindows ;
		}
	private:
		bool isWindows() const
		{
			#ifdef Q_OS_WIN
				return true ;
			#else
				return false ;
			#endif
		}
		bool m_pretend32Bit         = false ;
		bool m_pretendWindows7      = false ;
		bool m_pretendLegacyWindows = false ;
		bool m_pretendModernWindows = false ;
	} ;

	class OperatingSystemVersion
	{
	public:
		OperatingSystemVersion() ;
		bool windows7() const
		{
			return m_major == 6 && m_minor == 1 ;
		}
		bool atLeastWindows10_22H2() const
		{
			if( m_major == 10 && m_minor == 0 ){

				return m_patch >= 19045 ;
			}else{
				return false ;
			}
		}
		bool atLeastWindows11() const
		{
			if( m_major == 10 && m_minor == 0 ){

				return m_patch >= 22000 ;
			}else{
				return false ;
			}
		}
		bool windows7_or_8() const
		{
			//Win 7(6.1) and Win 8(6.2/6.3)
			return m_major < 10 ;
		}
		bool atMosttWindows10_1709() const
		{
			if( m_major == 10 && m_minor == 0 ){

				return m_patch <= 16299 ;
			}else{
				return false ;
			}
		}
		QString toString()
		{
			auto a = QString::number( m_major ) ;
			auto b = QString::number( m_minor ) ;
			auto c = QString::number( m_patch ) ;

			return a + "." + b + "." + c ;
		}
	private:
		int m_major = 0 ;
		int m_minor = 0 ;
		int m_patch = 0 ;
	} ;
	class SysPlatForm
	{
	public:
		SysPlatForm()
		{
			if( this->isWindows() ){

				utility::OperatingSystemVersion m ;

				m_isWin7            = this->win7( m ) ;
				m_isAncientWindows  = this->AncientWindows( m ) ;
				m_isLegacyWindows   = this->LegacyWindows( m ) ;
				m_isModernWindows   = this->ModernWindows( m ) ;
			}
		}
		bool isAncientWindows() const
		{
			return m_isAncientWindows ;
		}
		bool isLegacyWindows() const
		{
			return m_isLegacyWindows ;
		}
		bool isModernWindows() const
		{
			return m_isModernWindows ;
		}
		bool isWindows7() const
		{
			return m_isWin7 ;
		}
		QString errorMessage() const ;
		bool isOs2() const
		{
			#if defined(__OS2__) || defined(OS2) || defined(_OS2)
				return true ;
			#else
				return false ;
			#endif
		}
		bool isWindows() const
		{
			#ifdef Q_OS_WIN
				return true ;
			#else
				return false ;
			#endif
		}
		bool isLinux() const
		{
			#ifdef Q_OS_LINUX
				return true ;
			#else
				return false ;
			#endif
		}
		bool isMacOs() const
		{
			#ifdef Q_OS_MACOS
				return true ;
			#else
				return false ;
			#endif
		}
	private:
		bool AncientWindows( const utility::OperatingSystemVersion& system ) ;
		bool LegacyWindows( const utility::OperatingSystemVersion& system ) ;
		bool ModernWindows( const utility::OperatingSystemVersion& system ) ;
		bool win7( const utility::OperatingSystemVersion& system ) ;
		bool m_isWin7           = false ;
		bool m_isAncientWindows = false ;
		bool m_isLegacyWindows  = false ;
		bool m_isModernWindows  = false ;
	} ;

	class platForms
	{
	public:
		platForms( const QStringList& m ) : m_pretendPlatform( m )
		{
			m_pointerPretendPlatform = &m_pretendPlatform ;

			m_systemPlatform = std::make_unique< utility::SysPlatForm >() ;

			m_pointerSystemPlatform = m_systemPlatform.get() ;
		}
		static const utility::PretendPlatform& pretendPlatform()
		{
			return *m_pointerPretendPlatform ;
		}
		static const utility::SysPlatForm& systemPlatform()
		{
			return *m_pointerSystemPlatform ;
		}
	private:
		utility::PretendPlatform m_pretendPlatform ;
		std::unique_ptr< utility::SysPlatForm > m_systemPlatform ;
		static utility::PretendPlatform * m_pointerPretendPlatform ;
		static utility::SysPlatForm * m_pointerSystemPlatform ;
	} ;

	class cliArguments
	{
	public:
		cliArguments( int argc,char ** argv ) ;
		bool contains( const char * ) const ;
		bool runningUpdated() const ;
		bool portable() const ;
		bool printMediaPlayers() const ;
		QString dataPath() const ;
		QString originalPath() const ;
		QString originalVersion() const ;
		QString value( const char * ) const ;
		QStringList arguments( const QString&,const QString&,bool ) const ;
		const QStringList& arguments() const ;
		static bool useFakeMdHash() ;
		static bool debug() ;
		static void setDebug( bool ) ;
	private:
		QStringList m_args ;
	} ;
	class archiveData
	{
	public:
		static QByteArray logHistoryData( const Context& ) ;
		archiveData( QStringList opts,const engines::engine& engine,const Context& ctx ) ;
		void addToHistory( QJsonObject ) ;
		const QStringList& options() const
		{
			return m_options ;
		}
		int maxMediaLength() const
		{
			return engines::engine::baseEngine::timer::toSeconds( m_maxMediaLength ) ;
		}
		int minMediaLength() const
		{
			return engines::engine::baseEngine::timer::toSeconds( m_minMediaLength ) ;
		}
		bool contains( const QString& e ) const ;
		bool breakOnExisting() const
		{
			return m_breakOnExisting ;
		}
		bool skipOnExisting() const
		{
			return m_skipOnExisting ;
		}
		archiveData move()
		{
			return std::move( *this ) ;
		}
	private:
		static void guardHistoryFile() ;
		static void unGuardHistoryFile() ;
		bool m_breakOnExisting = false ;
		bool m_skipOnExisting = false ;
		QStringList m_options ;
		QString m_maxMediaLength ;
		QString m_minMediaLength ;
		QByteArray m_archiveFileData ;
		const Context& m_ctx ;
		static QMutex m_mutex ;
	} ;
	class event
	{
	public:
		static QByteArray toJson( const utility::cliArguments& e )
		{
			QJsonObject obj ;

			if( e.contains( "-a" ) || e.contains( "--auto-download" ) ){

				obj.insert( "AutoDownload",true ) ;
			}else{
				obj.insert( "AutoDownload",false ) ;
			}

			if( e.contains( "-e" ) || e.contains( "--show-metadata" ) ){

				obj.insert( "ShowMetaData",true ) ;
			}else{
				obj.insert( "ShowMetaData",false ) ;
			}

			auto url = e.value( "-u" ) ;

			if( url.isEmpty() ){

				url = e.value( "--url" ) ;
			}

			obj.insert( "Url",url ) ;

			auto proxy = e.value( "-p" ) ;

			if( proxy.isEmpty() ){

				proxy = e.value( "--proxy" ) ;
			}

			obj.insert( "Proxy",proxy ) ;

			return QJsonDocument( obj ).toJson( QJsonDocument::Indented ) ;
		}
		event( QJsonObject obj ) : m_obj( std::move( obj ) )
		{
		}
		QString url() const
		{
			return m_obj.value( "Url" ).toString() ;
		}
		QString proxy() const
		{
			return m_obj.value( "Proxy" ).toString() ;
		}
		bool autoDownload() const
		{
			return m_obj.value( "AutoDownload" ).toBool() ;
		}
		bool showMetaData() const
		{
			return m_obj.value( "ShowMetaData" ).toBool() ;
		}
	private:
		QJsonObject m_obj ;
	} ;
	class printOutPut
	{
	public:
		printOutPut( const utility::cliArguments& ) ;
		void operator()( int,const QByteArray& ) ;
		bool valid() const ;
	private:
		QFile m_outPutFile ;
		enum class status{ qdebug,debug,notSet } m_status = utility::printOutPut::status::notSet ;
	} ;
	class checkPermissions
	{
	public:
		void enable() ;
		void disable() ;
	private:
		#ifdef Q_OS_WIN
		#if QT_VERSION >= QT_VERSION_CHECK( 6,6,0 )
			QNtfsPermissionCheckGuard m_guard ;
		#endif
		#endif
	} ;
	struct PlayerOpts
	{
		PlayerOpts( QString e,QString n ) :
			exePath( std::move( e ) ),name( std::move( n ) )
		{
		}
		QString exePath ;
		QString name ;
	} ;
	std::vector< utility::PlayerOpts > getMediaPlayers() ;
	void setDefaultEngine( const Context& ctx,const QString& name );
	const engines::engine& resolveEngine( const tableWidget&,
					      const engines::engine&,
					      const engines& engines,
					      int row ) ;

	QString failedToFindExecutableString( const QString& cmd ) ;

	int loggerID() ;
	void initDone() ;
	void addtoHistory( const engines::engine& engine,
			   const Context& ctx,
			   const QString& tabName,
			   const tableWidget::entry& e ) ;
	void saveDownloadList( const Context&,QMenu&,tableWidget&,bool ) ;
	void saveDownloadList( const Context&,tableWidget&,bool ) ;
	void wait( int time ) ;
	void waitForOneSecond() ;
	void openDownloadFolderPath( const QString& ) ;
	void setPermissions( QFile& ) ;
	void setPermissions( const QString& ) ;
	void failedToParseJsonData( Logger&,const QJsonParseError& ) ;
	bool runningGitVersion() ;
	bool runningGitVersion( const QString& ) ;
	bool Qt6Version() ;
	bool Qt5Version() ;
	QJsonArray formatConfigDataForSaving( const QJsonArray&,const QString& ) ;
	QJsonArray formatConfigDataFromSaving( const QJsonArray&,const QString&,const QString&,const QString& ) ;
	const QString& fakeRunningVersionOfMediaDownloader() ;
	QString runningVersionOfMediaDownloader() ;
	QString aboutVersionInfo() ;
	QString compileTimeVersion() ;
	void setRunningVersionOfMediaDownloader( const QString& ) ;
	void setHelpVersionOfMediaDownloader( const QString& ) ;
	QString homePath() ;
	QString clipboardText() ;
	QString fromSecsSinceEpoch( qint64 ) ;
	QStringList setEnvArgs( engines::engine::baseEngine::optionsEnvironment&,const QStringList& ) ;

	enum class mainWindowKeyCombo{ CTRL_D,CTRL_A,ENTER } ;

	template< typename Table >
	inline void keyPressed( Table& table,utility::mainWindowKeyCombo m,int firstRow = 0 )
	{
		if( m == utility::mainWindowKeyCombo::CTRL_A ){

			auto& t = table.get() ;

			auto first = table.startPosition() ;

			for( int row = firstRow ; row < t.rowCount() ; row++ ){

				if( t.isRowHidden( row ) ){

					continue ;
				}

				for( int column = first ; column < t.columnCount() ; column++ ){

					if( auto item = t.item( row,column ) ){

						item->setSelected( true ) ;
					}
				}
			}

		}else if( m == utility::mainWindowKeyCombo::CTRL_D ){

			table.removeAllSelected() ;
		}
	}

	template< typename Function >
	void removeAllSelected( QTableWidget& t,Function function )
	{
		auto col = t.columnCount() - 1 ;

		if( col < 0 ){

			return ;
		}

		std::vector< int > selected ;

		for( int i = 0 ; i < t.rowCount() ; i++ ){

			auto item = t.item( i,col ) ;

			if( item && item->isSelected() ){

				selected.emplace_back( i ) ;
			}
		}

		for( auto it = selected.rbegin() ; it != selected.rend() ; it++ ){

			function( *it ) ;
		}
	}

	struct downLoadOptions
	{
		downLoadOptions()
		{
		}
		downLoadOptions( QString e ) : downloadOptions( std::move( e ) )
		{
		}
		downLoadOptions move()
		{
			return std::move( *this ) ;
		}
		bool hasExtraOptions = false ;
		QString downloadOptions ;
	} ;
	class jsonDoc
	{
	public:
		jsonDoc( const QByteArray& e ) : m_doc( QJsonDocument::fromJson( e,&m_err ) )
		{
		}
		const QJsonDocument& get() const
		{
			return m_doc ;
		}
		bool valid() const
		{
			return m_err.error == QJsonParseError::NoError ;
		}
		bool notValid() const
		{
			return m_err.error != QJsonParseError::NoError ;
		}
		QString errorString() const
		{
			return m_err.errorString() ;
		}
		const QJsonParseError& error() const
		{
			return m_err ;
		}
		QJsonObject toObject() const
		{
			return m_doc.object() ;
		}
		QJsonArray toArray() const
		{
			return m_doc.array() ;
		}
		bool isObject() const
		{
			return m_doc.isObject() ;
		}
		bool isArray() const
		{
			return m_doc.isArray() ;
		}
	private:
		QJsonParseError m_err ;
		QJsonDocument m_doc ;
	} ;
	template< typename Tab >
	class retryOpts
	{
	public:
		template< typename Events >
		retryOpts( const Events& m ) :
			m_parent( m.parent() ),
			m_engine( m.engine() ),
			m_index( m.index() ),
			m_recursive( m.recursive() ),
			m_forceDownload( m.forceDownload() ),
			m_cancelGen( m.cancelGeneration() ),
			m_table( m.table() ),
			m_url( m_table.url( m_index ) )
		{
		}
		auto move()
		{
			return std::move( *this ) ;
		}
		Tab& parent()
		{
			return m_parent ;
		}
		const engines::engine& engine() const
		{
			return m_engine ;
		}
		int index() const
		{
			return m_index ;
		}
		bool recursive() const
		{
			return m_recursive ;
		}
		bool forceDownload() const
		{
			return m_forceDownload ;
		}
		quint64 cancelGen() const
		{
			return m_cancelGen ;
		}
		const QString& url() const
		{
			return m_url ;
		}
		bool validRow( int initPos )
		{
			return m_index >= initPos &&
			       m_index < m_table.rowCount() &&
			       m_table.url( m_index ) == m_url ;
		}
		bool validGen( quint64 cancelGeneration,QSet< int >& cancelledRows )
		{
			return cancelGeneration != m_cancelGen || cancelledRows.remove( m_index ) ;
		}
	private:
		Tab& m_parent ;
		const engines::engine& m_engine ;
		int m_index ;
		bool m_recursive ;
		bool m_forceDownload ;
		quint64 m_cancelGen ;
		const tableWidget& m_table ;
		QString m_url ;
	} ;
	QString parseVersionInfo( const utils::qprocess::outPut& ) ;
	utility::downLoadOptions setDownloadOptions( const engines::engine&,tableWidget&,int,const QString& = {} ) ;
	bool copyFile( const QString& src,const QString& dst,bool = true ) ;
	bool pathIsFolderAndExists( const QString& ) ;
	bool platformIsWindows() ;
	bool platformIsWindows7() ;
	bool platformIsAncientWindows() ;
	bool platformIsLegacyWindows() ;
	bool platformIsModernWindows() ;
	bool platformIsLinux() ;
	bool platformIsOSX() ;
	bool platformisOS2() ;
	bool platformIsNOTWindows() ;
	bool platformIsLikeWindows() ;
	bool platformisFlatPak() ;
	bool platformIsAppImage() ;
	bool markFolderForDeletion( const QString& oldName ) ;
	bool filenameTooLongError( const QByteArray& ) ;
	QString truncateFileName( const QString&,const QByteArray& ) ;
	QString shortFileNameTemplate( const QString& ) ;
	void applyShortFileNameTemplate( QStringList&,const QString& ) ;
	bool addData( const QByteArray& ) ;
	bool containsLinkerWarning( const QByteArray& ) ;
	void removeArchiveFile( QStringList& ) ;
	QStringList dirEntries( const QString& ) ;
	QString rename( const Context&,QTableWidgetItem&,const QString&,const QString&,const QString& ) ;
	QString rename( const QString& oldName,const QString& newName ) ;
	QString removeFile( const QString& ) ;
	QString removeFolder( const QString& ) ;
	void deleteTmpFiles( const QString&,std::vector< QByteArray > ) ;
	QString OSXApplicationDirPath() ;
	QString OSXtranslationFilesPath() ;
	QString OSX3rdPartyDirPath() ;
	QString windowsApplicationDirPath() ;
	QString windowsGateWayAddress() ;
	QString windowsGetClipBoardText( const ContextWinId& ) ;
	void windowsSetDarkModeTitleBar( const Context& ) ;
	void threadSleep( int ) ;
	QByteArray barLine() ;
	QString errorMessage() ;
	void copyToClipboardUrls( tableWidget& ) ;
	bool isRelativePath( const QString& ) ;
	bool fileIsInvalidForGettingThumbnail( const QByteArray& ) ;
	QString downloadFolder( const Context& ctx ) ;
	bool onlyWantedVersionInfo( const utility::cliArguments& ) ;
	bool startedUpdatedVersion( settings&,const utility::cliArguments& ) ;
	void hideUnhideEntries( QMenu&,tableWidget&,int,bool ) ;
	quint64 simpleRandomNumber() ;
	void setCookieOption( QStringList&,settings&,const engines::engine& ) ;
	void addToListOptionsFromsDownload( QStringList& args,
					    const QString& downLoadOptions,
					    const Context& ctx,
					    const engines::engine& engine ) ;

	template< typename Parent >
	void setThumbNail( const std::vector< QByteArray >&fileNames,
			  const QString& downloadFolder,
			  Parent parent )
	{
		QString filePath ;

		for( const auto& it : fileNames ){

			if( parent.invalidEntry( it ) ){

				continue ;
			}else{
				auto m = downloadFolder + "/" + it ;

				QFile info( m ) ;

				if( info.size() > 5 * 1024 * 1024 ){

					continue	 ;
				}else{
					filePath = m ;

					break ;
				}
			}
		}

		if( !filePath.isEmpty() ){

			parent.setPath( filePath ) ;
			utils::qthread::run( parent.move() ) ;
		}
	}

	template< typename Functions >
	inline bool showContextMenuLogWidget( QObject * obj,
					      QEvent * event,
					      QPlainTextEdit * textEdit,
					      Functions functions )
	{
		if( obj != textEdit ){

			return false ;
		}

		auto a = dynamic_cast< QMouseEvent * >( event ) ;

		if( a ){

			if( event->type() == QEvent::MouseButtonPress && a->button() == Qt::MouseButton::RightButton ){

				std::unique_ptr< QMenu > menu( textEdit->createStandardContextMenu() ) ;

				#if QT_VERSION >= QT_VERSION_CHECK( 5,6,0 )
					menu->addSeparator() ;

					auto icon = QIcon::fromTheme( "edit-cut" ) ;

					menu->addAction( icon,"Clear",functions.clear() ) ;

					if( functions.hasHistory() ){

						auto icon = QIcon::fromTheme( "edit-copy" ) ;
						menu->addSeparator() ;
						menu->addAction( icon,QObject::tr( "Show Download History" ),functions.showDownloadHistory() ) ;
					}
				#else
					Q_UNUSED( functions )
				#endif

				menu->exec( QCursor::pos() ) ;

				return true ;
			}
		}

		return false ;
	}

	class CPU
	{
	public:
		CPU() ;
		bool x86_32() const ;
		bool x86_64() const ;
		bool aarch64() const ;
		bool aarch32() const ;
	private:
		static const QString& getCPU() ;
		static QByteArray getCPUNatively() ;

		const QString& m_cpu ;
	} ;

	class UrlLinks
	{
	public:
		UrlLinks( const QJsonArray& arr )
		{
			for( int m = 0 ; m < arr.size() ; m++ ){

				m_links.append( arr[ m ].toString() ) ;
			}
		}
		const QStringList& toList() const
		{
			return m_links ;
		}
		bool isEmpty() const
		{
			return m_links.isEmpty() ;
		}
		UrlLinks move()
		{
			return std::move( *this ) ;
		}
	private:
		QStringList m_links ;
	} ;

	void contextMenuForDirectUrl( std::vector< UrlLinks >,QMenu&,const QJsonObject&,const Context& ) ;

	template< typename TableWidget >
	void setContextMenuForDirectUrl( const TableWidget& table,QMenu& m,const Context& ctx )
	{
		auto s = table.selectedRows() ;

		if( s.size() > 0 ){

			std::vector< UrlLinks > links ;

			for( size_t m = 0 ; m < s.size() ; m++ ){

				const auto& obj = table.stuffAt( s[ m ] ) ;

				links.emplace_back( obj.value( "urls" ).toArray() ) ;
			}

			auto mobj = table.stuffAt( s[ 0 ] ) ;

			utility::contextMenuForDirectUrl( std::move( links ),m,mobj,ctx ) ;
		}
	}
	class addJsonCmd
	{
	public:
		struct entry
		{
			QString platform ;
			class arch
			{
			public:
				arch( QString a,QString b,QStringList c ) :
					m_archName( std::move( a ) ),
					m_exeName( std::move( b ) ),
					m_exeArgs( std::move( c ) )
				{
				}
				arch( QString a,QString b ) :
					m_archName( std::move( a ) ),
					m_exeName( std::move( b ) ),
					m_exeArgs( m_exeName )
				{
				}
				const QString& archName() const
				{
					return m_archName ;
				}
				const QString& exeName() const
				{
					return m_exeName ;
				}
				const QStringList& exeArgs() const
				{
					return m_exeArgs ;
				}
			private:
				QString m_archName ;
				QString m_exeName ;
				QStringList m_exeArgs ;
			} ;
			using args = std::vector< arch > ;
			args platformData ;
		} ;
		addJsonCmd( QJsonObject& obj ) :
			m_mainObj( obj )
		{
		}
		addJsonCmd& add( const QString& platform,addJsonCmd::entry::args( *function )( const QString& ) )
		{
			this->add( { platform,function( platform ) } ) ;

			return *this ;
		}
		addJsonCmd& add( const QString& platform,addJsonCmd::entry::args m )
		{
			this->add( { platform,std::move( m ) } ) ;

			return *this ;
		}
		void done()
		{
			m_mainObj.insert( "Cmd",m_obj ) ;
		}
	private:
		void add( const addJsonCmd::entry& e ) ;
		QJsonObject& m_mainObj ;
		QJsonObject m_obj ;
	};

	class uiIndex
	{
	public:
		uiIndex() : m_index( 0 ),m_total( 0 )
		{
		}
		uiIndex( int index,int total ) :
			m_index( index ),m_total( total )
		{
		}
		QString total() const
		{
			return QString::number( m_total ) ;
		}
		QString index() const
		{
			return QString::number( m_index ) ;
		}
		QString toString( bool,const QStringList& ) const ;
	private:
		QString toString( int ) const ;

		int m_index ;
		int m_total ;
	} ;

	class FileSystemLogError : public QObject
	{
		Q_OBJECT
	public:
		FileSystemLogError()
		{
			auto a = &FileSystemLogError::reportError ;
			auto b = &FileSystemLogError::slotReport ;

			connect( this,a,this,b,Qt::QueuedConnection ) ;
		}
		virtual ~FileSystemLogError() override ;
		virtual void logError( int ) = 0 ;
	signals:
		void reportError( int ) ;
	public slots:
		void slotReport( int s )
		{
			this->logError( s ) ;
		}
	private:
	} ;

	class FileSystemErrorReporter
	{
	public:
		virtual int retries() ;
		void addError( const QString& e,int s ) ;
		virtual void report( const QStringList& ) = 0 ;
		virtual ~FileSystemErrorReporter();
	private:
		QStringList m_errors ;
	} ;

	template< typename Action >
	void fileSystemAction( Action ac )
	{
		class meaw
		{
		public:
			class fsAction : public FileSystemLogError
			{
			public:
				fsAction( Action ac ) : m_ac( std::move( ac ) )
				{
				}
				virtual ~fsAction() override
				{
				}
				bool bg()
				{
					return m_ac.bg() ;
				}
				void fg()
				{
					m_ac.fg() ;
				}
				void logError( int s ) override
				{
					m_ac.errReporter().addError( m_ac.errMsg(),s ) ;
				}
				int retries()
				{
					return m_ac.errReporter().retries() ;
				}
				void set()
				{
					m_ac.set() ;
				}
				const QString& errMsg()
				{
					return m_ac.errMsg() ;
				}
			private:
				Action m_ac ;
			} ;

			meaw( Action ac ) :
				m_actions( std::make_unique< fsAction >( std::move( ac ) ) )
			{
				m_actions->set() ;
			}
			void bg()
			{
				for( int i = 1 ; i <= m_actions->retries() ; i++ ){

					if( m_actions->bg() ){

						break ;
					}else{
						emit m_actions->reportError( i ) ;

						utility::threadSleep( 1 ) ;
					}
				}
			}
			void fg()
			{
				m_actions->fg() ;
			}
		private:
			std::unique_ptr< fsAction > m_actions ;
		} ;

		utils::qthread::run( meaw( std::move( ac ) ) ) ;
	}

	struct updateOptionsStruct
	{
		const utility::downLoadOptions& dopts ;
		const engines::engine& engine ;
		settings& stts;
		const utility::args& args ;
		const utility::uiIndex& uiIndex ;
		const QStringList& urls ;
		const tableWidget::entry& tableEntry ;
		const Context& ctx ;
	};

	template< typename Function >
	void connectQCheckBox( QCheckBox * cb,Function function )
	{
		class meaw
		{
		public:
			meaw( Function function ) : m_function( std::move( function ) )
			{
			}
		#if QT_VERSION < QT_VERSION_CHECK( 6,7,0 )
			static auto stateChanged()
			{
				return &QCheckBox::stateChanged ;
			}
			void operator()( int s )
			{
				m_function( s == static_cast< int >( Qt::CheckState::Checked ) ) ;
			}
		#else
			static auto stateChanged()
			{
				return &QCheckBox::checkStateChanged ;
			}
			void operator()( Qt::CheckState s )
			{
				m_function( s == Qt::CheckState::Checked ) ;
			}
		#endif
		private:
			Function m_function ;
		} ;

		QObject::connect( cb,meaw::stateChanged(),meaw( std::move( function ) ) ) ;
	}
	template< typename ... qLabel >
	void alignText( Qt::LayoutDirection m,qLabel ... l )
	{
		Qt::Alignment alignment ;

		if( m == Qt::LayoutDirection::LeftToRight ){

			alignment = Qt::AlignmentFlag::AlignRight ;
		}else{
			alignment = Qt::AlignmentFlag::AlignLeft ;
		}

		for( auto s : { l ... } ){

			s->setAlignment( alignment ) ;
		}
	}

	QStringList updateOptions( const utility::updateOptionsStruct& ) ;

	bool hasDigitsOnly( const QString& e ) ;

	enum class PlayListButtonName{ DownloadRange,PlaylistUrl,None } ;
	template< typename Settings,typename TabName,typename Function >
	bool showHistory( QLineEdit& lineEdit,
			  const QStringList& history,
			  Settings& settings,
			  const QString& engineName,
			  TabName tabName,
			  Function function,
			  PlayListButtonName pbn = PlayListButtonName::None )
	{
		if( history.isEmpty() ){

			return false ;
		}else{
			bool s = false ;

			QMenu m ;

			QObject::connect( &m,&QMenu::triggered,[ & ]( QAction * ac ){

				auto m = ac->objectName() ;

				if( m == "Clear" ){

					if( pbn == utility::PlayListButtonName::None ){

						settings.clearOptionsHistory( tabName,engineName ) ;

					}else if( pbn == utility::PlayListButtonName::DownloadRange ){

						settings.clearPlaylistRangeHistory( engineName ) ;
					}else{
						settings.clearPlaylistUrlHistory( engineName ) ;
					}
				}else{
					s = true ;

					lineEdit.setText( ac->objectName() ) ;
				}
			} ) ;

			for( const auto& it : history ){

				auto ss = settings.stringTruncationSize() ;

				if( it.size() < ss ){

					m.addAction( it )->setObjectName( it ) ;
				}else{
					auto sss = ss / 2 ;

					auto a = it.mid( 0,sss ) ;
					auto b = it.mid( it.size() - sss ) ;
					auto ac = m.addAction( a + "..." + b ) ;
					ac->setObjectName( it ) ;
					ac->setToolTip( it ) ;
				}
			}

			m.addSeparator() ;

			function( m ) ;

			m.addSeparator() ;

			m.addAction( QObject::tr( "Clear" ) )->setObjectName( "Clear" ) ;

			m.exec( QCursor::pos() ) ;

			return s ;
		}
	}
	template< typename Settings,typename TabName >
	bool showHistory( QLineEdit& lineEdit,
			  const QStringList& history,
			  Settings& settings,
			  const QString& engineName,
			  TabName tabName,
			  PlayListButtonName pbn = PlayListButtonName::None )
	{
		return utility::showHistory( lineEdit,history,settings,engineName,tabName,[]( QMenu& ){},pbn ) ;
	}

	template< typename Function,typename AddAction >
	void addDownloadContextMenu( bool running,
				     bool finishSuccess,
				     QMenu& m,
				     int row,
				     Function function,
				     AddAction addAction )
	{
		bool forceDownload = false ;

		QAction * ac ;

		if( finishSuccess ){

			if( running ){

				ac = m.addAction( QObject::tr( "Download" ) ) ;
				ac->setEnabled( false ) ;
			}else{
				if( function( row ) ){

					ac = m.addAction( QObject::tr( "Force Download" ) ) ;
					forceDownload = true ;
				}else{
					ac = m.addAction( QObject::tr( "Download" ) ) ;
					ac->setEnabled( !running && !finishSuccess ) ;
				}
			}
		}else{
			ac = m.addAction( QObject::tr( "Download" ) ) ;
			ac->setEnabled( !running && !finishSuccess ) ;
		}

		addAction( ac,forceDownload,row ) ;
	}

	template< typename Actions >
	void appendContextMenu( QMenu& m,Actions acts )
	{
		class actions
		{
		public:
			actions( Actions& acs,QMenu& m ) : m_actions( acs ),m_menu( m )
			{
			}
			void add( const QString& txt,void( Actions::*method )(),bool enabled = true )
			{
				auto ac = m_menu.addAction( txt ) ;

				ac->setEnabled( enabled ) ;

				m_methods.emplace_back( ac,method ) ;
			}
			void exec()
			{
				auto ac = m_menu.exec( QCursor::pos() ) ;

				for( const auto& it : m_methods ){

					if( it.ac == ac ){

						auto method = it.method ;

						( m_actions.*method )() ;
					}
				}
			}
			void hideUnhide()
			{
				m_actions.hideUnhide() ;
			}
			bool batchDownloader()
			{
				return m_actions.batchDownloader() ;
			}
			bool showClear()
			{
				return m_actions.showClear() ;
			}
			bool noneAreRunning()
			{
				return m_actions.noneAreRunning() ;
			}
		private:
			struct methods
			{
				methods( QAction * a,void( Actions::*m )() ) :
					ac( a ),method( m )
				{
				}
				QAction * ac ;
				void( Actions::*method )() ;
			} ;

			std::vector< methods > m_methods ;
			Actions& m_actions ;
			QMenu& m_menu ;
		} ;

		actions ac( acts,m ) ;

		ac.add( QObject::tr( "Show Log Window" ),&Actions::showLogWindow ) ;

		ac.add( QObject::tr( "Show Download History" ),&Actions::showDowmloadHistoryWindow ) ;

		ac.hideUnhide() ;

		if( ac.batchDownloader() ){

			ac.add( QObject::tr( "Show/Hide Controls" ),&Actions::showHide ) ;

			ac.add( QObject::tr( "Paste Clipboard Url" ),&Actions::pasteClipboard ) ;
		}

		if( ac.showClear() ){

			ac.add( QObject::tr( "Clear" ),&Actions::clear,ac.noneAreRunning() ) ;
		}

		ac.exec() ;
	}

	class selectedAction
	{
	public:
		static const char * clearScreenText()
		{
			return "Clear Screen" ;
		}
		static const char * clearOptionsText()
		{
			return "Clear Options" ;
		}
		static const char * openFolderText()
		{
			return "Open Download Folder" ;
		}
		selectedAction( QAction * ac ) : m_ac( ac )
		{
		}
		bool clearOptions() const
		{
			return m_ac->objectName() == utility::selectedAction::clearOptionsText() ;
		}
		bool clearScreen() const
		{
			return m_ac->objectName() == utility::selectedAction::clearScreenText() ;
		}
		bool openFolderPath() const
		{
			return m_ac->objectName() == utility::selectedAction::openFolderText() ;
		}
		QString text() const
		{
			return m_ac->text() ;
		}
		QString objectName() const
		{
			return m_ac->objectName() ;
		}
	private:
		QAction * m_ac ;
	};

	QMenu * setUpMenu( const Context& ctx,
			   const QStringList&,
			   bool addClear,
			   bool addOpenFolder,
			   bool combineText,
			   QWidget * parent ) ;

	template< typename Function >
	void setMenuOptions( const Context& ctx,
			     const QStringList& opts,
			     bool addClear,
			     bool addOpenFolder,
			     QPushButton * w,
			     Function function )
	{
		auto m = w->menu() ;

		if( m ){

			m->deleteLater() ;
		}

		auto menu = utility::setUpMenu( ctx,opts,addClear,addOpenFolder,false,w ) ;

		w->setMenu( menu ) ;

		QObject::connect( menu,&QMenu::triggered,std::move( function ) ) ;
	}

	template< typename WhenDone,typename WithData >
	void run( const QString& cmd,const QStringList& args,WhenDone w,WithData p )
	{
		utils::qprocess::run( cmd,args,[]( QProcess& ){},std::move( w ),std::move( p ) ) ;
	}

	template< typename Function,typename FunctionConnect >
	class Conn
	{
	public:
		Conn( Function function,FunctionConnect functionConnect ) :
			m_function( std::move( function ) ),
			m_functionConnect( std::move( functionConnect ) )
		{
		}
		template< typename Fnt >
		void connect( Fnt function )
		{
			class meaw
			{
			public:
				meaw( Fnt function,Conn& conn ) :
					m_function( std::move( function ) ),
					m_parent( conn )
				{
				}
				auto operator()( int index )
				{
					return m_function( m_parent.m_function,index ) ;
				}
			private:
				Fnt m_function ;
				Conn& m_parent ;
			} ;

			m_conn = m_functionConnect( meaw( std::move( function ),*this ) ) ;
		}
		void disconnect()
		{
			QObject::disconnect( m_conn ) ;
		}
		Conn move()
		{
			return std::move( *this ) ;
		}
	private:
		Function m_function ;
		FunctionConnect m_functionConnect ;
		QMetaObject::Connection m_conn ;
	};

	class Terminator : public QObject
	{
		Q_OBJECT
	public:
		template< typename Object,typename Member >
		auto setUp( Object obj,Member member,int idx )
		{
			struct meaw
			{
				bool operator()( const engines::engine& engine,QProcess& exe,int index,int idx )
				{
					return utility::Terminator::terminate( engine,exe,index,idx ) ;
				}
			} ;

			return this->make_conn( meaw(),twiga< Object,Member >( obj,member,idx ) ) ;
		}
		auto setUp()
		{
			struct meaw
			{
				bool operator()( const engines::engine& engine,QProcess& exe,int index,int idx )
				{
					return utility::Terminator::terminate( engine,exe,index,idx ) ;
				}
			} ;

			return this->make_conn( meaw(),woof( *this ) ) ;
		}
		void terminateAll( QTableWidget& t )
		{
			for( int i = 0 ; i < t.rowCount() ; i++ ){

				this->terminate( i ) ;
			}
		}
	signals :
		void terminate( int index ) ;
	private:
		template< typename Function,typename FunctionConnect >
		utility::Conn< Function,FunctionConnect > make_conn( Function f,FunctionConnect c )
		{
			return utility::Conn< Function,FunctionConnect >( std::move( f ),std::move( c ) ) ;
		}
		class woof
		{
		public:
			woof( Terminator& parent ) : m_parent( parent )
			{
			}
			template< typename Function >
			auto operator()( Function function )
			{
				using e = void( Terminator::* )( int ) ;

				auto m = static_cast< e >( &utility::Terminator::terminate ) ;

				class foo
				{
				public:
					foo( Function function ) : m_function( std::move( function ) )
					{
					}
					void operator()( int index )
					{
						m_function( index ) ;
					}
				private:
					Function m_function ;
				} ;

				return QObject::connect( &m_parent,m,foo( std::move( function ) ) ) ;
			}
		private:
			Terminator& m_parent ;
		} ;
		template< typename Object,typename Member >
		class twiga
		{
		public:
			twiga( Object obj,Member member,int idx ) :
				m_obj( obj ),m_member( member ),m_idx( idx )
			{
			}
			template< typename Function >
			auto operator()( Function function )
			{
				class foo
				{
				public:
					foo( int idx,Function function ) :
						m_idx( idx ),m_function( std::move( function ) )
					{
					}
					void operator()()
					{
						m_function( m_idx ) ;
					}
				private:
					int m_idx ;
					Function m_function ;
				} ;

				return QObject::connect( m_obj,m_member,foo( m_idx,std::move( function ) ) ) ;
			}
		private:
			Object m_obj ;
			Member m_member ;
			int m_idx ;
		} ;
		static bool terminate( QProcess& ) ;
		static bool terminate( const engines::engine&,QProcess& exe,int index,int idx )
		{
			if( index == idx ){

				return utility::Terminator::terminate( exe ) ;
			}else{
				return false ;
			}
		}
	};

	template< typename Settings,typename TabName >
	void setUpdefaultEngine( QComboBox& cb,const QString& d,Settings& s,TabName t )
	{
		for( int s = 0 ; s < cb.count() ; s++ ){

			if( cb.itemText( s ) == d ){

				cb.setCurrentIndex( s ) ;

				return ;
			}
		}

		if( cb.count() > 0 ){

			cb.setCurrentIndex( 0 ) ;
			s.setDefaultEngine( cb.currentText(),t ) ;
		}
	}

	class ProcessOutputChannels
	{
	public:
		ProcessOutputChannels() :
			m_channelMode( QProcess::ProcessChannelMode::MergedChannels )
		{
		}
		ProcessOutputChannels( QProcess::ProcessChannel c ) :
			m_channelMode( QProcess::ProcessChannelMode::SeparateChannels ),
			m_channel( c )
		{
		}
		QProcess::ProcessChannelMode channelMode() const
		{
			return m_channelMode ;
		}
		QProcess::ProcessChannel channel() const
		{
			return m_channel ;
		}
	private:
		QProcess::ProcessChannelMode m_channelMode ;
		QProcess::ProcessChannel m_channel ;
	} ;

	template< typename AppCtx,typename TLogger,typename Events,typename Connection >
	class context
	{
	public:
		context( ProcessOutputChannels channels,
			 TLogger logger,
			 Events events,
			 Connection&& conn,
			 const AppCtx& appCtx ) :
			m_appCtx( appCtx ),
			m_logger( logger.move() ),
			m_events( events.move() ),
			m_conn( conn.move() ),
			m_channels( channels ),
			m_engine( events.engine() ),
			m_timer( std::make_unique< QTimer >() ),
			m_cancelled( false )
		{
		}
		void whenCreated( QProcess& exe )
		{
			m_events.disableAll() ;

			auto mm = "cmd: " + m_engine.commandString( m_cmd ) ;

			if( m_envExtra.isEmpty() ){

				exe.setProcessEnvironment( m_engine.processEnvironment() ) ;
			}else{
				const auto& m = m_engine.processEnvironment() ;

				exe.setProcessEnvironment( m_envExtra.update( m,mm ) ) ;
			}			

			m_logger.add( mm ) ;

			m_events.printOutPut( mm.toUtf8() + "\n" ) ;

			const auto& df = m_events.downloadFolder() ;

			if( !QFile::exists( df ) ){

				QDir().mkpath( df ) ;
			}

			exe.setWorkingDirectory( df ) ;

			exe.setProcessChannelMode( m_channels.channelMode() ) ;
		}
		void whenStarted( QProcess& exe )
		{
			m_conn.connect( [ this,&exe ]( auto& function,int index ){

				auto m = function( m_engine,exe,m_events.index(),index ) ;

				if( m ){

					m_cancelled = true ;
				}

				return m ;
			} ) ;

			if( m_engine.replaceOutputWithProgressReport() ){

				QObject::connect( m_timer.get(),&QTimer::timeout,[ this ]{

					m_logger.add( [ this ]( Logger::Data& e,int id,bool s ){

						auto m = m_timeCounter.stringElapsedTime() ;

						m_engine.processData( e,m,id,s ) ;
					} ) ;
				} ) ;

				m_timer->start( 1000 ) ;
			}

			m_engine.sendCredentials( m_credentials,exe ) ;
		}
		void whenDone( int s,QProcess::ExitStatus e )
		{
			m_conn.disconnect() ;

			this->stopTimer() ;

			auto m = m_timeCounter.elapsedTime() ;

			engines::ProcessExitState state( m_cancelled,s,m,std::move( e ) ) ;

			m_logger.add( [ &,this ]( Logger::Data& e,int id,bool s ){

				auto d = utility::stringConstants::doneDownloadingText( state ) ;

				m_engine.processData( e,d,id,s ) ;
			} ) ;

			m_events.done( state.move(),m_logger.fileNames() ) ;

			m_logger.registerDone() ;
		}
		void withError( QProcess::ProcessError e )
		{
			if( e == QProcess::ProcessError::FailedToStart ){

				auto s = engines::ProcessExitState::ExitStatus::FailedToStart ;

				engines::ProcessExitState state( false,-1,0,s ) ;

				m_logger.add( [ &,this ]( Logger::Data& e,int id,bool s ){

					auto d = utility::stringConstants::doneDownloadingText( state ) ;

					m_engine.processData( e,d,id,s ) ;
				} ) ;

				m_events.done( state,{} ) ;

				m_logger.registerDone() ;
			}
		}
		void withData( QProcess::ProcessChannel channel,const QByteArray& data )
		{
			auto mode = m_channels.channelMode() ;

			if( mode == QProcess::ProcessChannelMode::MergedChannels ){

				this->withData( data ) ;

			}else if( mode == QProcess::ProcessChannelMode::SeparateChannels ){

				auto c = m_channels.channel() ;

				if( channel == QProcess::ProcessChannel::StandardOutput ){

					if( c == QProcess::ProcessChannel::StandardOutput ){

						this->withData( data ) ;
					}else{
						//??
					}
				}else{
					if( c == QProcess::ProcessChannel::StandardError ){

						this->withData( data ) ;
					}else{
						m_logger.logError( data ) ;
					}
				}
			}
		}
		const engines::engine::exeArgs::cmd& cmd( const QStringList& args )
		{
			const auto& mm = m_appCtx.Engines().networkProxy() ;

			if( mm.isSet() ){

				QStringList m ;

				m_engine.setProxySetting( m_envExtra,m,mm.networkProxyString() ) ;

				if( m_engine.hasConvertArgToEnv( args ) ){

					auto a = m_engine.convertArgToEnv( m_envExtra,args ) ;

					m_cmd = { m_engine.exePath(),m + a } ;
				}else{
					m_cmd = { m_engine.exePath(),m + args } ;
				}
			}else{
				if( m_engine.hasConvertArgToEnv( args ) ){

					auto a = m_engine.convertArgToEnv( m_envExtra,args ) ;

					m_cmd = { m_engine.exePath(),a } ;
				}else{
					m_cmd = { m_engine.exePath(),args } ;
				}
			}

			return m_cmd ;
		}
		void setCredentials( const QString& e )
		{
			m_credentials = e ;
		}
		auto move()
		{
			return std::move( *this ) ;
		}
	private:
		void stopTimer()
		{
			if( m_timer ){

				m_timer->stop() ;

				m_timer.release()->deleteLater() ;
			}
		}
		void withData( const QByteArray& data )
		{
			m_events.printOutPut( data ) ;

			this->stopTimer() ;

			if( !m_cancelled ){

				if( m_events.addData( data ) ){

					m_logger.add( processData( m_engine,data ) ) ;
				}
			}
		}
		class processData
		{
		public:
			processData( const engines::engine& engine,const QByteArray& data ) :
				m_engine( engine ),m_data( data )
			{
			}
			void operator()( Logger::Data& e,int id,bool s ) const
			{
				m_engine.processData( e,m_data,id,s ) ;
			}
		private:
			const engines::engine& m_engine ;
			const QByteArray& m_data ;
		} ;

		engines::engine::baseEngine::optionsEnvironment m_envExtra ;
		const AppCtx& m_appCtx ;
		QString m_credentials ;
		engines::engine::exeArgs::cmd m_cmd ;
		TLogger m_logger ;
		Events m_events ;
		Connection m_conn ;
		ProcessOutputChannels m_channels ;
		const engines::engine& m_engine ;
		std::unique_ptr< QTimer > m_timer ;
		engines::engine::baseEngine::timer m_timeCounter ;
		QByteArray m_data ;
		bool m_cancelled ;
	} ;

	template< typename AppCtx,typename Connection,typename Logger,typename Events >
	auto make_ctx( const AppCtx& appCtx,
		       Events events,
		       Logger logger,
		       Connection conn,
		       utility::ProcessOutputChannels channels )
	{
		using ctx = utility::context< AppCtx,Logger,Events,Connection > ;

		return ctx( channels,logger.move(),events.move(),conn.move(),appCtx ) ;
	}

	template< typename Ctx >
	void run( const QStringList& args,const QString& credentials,Ctx ctx )
	{
		auto cmd = ctx.cmd( args ) ;

		ctx.setCredentials( credentials ) ;

		utils::qprocess::run( cmd.exe(),cmd.args(),ctx.move() ) ;
	}
	struct downloadTrackerOpts
	{
		downloadTrackerOpts( const utility::downLoadOptions& a,
				    const utility::uiIndex& b,
				    const tableWidget::entry& d ) :
		    downloadOpts( a ),
		    uiIndex( b ),
		    entry( d )
		{
		}
		utility::downLoadOptions downloadOpts ;
		utility::uiIndex uiIndex ;
		tableWidget::entry entry ;
	} ;
	template< typename Options,typename Logger,typename TermSignal,typename OptionUpdater,typename Ctx >
	static void download( const engines::engine& engine,
			     const OptionUpdater& optsUpdater,
			     const QString& uiDownloadOptions,
			     const QString& url,
			     const Ctx& ctx,
			     const downloadTrackerOpts& dOpts,
			     TermSignal term,
			     Options opts,
			     Logger logger,
			     utility::ProcessOutputChannels channel = utility::ProcessOutputChannels() )
	{
		utility::args args( uiDownloadOptions,dOpts.downloadOpts.downloadOptions,engine ) ;

		const auto& a = dOpts.downloadOpts ;
		const auto& b = engine ;
		auto& c = ctx.Settings() ;
		const auto& d = dOpts.uiIndex ;

		utility::updateOptionsStruct opt{ a,b,c,args,d,{ url },dOpts.entry,ctx } ;

		auto m = utility::make_ctx( ctx,opts.move(),logger.move(),term.move(),channel ) ;

		auto u = optsUpdater( utility::updateOptions( opt ) ) ;

		utility::run( std::move( u ),args.credentials(),m.move() ) ;
	}

	template< typename Iter,typename ValueType >
	class iterator
	{
	public:
		iterator( Iter it ) : m_iter( std::move( it ) )
		{
		}
		bool hasNext() const
		{
			return m_iter.hasNext() ;
		}
		decltype( auto ) next()
		{
			return m_iter.next() ;
		}
		template< typename Function,
			  util::types::has_bool_return_type< Function,ValueType > = 0 >
		void forEach( const Function& function )
		{
			while( this->hasNext() ){

				if( function( this->next() ) ){

					break ;
				}
			}
		}
		template< typename Function,
			  util::types::has_void_return_type< Function,ValueType > = 0 >
		void forEach( const Function& function )
		{
			while( this->hasNext() ){

				function( this->next() ) ;
			}
		}
	private:
		Iter m_iter ;
	} ;

	template< typename Type >
	auto reverseIterator( const Type& type )
	{
		class meaw
		{
		public:
			meaw( const Type& t ) : m_type( t ),m_it( static_cast< int >( t.size() ) - 1 )
			{				
			}
			bool hasNext() const
			{
				return m_it > -1 ;
			}
			decltype( auto ) next()
			{
				return m_type[ m_it-- ] ;
			}
		private:
			const Type& m_type ;
			int m_it ;
		} ;

		return utility::iterator< meaw,typename Type::value_type >( type ) ;
	}

	template< typename Type >
	auto forwardIterator( const Type& type )
	{
		class meaw
		{
		public:
			meaw( const Type& t ) : m_type( t ),m_it( 0 )
			{				
			}
			bool hasNext() const
			{
				return m_it < static_cast< int >( m_type.size() ) ;
			}
			decltype( auto ) next()
			{
				return m_type[ m_it++ ] ;
			}
		private:
			const Type& m_type ;
			int m_it ;
		} ;

		return utility::iterator< meaw,typename Type::value_type >( type ) ;
	}

	class MediaEntry
	{
	public:
		MediaEntry()
		{
		}
		MediaEntry( const QJsonDocument& doc ) ;
		MediaEntry( const QString& url ) :
			m_url( url ),
			m_json( QByteArray() )
		{
		}
		MediaEntry( const QString& title,const QString& url ) :
			m_title( title ),
			m_url( url ),
			m_json( QByteArray() )
		{
		}
		MediaEntry move()
		{
			return std::move( *this ) ;
		}
		MediaEntry( const QString& url,const engines::engine&,const QByteArray& data ) ;

		QString uiText() const ;

		void setShowFirst()
		{
			m_showFirst = true ;
		}
		bool showFirst() const
		{
			return m_showFirst ;
		}
		const QString& thumbnailUrl() const
		{
			return m_thumbnailUrl ;
		}
		const QString& title() const
		{
			return m_title ;
		}
		const QString& url() const
		{
			return m_url ;
		}
		const QString& uploadDate() const
		{
			return m_uploadDate ;
		}
		bool valid() const
		{
			return m_json ;
		}
		const QJsonDocument& doc() const
		{
			return m_json.doc() ;
		}
		QString errorString() const
		{
			return m_json.errorString() ;
		}
		const QString& duration() const
		{
			return m_duration ;
		}
		const QString& id() const
		{
			return m_id ;
		}
		const QJsonArray& formats() const
		{
			return m_formats ;
		}
		QJsonObject uiJson() const ;
		int intDuration() const
		{
			return m_intDuration ;
		}
		const QString& playlist() const
		{
			return m_playlist ;
		}
		const QString& playlist_uploader() const
		{
			return m_playlist_uploader ;
		}
		const QString& playlist_count() const
		{
			return m_playlist_count ;
		}
		const QString& playlist_id() const
		{
			return m_playlist_id ;
		}
		const QString& playlist_title() const
		{
			return m_playlist_title ;
		}
		const QString& referer() const
		{
			return m_referer ;
		}
		const QString& user_agent() const
		{
			return m_userAgent ;
		}
		const QString& playlist_uploader_id() const
		{
			return m_playlist_uploader_id ;
		}
		const QString& n_entries() const
		{
			return m_n_entries ;
		}
		void setUrl( const QString& e )
		{
			m_url = e ;
		}
	private:
		void parseJson() ;
		QString stringValue( QJsonObject& obj,const char * key )
		{
			return obj.value( key ).toString().replace( "\"NA\"","NA" ) ;
		}
		QString intValue( QJsonObject& obj,const char * key )
		{
			return QString::number( obj.value( key ).toInt() ) ;
		}
		QString m_thumbnailUrl ;
		QString m_title ;
		QString m_uploadDate ;
		QString m_url ;
		QString m_duration ;
		QString m_id ;
		QString m_referer ;
		QString m_userAgent ;
		QString m_uploader ;
		QString m_playlist ;
		QString m_playlist_count ;
		QString m_playlist_id ;
		QString m_playlist_title ;
		QString m_playlist_uploader ;
		QString m_playlist_uploader_id ;
		QString m_n_entries ;

		QJsonArray m_formats ;
		int m_intDuration = 0 ;
		util::Json m_json ;

		bool m_showFirst = false ;
	} ;

	class networkReply
	{
	public:
		networkReply()
		{
		}
		networkReply( const Context& ctx,const utils::network::reply& reply )
		{
			this->getData( ctx,reply ) ;
		}
		networkReply( int id,utility::MediaEntry m ) :
			m_id( id ),
			m_mediaEntry( m.move() )
		{
		}
		networkReply( const Context& ctx,
			      const utils::network::reply& reply,
			      int id,
			      utility::MediaEntry m ) :
			m_id( id ),
			m_mediaEntry( m.move() )
		{
			this->getData( ctx,reply ) ;
		}
		const QByteArray& data() const
		{
			return m_data ;
		}
		bool success() const
		{
			return !m_data.isEmpty() ;
		}
		int index() const
		{
			return m_id ;
		}
		const utility::MediaEntry& media() const
		{
			return m_mediaEntry ;
		}
	private:
		void getData( const Context& ctx,const utils::network::reply& ) ;
		QByteArray m_data ;
		int m_id ;
		utility::MediaEntry m_mediaEntry ;
	};

	template< typename FinishedState >
	void updateFinishedState( const engines::engine& engine,
				  settings& s,
				  tableWidget& table,
				  const QString& tabName,
				  const FinishedState& f,
				  const std::vector< QByteArray >& fileNames )
	{
		const auto& index = f.index() ;
		const auto& es = f.exitState() ;

		table.setFileNames( index,fileNames ) ;

		table.setRunningState( f.setState(),index ) ;

		auto backUpUrl = table.url( index ) ;

		auto ss = table.downloadingOptionsUi( index ) ;

		auto a = table.uiText( index ) ;

		table.setUiText( engine.updateTextOnCompleteDownlod( a,backUpUrl,ss,tabName,es ),index ) ;

		if( !es.cancelled() ){

			if( es.success() ){

				engine.runCommandOnDownloadedFile( fileNames ) ;
			}

			if( f.done() && table.noneAreRunning() ){

				auto a = s.commandWhenAllFinished() ;

				if( !a.isEmpty() ){

					auto args = util::splitPreserveQuotes( a ) ;

					if( !args.isEmpty() ){

						auto exe = args.takeAt( 0 ) ;

						QProcess::startDetached( exe,args ) ;
					}
				}
			}
		}
	}
}

Q_DECLARE_METATYPE( utility::networkReply )

#endif
