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

#pragma once

#include <functional>
#include <memory>
#include <iostream>

#include <QTimer>
#include <QApplication>
#include <QByteArray>
#include <QString>
#include <QFile>
#include <QDir>
#include <QLockFile>
#include <QLocalServer>
#include <QLocalSocket>

namespace utils
{
	namespace app
	{
		namespace details
		{
			class exec : public QObject
			{
				Q_OBJECT
			public:
				template< typename Function >
				exec( Function function ) : m_function( function )
				{
					connect( this,&exec::run,this,&exec::meaw,Qt::QueuedConnection ) ;

					emit this->run() ;
				}
			private:
				void meaw()
				{
					m_function() ;
				}
			signals:
				void run() ;
			private:
				std::function< void() > m_function ;
			} ;
		}
		template< typename Type,typename TypeArgs >
		struct appInfo
		{
			appInfo( TypeArgs t,const QString& s,QApplication& a,QByteArray d = QByteArray() ) :
				args( std::move( t ) ),socketPath( s ),app( a ),data( std::move( d ) )
			{
			}
			using appType = Type ;
			TypeArgs args ;
			QString socketPath ;
			QApplication& app ;
			QByteArray data ;
		} ;

		template< typename AppInfo >
		class multipleInstance
		{
		public:
			multipleInstance( AppInfo info ) :
				m_info( std::move( info ) ),
				m_exec( [ this ](){ this->run() ; } )
			{
			}
			void run()
			{
				m_mainApp = std::make_unique< typename AppInfo::appType >( std::move( m_info.args ) ) ;
				m_mainApp->start( m_info.data ) ;
			}
			int exec()
			{
				return m_info.app.exec() ;
			}
		private:
			AppInfo m_info ;
			details::exec m_exec ;
			std::unique_ptr< typename AppInfo::appType > m_mainApp ;
		} ;

		template< typename AppInfo >
		int runMultiInstances( AppInfo info )
		{
			return multipleInstance< AppInfo >( std::move( info ) ).exec() ;
		}

		template< typename OIR,typename PIC >
		struct instanceArgs
		{
			OIR otherInstanceRunning ;
			PIC otherInstanceCrashed ;
		} ;

		template< typename OIR,typename PIC >
		auto make_oneinstance_args( OIR r,PIC c )
		{
			return instanceArgs< OIR,PIC >{ std::move( r ),std::move( c ) } ;
		}

		template< typename AppInfo,typename InstanceArgs >
		class oneinstance
		{
		public:
			oneinstance( AppInfo info,InstanceArgs iargs ) :
				m_info( std::move( info ) ),
				m_iargs( std::move( iargs ) ),
				m_lockFile( lockFilePath( m_info.socketPath ) ),
				m_exec( [ this ](){ this->run() ; } )
			{
				m_locked = m_lockFile.lock() ;

				if( !m_locked ){

					std::cerr << "Failed to acquire single-instance lock file" << std::endl ;
				}
			}
			~oneinstance()
			{
				if( m_localServer.isListening() ){

					m_localServer.close() ;

					if( !isWindowsPipePath( m_info.socketPath ) ){

						QFile::remove( m_info.socketPath ) ;
					}
				}

				this->unlockLockFile() ;
			}
			int exec()
			{
				return m_info.app.exec() ;
			}
		private:
			static bool isWindowsPipePath( const QString& socketPath )
			{
			#ifdef Q_OS_WIN
				Q_UNUSED( socketPath )
				return true ;
			#else
				return socketPath.startsWith( "\\\\.\\pipe\\" ) ;
			#endif
			}
			static QString lockFilePath( const QString& socketPath )
			{
				if( socketPath.startsWith( "\\\\.\\pipe\\" ) ){

					return QDir::tempPath() + "/" + socketPath.mid( 9 ) + ".lock" ;
				}

				if( isWindowsPipePath( socketPath ) && !socketPath.contains( '/' ) && !socketPath.contains( '\\' ) ){

					return QDir::tempPath() + "/" + socketPath + ".lock" ;
				}

				return socketPath + ".lock" ;
			}
			void unlockLockFile()
			{
				if( m_locked ){

					m_lockFile.unlock() ;
					m_locked = false ;
				}
			}
			void run()
			{
				const bool winPipe = isWindowsPipePath( m_info.socketPath ) ;

				if( winPipe || QFile::exists( m_info.socketPath ) ){

					auto errConn = std::make_shared< QMetaObject::Connection >() ;
					auto connConn = std::make_shared< QMetaObject::Connection >() ;

					*connConn = QObject::connect( &m_localSocket,&QLocalSocket::connected,[ this,errConn,connConn ](){

						QObject::disconnect( *errConn ) ;
						QObject::disconnect( *connConn ) ;

						if( !m_info.data.isEmpty() ){

							if( m_localSocket.write( m_info.data ) != -1 ){

								while( m_localSocket.bytesToWrite() > 0 ){

									if( !m_localSocket.waitForBytesWritten() ){

										break ;
									}
								}
							}
						}

						m_localSocket.close() ;

						m_iargs.otherInstanceRunning() ;

						this->unlockLockFile() ;

						m_info.app.quit() ;
					} ) ;

					auto onError = [ this,errConn,connConn,winPipe ]( QLocalSocket::LocalSocketError err ){

						QObject::disconnect( *errConn ) ;
						QObject::disconnect( *connConn ) ;
						m_localSocket.abort() ;

						if( !winPipe ){

							m_iargs.otherInstanceCrashed() ;
							QFile::remove( m_info.socketPath ) ;
						}else if( err != QLocalSocket::ServerNotFoundError ){

							m_iargs.otherInstanceCrashed() ;
						}

						this->start() ;
					} ;

				#if QT_VERSION < QT_VERSION_CHECK( 5,15,0 )
					using cs = void( QLocalSocket::* )( QLocalSocket::LocalSocketError ) ;

					*errConn = QObject::connect( &m_localSocket,static_cast< cs >( &QLocalSocket::error ),std::move( onError ) ) ;
				#else
					*errConn = QObject::connect( &m_localSocket,&QLocalSocket::errorOccurred,std::move( onError ) ) ;
				#endif
					m_localSocket.connectToServer( m_info.socketPath ) ;
				}else{
					this->start() ;
				}
			}
			void start()
			{
				m_mainApp = std::make_unique< typename AppInfo::appType >( std::move( m_info.args ) ) ;

				QObject::connect( &m_localServer,&QLocalServer::newConnection,[ this ](){

					while( auto s = m_localServer.nextPendingConnection() ){

						auto buf = std::make_shared< QByteArray >() ;
						auto delivered = std::make_shared< bool >( false ) ;

						auto finish = [ this,s,buf,delivered ](){

							if( *delivered ){

								return ;
							}

							*delivered = true ;

							buf->append( s->readAll() ) ;

							if( !buf->isEmpty() && m_mainApp ){

								m_mainApp->hasEvent( *buf ) ;
							}

							s->deleteLater() ;
						} ;

						QObject::connect( s,&QLocalSocket::readyRead,[ s,buf ](){

							buf->append( s->readAll() ) ;
						} ) ;

						QObject::connect( s,&QLocalSocket::disconnected,finish ) ;

						buf->append( s->readAll() ) ;

						if( s->state() == QLocalSocket::UnconnectedState ){

							finish() ;
						}
					}
				} ) ;

				bool listening = m_localServer.listen( m_info.socketPath ) ;

				if( !listening && !isWindowsPipePath( m_info.socketPath ) ){

					QLocalServer::removeServer( m_info.socketPath ) ;
					listening = m_localServer.listen( m_info.socketPath ) ;
				}

				if( !listening ){

					std::cerr << "Failed to listen on single-instance socket: "
						  << m_localServer.errorString().toStdString() << std::endl ;
				}

				this->unlockLockFile() ;

				m_mainApp->start( std::move( m_info.data ) ) ;
			}
			AppInfo m_info ;
			InstanceArgs m_iargs ;
			QLockFile m_lockFile ;
			bool m_locked = false ;
			std::unique_ptr< typename AppInfo::appType > m_mainApp ;
			QLocalServer m_localServer ;
			QLocalSocket m_localSocket ;
			details::exec m_exec ;
		} ;

		class AppTypeInterface
		{
		public:
			struct args
			{
				QApplication& app ;
			} ;
			AppTypeInterface( const AppTypeInterface::args& )
			{
			}
			void hasEvent( QByteArray )
			{
				//This method is called with data from another instance that failed
				//to start because this instance prevented it from starting
			}
			void start( QByteArray )
			{
				//This method is called when the first instance is started
			}
		} ;

		template< typename AppInfo,typename Err >
		int runOneInstance( AppInfo info,Err err )
		{
			return oneinstance< AppInfo,Err >( std::move( info ),std::move( err ) ).exec() ;
		}

		template< typename AppInfo >
		int runOneInstance( AppInfo info )
		{
			auto err = make_oneinstance_args( [](){

				std::cout << "There seem to be another instance running,exiting this one" << std::endl ;
			},[](){
				std::cout << "Previous instance seem to have crashed,trying to clean up before starting" << std::endl ;
			} ) ;

			return runOneInstance( std::move( info ),std::move( err ) ) ;
		}
	}
}
