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

#include "../engines.h"
#include "../settings.h"
#include "../utility.h"

class ffmpeg : public engines::engine::baseEngine
{
public:
	static void init( QJsonObject&,const engines::enginePaths& enginePath ) ;
	static void remove( Logger& logger,const engines::enginePaths& enginePath ) ;
	static QString folderName() ;
	~ffmpeg() override ;
	QString updateCmdPath( const QString& ) override ;
	bool foundNetworkUrl( const QString& s ) override ;
	QString urlFileName( const QString& ) override ;
	void updateVersionString( QString& ) override ;
	engines::metadata parseJsonDataFromGitHub( const QJsonDocument& ) override ;
	engines::engine::baseEngine::onlineVersion versionInfoFromGithub( const QByteArray& ) override ;
	renameArchiveFolderStatus renameArchiveFolder( const QString&,const QString& ) override ;
	ffmpeg( const engines&,const engines::engine&,QJsonObject& ) ;
private:
	static void checkUpdatedVersion( const engines::enginePaths& enginePath ) ;
	static void deleteFolder( const QString&,const QString& ) ;
	static QString archiveExtension() ;
	static QString fileName() ;
	static QString shortVersionString() ;
	static QString longVersionString() ;
	static QString randomString() ;
	static bool wrongFolderVersion( const QString& ) ;
	static utility::addJsonCmd::entry::args entryCmd( const QString& ) ;
	static QString m_modernWindows ;
	static QString m_win7 ;
	static QString m_other ;
};
