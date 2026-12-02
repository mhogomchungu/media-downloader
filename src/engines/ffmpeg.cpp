/*
 *
 *  Copyright (c) 2026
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

#include "ffmpeg.h"

#include <QDir>

QString ffmpeg::m_modernWindows = "ffmpeg-n9.0-win64-gpl-shared.zip" ;
QString ffmpeg::m_win7          = "ffmpeg-n8.1-win32-gpl-shared-win7.zip" ;
QString ffmpeg::m_other         = "ffmpeg-n8.1-win32-gpl-shared.zip" ;

QString ffmpeg::fileName()
{	
	if( utility::platformIsModernWindows() ){

		return ffmpeg::m_modernWindows ;

	}else if( utility::platformIsWindows7() ){

		return ffmpeg::m_win7 ;
	}else{
		return ffmpeg::m_other ;
	}
}

bool ffmpeg::wrongFolderVersion( const QString& s )
{
	if( s.startsWith( "ffmpeg" ) ){

		if( utils::misc::containsAny( s,ffmpeg::m_modernWindows,ffmpeg::m_win7,ffmpeg::m_other ) ){

			return false ;
		}else{
			return true ;
		}
	}else{
		return false ;
	}
}

QString ffmpeg::longVersionString()
{
	if( utility::platformIsModernWindows() ){

		return "n9.0.2-3-ga5923073bf-20260920" ;
	}else{
		return "n8.1.0-g189d0b83b2-20250915" ;
	}
}

QString ffmpeg::randomString()
{
	static auto m = utility::simpleRandomNumber() ;

	m++ ;

	return QString::number( m ) ;
}

QString ffmpeg::shortVersionString()
{
	auto m = util::split( ffmpeg::longVersionString(),"-" ) ;

	return m[ 0 ].replace( "n","" ) ;
}

QString ffmpeg::folderName()
{
	auto m = ffmpeg::archiveExtension() ;

	return ffmpeg::fileName().replace( m,"" ) ;
}

utility::addJsonCmd::entry::args ffmpeg::entryCmd( const QString& e )
{
	utility::addJsonCmd::entry::args data ;

	if( e == "Windows" ){

		data.emplace_back( "amd64","ffmpeg.exe" ) ;
	}

	return data ;
}

void ffmpeg::init( QJsonObject& obj,const engines::enginePaths& enginePath )
{
	auto m = enginePath.enginePath( "ffmpeg.json" ) ;

	if( QFile::exists( m ) ){

		QFile::remove( m ) ;
	}

	obj.insert( "VersionArgument","-version" ) ;
	obj.insert( "VersionStringLine",0 ) ;
	obj.insert( "VersionStringPosition",2 ) ;
	obj.insert( "Version","1" ) ;

	if( utility::platformIsWindows() ){

		ffmpeg::checkUpdatedVersion( enginePath ) ;

		utility::addJsonCmd( obj ).add( "Windows",ffmpeg::entryCmd ).done() ;

		obj.insert( "ArchiveContainsFolder",true ) ;

		obj.insert( "DownloadUrl","https://api.github.com/repos/mhogomchungu/packages/releases/latest" ) ;

		obj.insert( "AutoUpdate",true ) ;

		obj.insert( "UpdatableSupportingEngine",true ) ;

	}
}

void ffmpeg::remove( Logger&,const engines::enginePaths& )
{
}

void ffmpeg::updateVersionString( QString& m )
{
	if( m == ffmpeg::longVersionString() || m == "N-121066-g189d0b83b2-20250915" ){

		m = ffmpeg::shortVersionString() ;

	}
}

ffmpeg::~ffmpeg()
{
}

QString ffmpeg::updateCmdPath( const QString& e )
{
	return e + "/" + ffmpeg::folderName() + "/bin/ffmpeg.exe" ;
}

bool ffmpeg::foundNetworkUrl( const QString& e )
{
	return e == ffmpeg::fileName() ;
}

QString ffmpeg::urlFileName( const QString& )
{
	return ffmpeg::fileName() ;
}

engines::metadata ffmpeg::parseJsonDataFromGitHub( const QJsonDocument& doc )
{
	return engines::engine::baseEngine::parseJsonDataFromGitHub( doc ) ;
}

engines::engine::baseEngine::onlineVersion ffmpeg::versionInfoFromGithub( const QByteArray& )
{
	auto a = ffmpeg::shortVersionString() ;
	return { a,a } ;
}

engines::engine::baseEngine::renameArchiveFolderStatus
ffmpeg::renameArchiveFolder( const QString& archivePath,const QString& binPath )
{
	auto m = ffmpeg::archiveExtension() ;

	auto oldPath = binPath + "/" + QFileInfo( archivePath ).fileName().replace( m,"" ) ;
	auto newPath = binPath + "/" + this->folderName() ;

	QString s ;

	if( oldPath != newPath ){

		s = utility::rename( oldPath,newPath ) ;
	}

	return { oldPath,newPath,s } ;
}

ffmpeg::ffmpeg( const engines& e,const engines::engine& s,QJsonObject& ) :
	engines::engine::baseEngine( e.Settings(),s,e.processEnvironment() )
{
}

void ffmpeg::checkUpdatedVersion( const engines::enginePaths& enginePath )
{
	const auto e = utility::dirEntries( enginePath.binPath() ) ;

	for( const auto& it : e ){

		if( ffmpeg::wrongFolderVersion( it ) ){

			class meaw
			{
			public:
				meaw( const QString& p ) :
					m_randomString( ffmpeg::randomString() ),m_path( p )
				{
				}
				void fg()
				{
				}
				void bg()
				{
					ffmpeg::deleteFolder( m_path,m_randomString ) ;
				}
			private:
				QString m_randomString ;
				QString m_path ;
			} ;

			utils::qthread::run( meaw( enginePath.binPath() + "/" + it ) ) ;
		}
	}
}

void ffmpeg::deleteFolder( const QString& path,const QString& randomString )
{
	auto m = path + "-" + randomString ;

	QDir dir ;

	for( int i = 0 ; i < 5 ; i++ ){

		if( dir.rename( path,m ) ){

			dir.setPath( m ) ;

			dir.removeRecursively() ;

			break ;
		}else{
			QThread::currentThread()->sleep( 1 ) ;
		}
	}
}

QString ffmpeg::archiveExtension()
{
	return ".zip" ;
}
