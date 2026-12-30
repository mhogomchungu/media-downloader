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

#include "quickjs_ng.h"

utility::addJsonCmd::entry::args quickjs_ng::entryCmd( const QString& e )
{
	utility::addJsonCmd::entry::args data ;

	if( e == "Windows" ){

		if( utility::platformIsAncientWindows() ){

			data.emplace_back( "x86",quickjs_ng::win32ExeName() ) ;
			/*
			 * We use a 32 bit version for now because 64 bit version has a problem
			 * and it hangs on windows 7 and assumed also to hang on windows 8.
			 */
			data.emplace_back( "amd64",quickjs_ng::win32ExeName() ) ;
		}else{
			data.emplace_back( "x86",quickjs_ng::win32ExeName() ) ;
			data.emplace_back( "amd64",quickjs_ng::win64ExeName() ) ;
		}

	}else if( e == "MacOS" ){

		data.emplace_back( "x86","qjs-darwin" ) ;
		data.emplace_back( "aarch64","qjs-darwin" ) ;
		data.emplace_back( "amd64","qjs-darwin" ) ;
	}else{
		data.emplace_back( "x86","qjs-linux-x86" ) ;
		data.emplace_back( "aarch64","qjs-linux-aarch64" ) ;
		data.emplace_back( "amd64","qjs-linux-x86_64" ) ;
	}

	return data ;
}

void quickjs_ng::init( QJsonObject& mainObj,const engines::enginePaths& enginePath )
{
	auto m = enginePath.enginePath( "quickjs_ng.json" ) ;

	if( QFile::exists( m ) ){

		QFile::remove( m ) ;
	}

	utility::addJsonCmd json( mainObj ) ;

	json.add( "Generic",quickjs_ng::entryCmd ) ;

	json.add( "Windows",quickjs_ng::entryCmd ) ;

	json.add( "MacOS",quickjs_ng::entryCmd ) ;

	json.done() ;

	mainObj.insert( "UpdatableSupportingEngine",true ) ;

	mainObj.insert( "Version","1" ) ;

	mainObj.insert( "DownloadUrl","https://api.github.com/repos/quickjs-ng/quickjs/releases/latest" ) ;

	mainObj.insert( "DownloadUrlWin7","https://api.github.com/repos/quickjs-ng/quickjs/releases/latest" ) ;

	mainObj.insert( "AutoUpdate",true ) ;

	mainObj.insert( "Name","quickjs-ng" ) ;

	mainObj.insert( "VersionArgument","--version" ) ;

	mainObj.insert( "BackendPath",utility::stringConstants::defaultPath() ) ;

	mainObj.insert( "VersionStringLine",0 ) ;

	mainObj.insert( "VersionStringPosition",0 ) ;

	mainObj.insert( "LikeYoutubeDl",false ) ;
}

void quickjs_ng::remove( Logger&,const engines::enginePaths& )
{
}

QString quickjs_ng::parseVersionInfo( const utils::qprocess::outPut& e )
{
	if( !e.success() || e.stdOut.isEmpty() ){

		return {} ;
	}

	const auto s = util::split( e.stdOut,'\n' ) ;

	for( const auto& it : s ){

		if( it.startsWith( "QuickJS-ng" ) ){

			const auto m = util::split( it,' ' ) ;

			if( !m.isEmpty() ){

				return m[ m.size() - 1 ].trimmed() ;
			}
		}
	}

	if( s.size() == 1 ){

		return s[ 0 ].trimmed() ;
	}

	return {} ;
}

bool quickjs_ng::foundNetworkUrl( const QString& s )
{
	if( utility::platformIsWindows() ){

		utility::CPU cpu ;

		if( utility::platformIsAncientWindows() ){

			if( cpu.x86_64() ){
				/*
				 * We use a 32 bit version for now because 64 bit version has a problem
				 * and it hangs on windows 7 and assumed also to hang on windows 8.
				 */
				return quickjs_ng::win32ExeName() == s ;

			}else if( cpu.x86_32() ){

				return quickjs_ng::win32ExeName() == s ;
			}else{
				//cpu.aarch64() is not supported on windows and we shouldnt get here

				return quickjs_ng::win32ExeName() == s ;
			}
		}else{
			if( cpu.x86_64() ){

				return quickjs_ng::win64ExeName() == s ;

			}else if( cpu.x86_32() ){

				return quickjs_ng::win32ExeName() == s ;
			}else{
				//cpu.aarch64() is not supported on windows and we shouldnt get here

				return quickjs_ng::win32ExeName() == s ;
			}
		}
	}else{
		return this->engine().commandName() == s ;
	}
}

engines::engine::jsRuntimeInstalled::engine quickjs_ng::jsRuntime()
{
	utility::CPU cpu ;

	if( utility::platformIsWindows() ){

		if( utility::platformIsAncientWindows() ){

			if( cpu.x86_64() ){
				/*
				 * We use a 32 bit version for now because 64 bit version has a problem
				 * and it hangs on windows 7 and assumed also to hang on windows 8.
				 */
				return { "quickjs",quickjs_ng::win32ExeName() } ;

			}else if( cpu.x86_32() ){

				return { "quickjs",quickjs_ng::win32ExeName() } ;
			}else{
				//cpu.aarch64() is not supported on windows and we shouldnt get here

				return { "quickjs",quickjs_ng::win32ExeName() } ;
			}
		}else{
			if( cpu.x86_64() ){

				return { "quickjs",quickjs_ng::win64ExeName() } ;

			}else if( cpu.x86_32() ){

				return { "quickjs",quickjs_ng::win32ExeName() } ;
			}else{
				//cpu.aarch64() is not supported on windows and we shouldnt get here

				return { "quickjs",quickjs_ng::win32ExeName() } ;
			}
		}

	}else if( utility::platformIsOSX() ){

		return { "quickjs","qjs-darwin" } ;
	}else{
		if( cpu.x86_64() ){

			return { "quickjs","qjs-linux-x86_64" } ;

		}else if( cpu.aarch64() ){

			return { "quickjs","qjs-linux-aarch64" } ;
		}else{
			return { "quickjs","qjs-linux-x86" } ;
		}
	}
}

quickjs_ng::~quickjs_ng()
{
}

quickjs_ng::quickjs_ng( const engines& e,const engines::engine& s,QJsonObject& ) :
	engines::engine::baseEngine( e.Settings(),s,e.processEnvironment() )
{
}

utils::misc::string quickjs_ng::win32ExeName()
{
	/*
	 * Old supported version of gcc requires these braces
	 */
	return { "qjs-windows-x86.exe" } ;
}

utils::misc::string quickjs_ng::win64ExeName()
{
	/*
	 * Old supported version of gcc requires these braces
	 */
	return { "qjs-windows-x86_64.exe" } ;
}
