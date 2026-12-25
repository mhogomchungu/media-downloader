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

/*
 * Deno does not work as expected in flatpak because the application starts with cwd not set.
 * We set it to a path that is always available before calling deno.
 */

#include <iostream>
#include <QCoreApplication>
#include <QStringList>
#include <QString>
#include <QProcess>
#include <QStandardPaths>
#include <QDir>
#include <QFile>

static QString appPath()
{
	auto m = QFile::decodeName( qgetenv( "MediaDownloaderAppDataPath" ) ) ;

	if( !m.isEmpty() && QDir().mkpath( m ) ){

		return m ;
	}

	auto s = QStandardPaths::standardLocations( QStandardPaths::AppDataLocation ) ;

	if( s.isEmpty() ){

		//Trouble ahead, home path is expected to not be present.
		return QDir::homePath() + "/.local/share/media-downloader" ;
	}else{
		return s.first() + "/media-downloader" ;
	}
}

static QString denoPath( const QString& basePath )
{
	return basePath + "/bin/deno" ;
}

static QString tmpPath( const QString& basePath )
{
	return basePath + "/tmp" ;
}

int main( int argc,char * argv[] )
{
	/*
	 * This has to be before QCoreApplication. media-downloader.exe has it before and we do
	 * the same to make sure both executables end up with the same path value.
	 *
	 * The reason to have it before QCoreApplication instance is because the instance can
	 * change it based on options it is given.
	 */
	const auto basePath = QDir( appPath() ).absolutePath() ;

	QCoreApplication app( argc,argv ) ;

	const auto args = app.arguments().mid( 1 ) ;
	const auto tmp = tmpPath( basePath ) ;

	if( !QDir().mkpath( tmp ) ){

		std::cerr << "Failed to create working directory " << tmp.toStdString() << '\n' ;
		return 1 ;
	}

	QProcess deno ;

	deno.setWorkingDirectory( tmp ) ;
	deno.setProcessChannelMode( QProcess::ForwardedChannels ) ;
	deno.setInputChannelMode( QProcess::ForwardedInputChannel ) ;

	deno.start( denoPath( basePath ),args ) ;

	if( !deno.waitForStarted( -1 ) ){

		std::cerr << deno.errorString().toStdString() << '\n' ;
		return 1 ;
	}

	if( !deno.waitForFinished( -1 ) && deno.state() != QProcess::NotRunning ){

		std::cerr << deno.errorString().toStdString() << '\n' ;
		return 1 ;
	}

	return deno.exitStatus() == QProcess::NormalExit ? deno.exitCode() : 1 ;
}
