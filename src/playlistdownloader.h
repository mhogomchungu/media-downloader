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
#ifndef PLAYLIST_DOWNLOADER
#define PLAYLIST_DOWNLOADER

#include "utility.h"
#include <QHash>
#include <QPointer>
#include <QSet>

#include <deque>

#include "settings.h"
#include "context.hpp"
#include "reportFinished.h"
#include "tableWidget.h"

class tabManager ;

class PlNetworkData
{
public:
	PlNetworkData() = default ;
	PlNetworkData( QByteArray data,QString errorString,int id,utility::MediaEntry e,tableWidget& t ) :
		m_networkData( std::move( data ) ),
		m_errorString( std::move( errorString ) ),
		m_id( id ),
		m_mediaEntry( std::make_shared< utility::MediaEntry >( std::move( e ) ) ),
		m_table( &t )
	{
	}
	const QByteArray& data() const
	{
		return m_networkData ;
	}
	const QString& errorString() const
	{
		return m_errorString ;
	}
	int id() const
	{
		return m_id ;
	}
	const utility::MediaEntry& media() const
	{
		return *m_mediaEntry ;
	}
	tableWidget& table() const
	{
		return *m_table ;
	}
	PlNetworkData move()
	{
		return std::move( *this ) ;
	}
private:
	QByteArray m_networkData ;
	QString m_errorString ;
	int m_id ;
	std::shared_ptr< utility::MediaEntry > m_mediaEntry ;
	tableWidget * m_table ;
};

Q_DECLARE_METATYPE( PlNetworkData )

class playlistdownloader : public QObject
{
        Q_OBJECT
public:
	playlistdownloader( Context& ) ;
	void keyPressed( utility::mainWindowKeyCombo ) ;
	void init_done() ;
	void enableAll() ;
	void disableAll() ;
	void resetMenu() ;
	void retranslateUi() ;
	void tabEntered() ;
	void tabExited() ;
	void exiting() ;
	void saveData() ;
	void textAlignmentChanged( Qt::LayoutDirection ) ;
	void gotEvent( const utility::event& ) ;
	void updateEnginesList( const QStringList& ) ;
	void clipboardData( const QString& ) ;
private:
signals:
	void networkDataSignal( utility::networkReply,quint64 ) ;
	void addTextToUiSignal( const QByteArray&,int ) ;
	void reportFinishedStatusSignal( const reportFinished&,const std::vector< QByteArray >& ) ;
private:
	struct networkCtx
	{
		utility::MediaEntry media ;
		quint64 generation ;
		networkCtx move()
		{
			return std::move( *this ) ;
		}
	} ;
	void reportFinishedStatus( const reportFinished&,const std::vector< QByteArray >& ) ;
	void networkData( utility::networkReply,quint64 ) ;
	void addTextToUi( const QByteArray&,int ) ;
	void setThumbnail( const std::vector< QByteArray >&,const engines::engine& engine,int ) ;

	enum class size{ small,large,toggle } ;
	void resizeTable( playlistdownloader::size ) ;
	QString defaultEngineName() ;
	const engines::engine& defaultEngine() ;

	void customContextMenuRequested() ;
	void plSubscription() ;

	void networkResult( networkCtx,const utils::network::reply& ) ;

	void download() ;
	void download( const engines::engine& ) ;
	void downloadRecursively( const engines::engine&,int,bool,bool ) ;
	void startQueuedSingleDownloads() ;

	void showBanner() ;
	void clearScreen() ;
	bool enabled() ;

	void retryDownload( utility::retryOpts< playlistdownloader > ) ;

	Context& m_ctx ;
	settings& m_settings ;
	Ui::MainWindow& m_ui ;
	QWidget& m_mainWindow ;
	tabManager& m_tabManager ;
	tableWidget m_table ;
	tableMiniWidget< int,2 > m_subscriptionTable ;
	bool m_gettingPlaylist = false ;
	bool m_showThumbnails = false ;
	bool m_stoppedOnExisting = false ;
	bool m_dataReceived = false ;

	int m_networkRunning = 0 ;
	quint64 m_listingGeneration = 0 ;
	quint64 m_cancelGeneration = 0 ;
	QSet< int > m_cancelledRows ;
	struct queuedRow
	{
		const engines::engine * engine ;
		int row ;
		bool forceDownload ;
	} ;
	std::deque< queuedRow > m_queuedSingleDownloads ;

	utility::Terminator m_terminator ;

	QPixmap m_defaultVideoThumbnailIcon ;
	QPixmap m_defaultErrorVideoThumbnailIcon ;

	QString mediaInArchiveError() ;

	bool parseJson( const engines::engine&,const utility::archiveData&,utility::MediaEntry ) ;

	void showEntry( tableWidget::entry,bool ) ;

	class subscription
	{
	public:
		subscription( const Context&,tableMiniWidget< int,2 >&,QWidget& ) ;
		void add( const QString& uiName,const QString& url,const QString& Opts ) ;
		void remove( int ) ;
		void setVisible( bool ) ;
		class entry
		{
		public :
			entry( const QString& u ) : m_url( u )
			{
			}
			entry( const QJsonArray& arr,int index )
			{
				this->set( arr[ index ].toObject() ) ;
			}
			template< typename Iter >
			entry( const Iter& it )
			{
				this->set( it.toObject() ) ;
			}
			const QString& UiName() const
			{
				return m_uiName ;
			}
			const QString& url() const
			{
				return m_url ;
			}
			const QString& options() const
			{
				return m_options ;
			}
			static QJsonObject toObject( const QString& uiName,const QString& url,const QString& Opts )
			{
				QJsonObject obj ;

				obj.insert( "uiName",uiName ) ;
				obj.insert( "url",url ) ;
				obj.insert( "getListOptions",Opts ) ;

				return obj ;
			}
		private :
			void set( const QJsonObject& m )
			{
				m_uiName  = m.value( "uiName" ).toString() ;
				m_url     = m.value( "url" ).toString() ;
				m_options = m.value( "getListOptions" ).toString() ;
			}
			QString m_uiName ;
			QString m_url ;
			QString m_options ;
		} ;
		utility::vector< subscription::entry > entries() ;
	private:
		void save() ;
		QString m_path ;
		tableMiniWidget< int,2 >& m_table ;
		QWidget& m_ui ;
		QJsonArray m_array ;
	};

	class banner
	{
	public:
		banner( tableWidget& table) :
			m_table( table )
		{
		}
		void clear()
		{
			m_progress.clear() ;
			m_time = 0 ;
			m_timer.reset() ;
		}
		void setBanner( const QString& s )
		{
			m_txt = s ;
		}
		void updateProgress( const QString& progress ) ;
		void reportError( const QString& ) ;
		void updateTimer() ;
		const QString& txt() const
		{
			return m_txt ;
		}
	private:
		tableWidget& m_table ;
		QString m_txt ;
		QString m_progress ;
		qint64 m_time = 0 ;
		engines::engine::baseEngine::timer m_timer ;
	} ;

	banner m_banner ;

	class stdError
	{
	public:
		stdError( playlistdownloader& parent,
			  playlistdownloader::banner& banner,
			  const engines::engine& e ) :
			m_parent( parent ),m_banner( banner ),m_engine( e )
		{
		}
		bool operator()( const QByteArray& e ) ;
		stdError move()
		{
			return std::move( *this ) ;
		}
	private:
		playlistdownloader& m_parent ;
		playlistdownloader::banner& m_banner ;
		const engines::engine& m_engine ;
	} ;

	class stdOut
	{
	public:
		stdOut( playlistdownloader& p,utility::archiveData o,const engines::engine& e,const QString& url ) :
			m_parent( p ),m_engine( e ),m_customOptions( o.move() ),m_url( url )
		{
		}
		void operator()( Logger::Data& data ) ;
		stdOut move()
		{
			return std::move( *this ) ;
		}
	private:
		void parseYtDlpData( Logger::Data& ) ;
		playlistdownloader& m_parent ;
		const engines::engine& m_engine ;
		utility::archiveData m_customOptions ;
		QByteArray m_data ;
		QString m_url ;
	} ;

	class listIterator
	{
	public:
		listIterator( utility::vector< playlistdownloader::subscription::entry > s ) :
			m_list( s.move() )
		{
		}
		listIterator( const QString& s )
		{
			m_list.emplace_back( s ) ;
		}
		bool hasNext() const
		{
			return m_list.size() > 1 ;
		}
		const QString& url() const
		{
			return m_list.back().url() ;
		}
		const QString& uiName() const
		{
			return m_list.back().UiName() ;
		}
		const QString& listOptions() const
		{
			return m_list.back().options() ;
		}
		playlistdownloader::listIterator next()
		{
			auto m = this->move() ;
			m.m_list.pop_back() ;
			return m ;
		}
		playlistdownloader::listIterator move()
		{
			return std::move( *this ) ;
		}
	private:
		utility::vector< playlistdownloader::subscription::entry > m_list ;
	} ;

	void getListing( playlistdownloader::listIterator,const engines::engine&,bool ) ;
	void getList( playlistdownloader::listIterator,const engines::engine&,bool ) ;
	void getList( const QString&,utility::archiveData,const engines::engine&,listIterator,bool ) ;

	QByteArray m_jsonEndMarker = "0xdeadbeef>>MediaDownloaderEndMarker<<0xdeadbeef" ;
	subscription m_subscription ;
} ;

#endif
