/*
 *
 *  Copyright (c) 2022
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

#ifndef NetworkAccessManager_H
#define NetworkAccessManager_H

#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>

#include <QMutex>
#include <QPointer>
#include <QTimer>

#include <memory>

namespace utils
{
	namespace network
	{
		namespace details
		{
			#if __cplusplus >= 201703L
				template<typename Function,typename ... Args>
				using result_of = std::invoke_result_t<Function,Args ...> ;
			#else
				template<typename Function,typename ... Args>
				using result_of = std::result_of_t<Function(Args ...)> ;
			#endif

			class NetworkReply
			{
			public:
				NetworkReply( QNetworkReply& n,bool f,bool t ) :
					m_networkReply( n ),m_finished( f ),m_timeOut( t )
				{
				}
				bool finished() const
				{
					return m_finished ;
				}
				bool success() const
				{
					return m_networkReply.error() == QNetworkReply::NoError && !m_timeOut ;
				}
				bool timeOut() const
				{
					return m_timeOut ;
				}
				QByteArray data() const
				{
					return m_networkReply.readAll() ;
				}
				QNetworkReply::NetworkError error() const
				{
					return m_networkReply.error() ;
				}
				QString errorString() const
				{
					return m_networkReply.errorString() ;
				}
				QNetworkReply& networkReply() const
				{
					return m_networkReply ;
				}
				bool retry() const
				{
					auto err = this->error() ;

					return err == QNetworkReply::TemporaryNetworkFailureError ||
					       err == QNetworkReply::NetworkSessionFailedError ;
				}
			private:
				QNetworkReply& m_networkReply ;
				bool m_finished ;
				bool m_timeOut ;
			};
		}
		class progress : public details::NetworkReply
		{
		public:
			progress( bool finished,bool timeOut,QNetworkReply& networkReply,qint64 r,qint64 t ) :
				details::NetworkReply( networkReply,finished,timeOut ),
				m_received( r ),
				m_total( t )
			{
			}
			qint64 received() const
			{
				return m_received ;
			}
			qint64 total() const
			{
				return m_total ;
			}
		private:
			qint64 m_received ;
			qint64 m_total ;
		} ;
		class reply : public details::NetworkReply
		{
		public:
			reply( QNetworkReply& n,bool timeOut ) : details::NetworkReply( n,true,timeOut )
			{
			}
		} ;
		class manager
		{
		public:
			manager( int timeOut ) : m_timeOut( timeOut )
			{
				#if QT_VERSION >= QT_VERSION_CHECK( 5,15,0 )
					m_manager.setTransferTimeout( m_timeOut ) ;
				#endif
			}
			QNetworkAccessManager& QtNAM() const
			{
				return m_manager ;
			}
			template< typename Reply,
				  typename std::enable_if< std::is_void< details::result_of< Reply,network::reply > >::value,int >::type = 0 >
			void get( const QNetworkRequest& r,Reply reply ) const
			{
				this->setupReply( m_manager.get( r ),std::move( reply ) ) ;
			}
			template< typename Progress,
				  typename std::enable_if< std::is_void< details::result_of< Progress,network::progress > >::value,int >::type = 0 >
			void get( const QNetworkRequest& r,Progress progress ) const
			{
				auto reply = []( const network::reply& ){} ;

				this->setupReply( m_manager.get( r ),std::move( reply ),std::move( progress ) ) ;
			}
			template< typename Reply,typename Data >
			void post( const QNetworkRequest& r,const Data& e,Reply reply ) const
			{
				this->setupReply( m_manager.post( r,e ),std::move( reply ) ) ;
			}
			template< typename Reply >
			void head( const QNetworkRequest& r,Reply reply ) const
			{
				this->setupReply( m_manager.head( r ),std::move( reply ) ) ;
			}
		private:
			template< typename Reply,typename Progress >
			class handle
			{
			public:
				handle( Reply&& r,Progress&& p,QNetworkReply& n,QMutex& m ) :
					m_reply( std::move( r ) ),
					m_progress( std::move( p ) ),
					m_mutex( m ),
					m_networkReply( &n )
				{
				}
				void result( bool timeOut )
				{
					QObject::disconnect( m_networkConn ) ;
					QObject::disconnect( m_timerConn ) ;
					QObject::disconnect( m_progressConn ) ;
					m_timer.stop() ;
					if( !m_replyDestroyed && m_networkReply ){

						m_reply( { *m_networkReply,timeOut } ) ;
					}
					if( !m_replyDestroyed && m_networkReply ){

						m_progress( { true,timeOut,*m_networkReply,0,0 } ) ;
					}
					QObject::disconnect( m_destroyedConn ) ;
				}
				void disconnectAll()
				{
					QObject::disconnect( m_networkConn ) ;
					QObject::disconnect( m_timerConn ) ;
					QObject::disconnect( m_progressConn ) ;
					QObject::disconnect( m_destroyedConn ) ;
					m_timer.stop() ;
				}
				bool firstSeen()
				{
					QMutexLocker m( &m_mutex ) ;

					auto s = m_firstSeen ;

					if( m_firstSeen ){

						m_firstSeen = false ;
					}

					return s ;
				}
				void start( int timeOut,
					    QMetaObject::Connection&& nc,
					    QMetaObject::Connection&& tc,
					    QMetaObject::Connection&& pc,
					    QMetaObject::Connection&& dc )
				{
					m_networkConn = std::move( nc ) ;
					m_timerConn = std::move( tc ) ;
					m_progressConn = std::move( pc ) ;
					m_destroyedConn = std::move( dc ) ;
					#if QT_VERSION >= QT_VERSION_CHECK( 5,15,0 )
						Q_UNUSED( timeOut )
					#else
						m_timeOut = timeOut ;
						if( m_timeOut > 0 ){

							m_timer.start( m_timeOut ) ;
						}
					#endif
				}
				QNetworkReply * networkReply()
				{
					return m_networkReply.data() ;
				}
				QTimer * timer()
				{
					return &m_timer ;
				}
				void restartTimer( qint64 r )
				{
					#if QT_VERSION >= QT_VERSION_CHECK( 5,15,0 )
						Q_UNUSED( r )
					#else
						if( r > 0 && m_timeOut > 0 ){

							m_timer.start( m_timeOut ) ;
						}
					#endif
				}
				void abortReply()
				{
					if( !m_replyDestroyed && m_networkReply ){

						m_networkReply->abort() ;
					}
				}
				void progress( qint64 r,qint64 t )
				{
					if( r != 0 && !m_replyDestroyed && m_networkReply ){

						m_progress( { false,false,*m_networkReply,r,t } ) ;
					}
				}
				~handle()
				{
					this->disconnectAll() ;
					if( !m_replyDestroyed && m_networkReply ){

						m_networkReply->deleteLater() ;
					}
				}
				void markReplyDestroyed()
				{
					m_replyDestroyed = true ;
					this->disconnectAll() ;
				}
			private:
				bool m_firstSeen = true ;
				bool m_replyDestroyed = false ;
			#if QT_VERSION < QT_VERSION_CHECK( 5,15,0 )
				int m_timeOut = 0 ;
			#endif
				QTimer m_timer ;
				Reply m_reply ;
				Progress m_progress ;
				QMutex& m_mutex ;
				QPointer< QNetworkReply > m_networkReply ;
				QMetaObject::Connection m_networkConn ;
				QMetaObject::Connection m_timerConn ;
				QMetaObject::Connection m_progressConn ;
				QMetaObject::Connection m_destroyedConn ;
			} ;
			template< typename Reply,typename Progress,typename Function >
			void setupReply( QNetworkReply * s,Reply&& reply,Progress&& progress,Function&& function ) const
			{
				auto hdl = std::make_shared< handle< Reply,Progress > >( std::move( reply ),std::move( progress ),*s,m_mutex ) ;
				std::weak_ptr< handle< Reply,Progress > > weak( hdl ) ;

				auto pc = QObject::connect( s,&QNetworkReply::downloadProgress,[ weak,function = std::move( function ) ]( qint64 r,qint64 t ){

					if( auto h = weak.lock() ){

						h->restartTimer( r ) ;

						function( *h,r,t ) ;
					}
				} ) ;

				auto dc = QObject::connect( s,&QObject::destroyed,[ weak ](){

					if( auto h = weak.lock() ){

						h->markReplyDestroyed() ;
					}
				} ) ;

				auto nc = QObject::connect( hdl->networkReply(),&QNetworkReply::finished,[ hdl ](){

					#if QT_VERSION >= QT_VERSION_CHECK( 5,15,0 )
						   auto netReply = hdl->networkReply() ;
						   auto err = netReply ? netReply->error() : QNetworkReply::OperationCanceledError ;
						   hdl->result( err == QNetworkReply::TimeoutError ) ;
					#else
						   if( hdl->firstSeen() ){

							   hdl->result( false ) ;
						   }
					#endif
				} ) ;

				auto tc = QObject::connect( hdl->timer(),&QTimer::timeout,[ weak ](){

					if( auto h = weak.lock() ){

						if( h->firstSeen() ){

							h->result( true ) ;

							h->abortReply() ;
						}
					}
				} ) ;

				hdl->start( m_timeOut,std::move( nc ),std::move( tc ),std::move( pc ),std::move( dc ) ) ;
			}
			template< typename Reply,typename Progress >
			void setupReply( QNetworkReply * s,Reply&& reply,Progress&& progress ) const
			{
				using handle_t = handle< Reply,Progress > ;

				this->setupReply( s,std::move( reply ),std::move( progress ),[]( handle_t& h,qint64 r,qint64 t ){

					h.progress( r,t ) ;
				} ) ;
			}
			template< typename Reply >
			void setupReply( QNetworkReply * s,Reply&& reply ) const
			{
				struct progress
				{
					void operator()( const network::progress& ){}
				} ;

				using handle_t = handle< Reply,progress > ;

				this->setupReply( s,std::move( reply ),progress(),[]( handle_t&,qint64,qint64 ){} ) ;
			}

			mutable QNetworkAccessManager m_manager ;
			int m_timeOut ;
			mutable QMutex m_mutex ;
		} ;
	}
}

#endif
