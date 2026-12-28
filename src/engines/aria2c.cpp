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

#include "aria2c.h"
#include "../utility.h"
#include "../settings.h"

#include <QUrl>

QJsonObject aria2c::controlStructure()
{
	QJsonObject oo ;

	oo.insert( "Connector","&&" ) ;

	oo.insert( "lhs",utility::QJsonObj( "startsWith","[#" ) ) ;

	oo.insert( "rhs",utility::QJsonObj( "contains","CN:" ) ) ;

	return oo ;
}

QJsonObject aria2c::set( QJsonObject obj,const QJsonObject& )
{
	obj.insert( "AutoUpdate",true ) ;

	obj.insert( "Version",1 ) ;

	obj.insert( "ShowListTableBoundary",QJsonObject() ) ;

	obj.insert( "DefaultListCmdOptions",QJsonArray() ) ;

	if( utility::platformIsWindows() || utility::platformisFlatPak() ){

		obj.insert( "DownloadUrl","https://api.github.com/repos/motrixapp/aria2/releases/latest" ) ;
	}

	obj.insert( "Name","aria2c" ) ;

	obj.insert( "CookieArgument","" ) ;

	obj.insert( "DefaultDownLoadCmdOptions",QJsonArray() ) ;

	auto line = "                                                                               " ;

	obj.insert( "SkipLineWithText",utility::QJsonArrayJoin( line ) ) ;

	QString name = "aria2c" ;

	utility::addJsonCmd json( obj ) ;

	json.add( "Generic",{ { "x86",name,{ "stdbuf","-o","L",name } },
			      { "amd64",name,{ "stdbuf","-o","L",name } } } ) ;

	auto exe = name + ".exe" ;

	json.add( "Windows",{ { "x86",exe },{ "amd64",exe, } } ) ;

	json.done() ;

	obj.insert( "RemoveText",QJsonArray() ) ;

	obj.insert( "SplitLinesBy",utility::QJsonArrayJoin( "\n","\r" ) ) ;

	obj.insert( "PlayListIdArguments",QJsonArray() ) ;

	obj.insert( "RequiredMinimumVersionOfMediaDownloader","2.2.0" ) ;

	obj.insert( "PlaylistItemsArgument","" ) ;

	obj.insert( "ControlJsonStructure",aria2c::controlStructure() ) ;

	obj.insert( "VersionArgument","--version" ) ;

	obj.insert( "OptionsArgument","" ) ;

	obj.insert( "BackendPath",utility::stringConstants::defaultPath() ) ;

	obj.insert( "VersionStringLine",0 ) ;

	obj.insert( "VersionStringPosition",2 ) ;

	obj.insert( "BatchFileArgument","" ) ;

	obj.insert( "CanDownloadPlaylist",false ) ;

	obj.insert( "LikeYoutubeDl",false ) ;

	obj.insert( "ReplaceOutputWithProgressReport",false ) ;

	return obj ;
}

void aria2c::init( Logger& logger,const engines::enginePaths& enginePath )
{
	auto m = enginePath.enginePath( "aria2c.json" ) ;

	if( QFile::exists( m ) ){

		QFile file( m ) ;

		if( file.open( QIODevice::ReadOnly ) ){

			auto s = QJsonDocument::fromJson( file.readAll() ).object() ;

			file.close() ;

			auto version = s.value( "Version" ).toInt() ;

			if( version < 1 ){

				QFile::remove( m ) ;
			}
		}
	}

	if( !QFile::exists( m ) ){

		QJsonObject obj ;

		obj.insert( "Name","aria2c" ) ;
		obj.insert( "Version",1 ) ;

		engines::file( m,logger ).write( obj ) ;
	}
}

bool aria2c::foundNetworkUrl( const QString& e )
{
	utility::CPU cpu ;

	if( utility::platformIsWindows() ){

		if( cpu.x86_32() ){

			return e.endsWith( "win32-ia32.zip" ) ;
		}else{
			return e.endsWith( "win32-x64.zip" ) ;
		}

	}else if( utility::platformisFlatPak() ){

		if( cpu.aarch64() ){

			return e.endsWith( "-linux-arm64.tar.gz" ) ;

		}else if( cpu.x86_64()){

			return e.endsWith( "-linux-x64.tar.gz" ) ;
		}
	}

	return false ;
}

QByteArray& aria2c::trimProgressLine( QByteArray& e )
{
	if( e.endsWith( ']' ) ){

		e.truncate( e.size() - 1 ) ;
	}

	return e ;
}

aria2c::~aria2c()
{
}

aria2c::aria2c( const engines& engines,const engines::engine& engine,QJsonObject& ) :
	engines::engine::baseEngine( engines.Settings(),engine,engines.processEnvironment() ),
	m_engines( engines )
{
}

void aria2c::updateVersionString( QString& e )
{
	e.replace( "-motrix","" ) ;
}

bool aria2c::meetCondition( const engines::engine&,const QByteArray& e )
{
	return e.startsWith( "[DL:" ) || e.startsWith( "[#" ) ;
}

class aria2cFilter : public engines::engine::baseEngine::filterOutPut
{
public:
	aria2cFilter( const engines::engine& engine ) : m_engine( engine )
	{
	}
	engines::engine::baseEngine::filterOutPut::result
	formatOutput( const filterOutPut::args& args ) const override
	{
		auto skipCondition = []( const engines::engine&,const QByteArray& ){

			return false ;
		} ;
		return { args.outPut,m_engine,{ aria2c::meetCondition,skipCondition } } ;
	}
	bool meetCondition( const filterOutPut::args& args ) const override
	{
		return aria2c::meetCondition( m_engine,args.outPut ) ;
	}
	const engines::engine& engine() const override
	{
		return m_engine ;
	}
private:
	const engines::engine& m_engine ;
} ;

engines::engine::baseEngine::FilterOutPut aria2c::filterOutput( int )
{
	const engines::engine& engine = engines::engine::baseEngine::engine() ;

	return { util::types::type_identity< aria2cFilter >(),engine } ;
}

engines::engine::baseEngine::DataFilter aria2c::Filter( int id )
{
	auto& s = engines::engine::baseEngine::Settings() ;
	const auto& engine = engines::engine::baseEngine::engine() ;

	return { util::types::type_identity< aria2c::aria2c_dlFilter >(),s,engine,id } ;
}

QString aria2c::updateTextOnCompleteDownlod( const QString& uiText,
					     const QString& bkText,
					     const QString& dopts,
					     const QString& tabName,
					     const finishedState& f )
{
	if( f.success() ){

		auto m = engines::engine::baseEngine::processCompleteStateText( f ) ;
		auto e = engines::engine::baseEngine::timer::stringElapsedTime( f.duration() ) ;

		return m + ", " + e + "\n" + uiText ;

	}else if( f.cancelled() ){

		return engines::engine::baseEngine::updateTextOnCompleteDownlod( uiText,bkText,dopts,tabName,f ) ;
	}else{
		using functions = engines::engine::baseEngine ;

		if( uiText.contains( "Unrecognized URI or unsupported protocol" ) ){

			return functions::errorString( f,functions::errors::unknownUrl,bkText ) ;

		}else if( uiText.contains( "failed:No address returned" ) ){

			return functions::errorString( f,functions::errors::noNetwork,bkText ) ;
		}else{
			auto m = engines::engine::baseEngine::processCompleteStateText( f ) ;
			return m + "\n" + bkText ;
		}
	}
}

void aria2c::updateDownLoadCmdOptions( const engines::engine::baseEngine::updateOpts& e,
				       bool s,
				       const QStringList& extraOpts )
{
	engines::engine::baseEngine::updateDownLoadCmdOptions( e,s,extraOpts ) ;

	bool hasDir = false ;

	for( const auto& opt : e.ourOptions ){

		if( opt == "-d" || opt == "--dir" || opt.startsWith( "--dir=" ) ){

			hasDir = true ;
			break ;
		}
	}

	if( !hasDir ){

		e.ourOptions.append( "-d" ) ;
		e.ourOptions.append( m_engines.Settings().downloadFolder() ) ;
	}
}

aria2c::aria2c_dlFilter::aria2c_dlFilter( settings&,const engines::engine& engine,int id ) :
	engines::engine::baseEngine::filter( engine,id ),
	m_processId( id )
{
	Q_UNUSED( m_processId )
}

const QByteArray& aria2c::aria2c_dlFilter::operator()( Logger::Data& s )
{
	const auto data = s.toStringList() ;

	for( const auto& m : data ){

		const auto& e = m.data() ;

		auto b = e.indexOf( "filename%3D" ) ;

		if( b != -1 ){

			auto r = e.mid( b + 11 ) ;

			b = r.indexOf( "&" ) ;

			auto raw = ( b != -1 ) ? r.mid( 0,b ) : r ;
			auto decoded = QUrl::fromPercentEncoding( raw ).toUtf8().trimmed() ;

			if( !decoded.isEmpty() ){

				m_fileName = decoded ;

				s.addFileName( m_fileName ) ;
			}
		}
		if( e.contains( " Download complete: " ) ){

			auto completed = e.mid( e.indexOf( " Download complete: " ) + 20 ).trimmed() ;

			if( !completed.isEmpty() ){

				m_fileName = completed ;

				s.addFileName( m_fileName ) ;
			}

		}else if( e.contains( "Unrecognized URI or unsupported protocol" ) ){

			m_tmp = "Unrecognized URI or unsupported protocol" ;
			return m_tmp ;

		}else if( e.contains( "failed:No address returned" ) ){

			m_tmp = "failed:No address returned" ;
			return m_tmp ;
		}
	}

	if( s.lastLineIsProgressLine() ){

		const auto& mm = s.lastText() ;

		auto w = mm.indexOf( ' ' ) ;

		if( w != -1 ){

			for( ; w < mm.size() ; w++ ){

				if( mm[ w ] != ' ' ){

					break ;
				}
			}
		}else{
			w = 0 ;
		}

		m_tmp = mm.mid( w ) ;

		aria2c::trimProgressLine( m_tmp ) ;

		if( !m_fileName.isEmpty() ){

			m_tmp = m_fileName + "\n" + m_tmp ;
		}

		return m_tmp ;
	}

	if( m_fileName.isEmpty() ){

		if( s.doneDownloading() ){

			if( data.size() ){

				auto url = this->url( data[ 0 ] ) ;

				auto fileName = this->fileName( url ) ;

				if( fileName.isEmpty() ){

					if( !url.isEmpty() ){

						m_fileName = url ;

						return m_fileName ;
					}
				}else{
					m_fileName = fileName ;

					s.addFileName( m_fileName ) ;

					return m_fileName ;
				}
			}

			m_tmp.clear() ;

			return m_tmp ;
		}else{
			return m_preProcessing.text() ;
		}
	}else{
		return m_fileName ;
	}
}

QByteArray aria2c::aria2c_dlFilter::url( const QByteArray& m )
{
	auto s = m.lastIndexOf( " " ) ;

	if( s == -1 ){

		return {} ;
	}else{
		auto e = m.mid( s + 1 ).mid( 1 ) ;

		e.chop( 1 ) ;

		return e ;
	}
}

QByteArray aria2c::aria2c_dlFilter::fileName( const QByteArray& m )
{
	auto s = m.lastIndexOf( "/" ) ;

	if( s == -1 ){

		return {} ;
	}else{
		auto e = m.mid( s + 1 ) ;

		if( e.endsWith( '"' ) ){

			e.chop( 1 ) ;
		}

		if( e.contains( "." ) ){

			return e ;
		}else{
			return {} ;
		}
	}
}

aria2c::aria2c_dlFilter::~aria2c_dlFilter()
{
}
