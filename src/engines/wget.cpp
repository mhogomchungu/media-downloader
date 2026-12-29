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

#include "wget.h"
#include "../utility.h"
#include <QDir>

const char * wget::testData()
{
	return R"R(--2022-10-05 11:56:40--  https://github.com/mhogomchungu/sirikali/releases/download/1.5.0/SiriKali-1.5.0.setup.exe
Resolving github.com (github.com)... 140.82.121.3
Connecting to github.com (github.com)|140.82.121.3|:443... connected.
HTTP request sent, awaiting response... 302 Found
Location: https://objects.githubusercontent.com/github-production-release-asset-2e65be/65425538/6cb063b1-2305-4976-8e9c-5c80d3bcf3d6?X-Amz-Algorithm=AWS4-HMAC-SHA256&X-Amz-Credential=AKIAIWNJYAX4CSVEH53A%2F20221005%2Fus-east-1%2Fs3%2Faws4_request&X-Amz-Date=20221005T085725Z&X-Amz-Expires=300&X-Amz-Signature=864c663c14e313927c42dae49a60622869b1b3067f41d93f6773aedf79f18fed&X-Amz-SignedHeaders=host&actor_id=0&key_id=0&repo_id=65425538&response-content-disposition=attachment%3B%20filename%3DSiriKali-1.5.0.setup.exe&response-content-type=application%2Foctet-stream [following]
--2022-10-05 11:56:45--  https://objects.githubusercontent.com/github-production-release-asset-2e65be/65425538/6cb063b1-2305-4976-8e9c-5c80d3bcf3d6?X-Amz-Algorithm=AWS4-HMAC-SHA256&X-Amz-Credential=AKIAIWNJYAX4CSVEH53A%2F20221005%2Fus-east-1%2Fs3%2Faws4_request&X-Amz-Date=20221005T085725Z&X-Amz-Expires=300&X-Amz-Signature=864c663c14e313927c42dae49a60622869b1b3067f41d93f6773aedf79f18fed&X-Amz-SignedHeaders=host&actor_id=0&key_id=0&repo_id=65425538&response-content-disposition=attachment%3B%20filename%3DSiriKali-1.5.0.setup.exe&response-content-type=application%2Foctet-stream
Resolving objects.githubusercontent.com (objects.githubusercontent.com)... 185.199.111.133, 185.199.108.133, 185.199.109.133, ...
Connecting to objects.githubusercontent.com (objects.githubusercontent.com)|185.199.111.133|:443... connected.
HTTP request sent, awaiting response... 200 OK
Length: 12486371 (12M) [application/octet-stream]
Saving to: ‘SiriKali-1.5.0.setup.exe’


SiriKali-1.5.0.setu   0%[                    ]       0  --.-KB/s
SiriKali-1.5.0.setu   0%[                    ]  71.39K   316KB/s
SiriKali-1.5.0.setu   1%[                    ] 231.39K   529KB/s
SiriKali-1.5.0.setu   3%[                    ] 407.39K   630KB/s
SiriKali-1.5.0.setu   4%[                    ] 583.39K   688KB/s
SiriKali-1.5.0.setu   5%[>                   ] 705.20K   629KB/s
SiriKali-1.5.0.setu   7%[>                   ] 945.20K   710KB/s
SiriKali-1.5.0.setu   9%[>                   ]   1.09M   730KB/s
SiriKali-1.5.0.setu  10%[=>                  ]   1.28M   756KB/s
SiriKali-1.5.0.setu  12%[=>                  ]   1.47M   778KB/s
SiriKali-1.5.0.setu  14%[=>                  ]   1.69M   807KB/s
SiriKali-1.5.0.setu  15%[==>                 ]   1.80M   722KB/s
SiriKali-1.5.0.setu  17%[==>                 ]   2.12M   789KB/s
SiriKali-1.5.0.setu  19%[==>                 ]   2.34M   808KB/s
SiriKali-1.5.0.setu  20%[===>                ]   2.49M   805KB/s    eta 12s
SiriKali-1.5.0.setu  23%[===>                ]   2.75M   833KB/s    eta 12s
SiriKali-1.5.0.setu  24%[===>                ]   2.92M   848KB/s    eta 12s
SiriKali-1.5.0.setu  25%[====>               ]   3.08M   857KB/s    eta 12s
SiriKali-1.5.0.setu  27%[====>               ]   3.29M   866KB/s    eta 12s
SiriKali-1.5.0.setu  29%[====>               ]   3.53M   889KB/s    eta 10s
SiriKali-1.5.0.setu  31%[=====>              ]   3.78M   940KB/s    eta 10s
SiriKali-1.5.0.setu  33%[=====>              ]   3.96M   928KB/s    eta 10s
SiriKali-1.5.0.setu  34%[=====>              ]   4.06M   896KB/s    eta 10s
SiriKali-1.5.0.setu  34%[=====>              ]   4.10M   841KB/s    eta 10s
SiriKali-1.5.0.setu  34%[=====>              ]   4.11M   709KB/s    eta 11s
SiriKali-1.5.0.setu  35%[======>             ]   4.25M   690KB/s    eta 11s
SiriKali-1.5.0.setu  36%[======>             ]   4.30M   548KB/s    eta 12s
SiriKali-1.5.0.setu  36%[======>             ]   4.33M   555KB/s    eta 12s
SiriKali-1.5.0.setu  36%[======>             ]   4.39M   472KB/s    eta 12s
SiriKali-1.5.0.setu  38%[======>             ]   4.56M   468KB/s    eta 12s
SiriKali-1.5.0.setu  38%[======>             ]   4.61M   441KB/s    eta 13s
SiriKali-1.5.0.setu  39%[======>             ]   4.67M   405KB/s    eta 13s
SiriKali-1.5.0.setu  39%[======>             ]   4.73M   339KB/s    eta 14s
SiriKali-1.5.0.setu  40%[=======>            ]   4.86M   335KB/s    eta 14s
SiriKali-1.5.0.setu  42%[=======>            ]   5.07M   340KB/s    eta 14s
SiriKali-1.5.0.setu  43%[=======>            ]   5.19M   326KB/s    eta 14s
SiriKali-1.5.0.setu  44%[=======>            ]   5.31M   318KB/s    eta 14s
SiriKali-1.5.0.setu  45%[========>           ]   5.45M   285KB/s    eta 12s
SiriKali-1.5.0.setu  47%[========>           ]   5.65M   299KB/s    eta 12s
SiriKali-1.5.0.setu  49%[========>           ]   5.86M   328KB/s    eta 12s
SiriKali-1.5.0.setu  51%[=========>          ]   6.08M   401KB/s    eta 12s
SiriKali-1.5.0.setu  51%[=========>          ]   6.19M   395KB/s    eta 12s
SiriKali-1.5.0.setu  52%[=========>          ]   6.28M   499KB/s    eta 10s
SiriKali-1.5.0.setu  53%[=========>          ]   6.39M   511KB/s    eta 10s
SiriKali-1.5.0.setu  54%[=========>          ]   6.51M   531KB/s    eta 10s
SiriKali-1.5.0.setu  55%[==========>         ]   6.62M   529KB/s    eta 10s
SiriKali-1.5.0.setu  56%[==========>         ]   6.73M   546KB/s    eta 10s
SiriKali-1.5.0.setu  57%[==========>         ]   6.84M   551KB/s    eta 9s
SiriKali-1.5.0.setu  58%[==========>         ]   7.01M   678KB/s    eta 9s
SiriKali-1.5.0.setu  60%[===========>        ]   7.17M   669KB/s    eta 9s
SiriKali-1.5.0.setu  61%[===========>        ]   7.36M   692KB/s    eta 9s
SiriKali-1.5.0.setu  63%[===========>        ]   7.51M   674KB/s    eta 9s
SiriKali-1.5.0.setu  65%[============>       ]   7.85M   743KB/s    eta 7s
SiriKali-1.5.0.setu  67%[============>       ]   8.07M   748KB/s    eta 7s
SiriKali-1.5.0.setu  68%[============>       ]   8.21M   709KB/s    eta 7s
SiriKali-1.5.0.setu  70%[=============>      ]   8.41M   713KB/s    eta 7s
SiriKali-1.5.0.setu  72%[=============>      ]   8.65M   746KB/s    eta 7s
SiriKali-1.5.0.setu  74%[=============>      ]   8.81M   781KB/s    eta 5s
SiriKali-1.5.0.setu  75%[==============>     ]   8.94M   784KB/s    eta 5s
SiriKali-1.5.0.setu  76%[==============>     ]   9.06M   774KB/s    eta 5s
SiriKali-1.5.0.setu  76%[==============>     ]   9.15M   778KB/s    eta 5s
SiriKali-1.5.0.setu  78%[==============>     ]   9.29M   784KB/s    eta 5s
SiriKali-1.5.0.setu  78%[==============>     ]   9.40M   784KB/s    eta 4s
SiriKali-1.5.0.setu  80%[===============>    ]   9.56M   782KB/s    eta 4s
SiriKali-1.5.0.setu  81%[===============>    ]   9.76M   801KB/s    eta 4s
SiriKali-1.5.0.setu  84%[===============>    ]  10.07M   832KB/s    eta 4s
SiriKali-1.5.0.setu  85%[================>   ]  10.23M   827KB/s    eta 4s
SiriKali-1.5.0.setu  88%[================>   ]  10.49M   836KB/s    eta 2s
SiriKali-1.5.0.setu  89%[================>   ]  10.67M   834KB/s    eta 2s
SiriKali-1.5.0.setu  91%[=================>  ]  10.90M   848KB/s    eta 2s
SiriKali-1.5.0.setu  92%[=================>  ]  11.03M   840KB/s    eta 2s
SiriKali-1.5.0.setu  94%[=================>  ]  11.21M   837KB/s    eta 2s
SiriKali-1.5.0.setu  94%[=================>  ]  11.28M   784KB/s    eta 1s
SiriKali-1.5.0.setu  96%[==================> ]  11.45M   792KB/s    eta 1s
SiriKali-1.5.0.setu  97%[==================> ]  11.60M   803KB/s    eta 1s
SiriKali-1.5.0.setu  98%[==================> ]  11.74M   809KB/s    eta 1s
SiriKali-1.5.0.setu  99%[==================> ]  11.87M   818KB/s    eta 1s
SiriKali-1.5.0.setu 100%[===================>]  11.91M   826KB/s    in 19s

2022-10-05 11:57:06 (654 KB/s) - ‘SiriKali-1.5.0.setup.exe’ saved [12486371/12486371])R" ;
}

static QJsonObject createObj( QJsonObject obj )
{
	obj.insert( "AutoUpdate",true ) ;

	obj.insert( "ShowListTableBoundary",QJsonObject() ) ;

	obj.insert( "DefaultListCmdOptions",QJsonArray() ) ;

	obj.insert( "CookieArgument","" ) ;

	obj.insert( "DefaultDownLoadCmdOptions",utility::QJsonArrayJoin( "--progress=bar:force" ) ) ;

	obj.insert( "SkipLineWithText",QJsonArray() ) ;

	//obj.insert( "RemoveText",utility::QJsonArrayJoin( " " ) ) ;

	//obj.insert( "SplitLinesBy",utility::QJsonArrayJoin( "\r","\n" ) ) ;

	obj.insert( "PlayListIdArguments",QJsonArray() ) ;

	obj.insert( "RequiredMinimumVersionOfMediaDownloader","2.2.0" ) ;

	obj.insert( "PlaylistItemsArgument","" ) ;

	auto m = utility::QJsonArrayJoin( "%[","% [","<=>" ) ;

	obj.insert( "ControlJsonStructure",utility::QJsonObj( "lhs",utility::QJsonObj( "containsAny",m ) ) ) ;

	obj.insert( "VersionArgument","--version" ) ;

	obj.insert( "OptionsArgument","" ) ;

	obj.insert( "BackendPath",utility::stringConstants::defaultPath() ) ;

	obj.insert( "VersionStringLine",0 ) ;

	obj.insert( "VersionStringPosition",2 ) ;

	obj.insert( "BatchFileArgument","-i" ) ;

	obj.insert( "CanDownloadPlaylist",false ) ;

	obj.insert( "LikeYoutubeDl",false ) ;

	obj.insert( "ReplaceOutputWithProgressReport",false ) ;

	return obj ;
}

QJsonObject wget::version1( QJsonObject o,const QJsonObject& )
{
	auto obj = createObj( o ) ;

	utility::addJsonCmd json( obj ) ;

	json.add( "Generic",{ { "x86","wget" },{ "amd64","wget" } } ) ;

	json.add( "Windows",{ { "x86","wget.exe" },{ "amd64","wget.exe" } } ) ;

	json.done() ;

	obj.insert( "Name","wget" ) ;

	if( utility::platformIsWindows() ){

		obj.insert( "DownloadUrl","https://api.github.com/repos/mhogomchungu/packages/releases/latest" ) ;
	}else{
		obj.insert( "DownloadUrl","" ) ;
	}

	return obj ;
}

QJsonObject wget::version2( QJsonObject o,const QJsonObject& )
{
	auto obj = createObj( o ) ;

	utility::addJsonCmd json( obj ) ;

	json.add( "Generic",{ { "x86","wget2" },{ "amd64","wget2" } } ) ;

	json.add( "Windows",{ { "x86","wget2.exe" },{ "amd64","wget2.exe" } } ) ;

	json.done() ;

	obj.insert( "Name","wget2" ) ;

	if( utility::platformIsWindows() ){

		obj.insert( "DownloadUrl","https://api.github.com/repos/rockdaboot/wget2/releases/273457472" ) ;
	}else{
		obj.insert( "DownloadUrl","" ) ;
	}

	return obj ;
}

void wget::init( Logger& logger,const engines::enginePaths& enginePath )
{
	auto m = enginePath.enginePath( "wget.json" ) ;

	if( QFile::exists( m ) ){

		QFile::remove( m ) ;
	}

	if( utility::platformIsModernWindows() ){

		auto m = enginePath.enginePath( "wget2.json" ) ;

		if( !QFile::exists( m ) ){

			QJsonObject obj ;

			obj.insert( "Name","wget2" ) ;

			engines::file( m,logger ).write( obj ) ;
		}

	}else if( utility::platformIsWindows() || utility::platformisFlatPak() ){

		auto m = enginePath.enginePath( "wget1.json" ) ;

		if( !QFile::exists( m ) ){

			QJsonObject obj ;

			obj.insert( "Name","wget" ) ;

			engines::file( m,logger ).write( obj ) ;
		}
	}
}

wget::wget( const engines& e,const engines::engine& s,QJsonObject& ) :
	engines::engine::baseEngine( e.Settings(),s,e.processEnvironment() ),
	m_csi_regex( "\x1b\\[[0-9;]*[a-zA-Z]" )
{
}

void wget::updateDownLoadCmdOptions( const engines::engine::baseEngine::updateOpts& s,
				     bool e,
				     const QStringList& m )
{
	if( !s.ourOptions.contains( "--progress=bar:force" ) ){

		s.ourOptions.append( "--progress=bar:force" ) ;
	}

	engines::engine::baseEngine::updateDownLoadCmdOptions( s,e,m ) ;
}

engines::engine::baseEngine::DataFilter wget::Filter( int id )
{
	const auto& engine = engines::engine::baseEngine::engine() ;

	return { util::types::type_identity< wget::wgetFilter >(),engine,id,m_isWget2_legacy,m_isWget2 } ;
}

bool wget::foundNetworkUrl( const QString& s )
{
	if( utility::CPU().x86_32() ){

		return s == "wget_x32.exe" || s == "wget2.exe" ;
	}else{
		return s == "wget_x64.exe" || s == "wget2.exe" ;
	}
}

void wget::checkExePath( const QString& exe )
{
	if( !exe.isEmpty() ){

		auto m = QProcess::ProcessChannelMode::MergedChannels ;
		auto alive = m_alive ;

		utils::qprocess::run( exe,{ "--version" },m,[ this,alive ]( const utils::qprocess::outPut& r ){

			if( *alive ){

				this->setWgetVersion( r ) ;
			}
		} ) ;
	}
}

QString wget::updateCmdPath( const QString& e )
{
	this->checkExePath( e ) ;

	return engines::engine::baseEngine::updateCmdPath( e ) ;
}

void wget::setWgetVersion( const utils::qprocess::outPut& r )
{
	if( r.success() && !r.stdOut.isEmpty() ){

		auto m = util::split( r.stdOut,"\n" ) ;

		if( m.isEmpty() ){

			return ;
		}

		auto s = util::split( m[ 0 ]," " ) ;

		if( s.size() > 2 ){

			util::version ver = s[ 2 ] ;

			if( ver >= "2.0.0" && ver < "2.2.0" ){

				m_isWget2_legacy = true ;

			}else if( ver >= "2.2.0" ){

				m_isWget2 = true ;
			}
		}
	}
}

bool wget::skipCondition( const QByteArray& e )
{
	if( e.startsWith( "[Files: 1" ) ){

		return true ;
	}else{
		return engines::engine::baseEngine::skipCondition( e ) ;
	}
}

const QByteArray& wget::replaceUndesirableText( const QByteArray& data )
{
	if( this->wget2() ){

		m_tmp = data ;

		m_tmp.replace( "[Files: 0  Bytes: 0  []","" ) ;
		m_tmp.replace( "\x1b\x37","" ) ;
		m_tmp.replace( "\x1b\x38","" ) ;

		m_tmp = QString::fromUtf8( m_tmp ).replace( m_csi_regex,"" ).toUtf8() ;

		return m_tmp ;
	}

	return data ;
}

void wget::setProxySetting( engines::engine::baseEngine::optionsEnvironment&,QStringList& e,const QString& s )
{
	e.append( "-e" ) ;
	e.append( "use_proxy=yes" ) ;	

	if( s.contains( "@" ) ){

		auto m = engines::proxySettings( s ).networkProxy() ;

		QString scheme ;

		auto sep = s.indexOf( "://" ) ;

		if( sep != -1 ){

			scheme = s.mid( 0,sep + 3 ) ;
		}

		auto host = m.hostName() ;

		if( host.contains( ':' ) && !host.startsWith( '[' ) ){

			host = "[" + host + "]" ;
		}

		auto proxyAddr = scheme + host ;

		if( m.port() > 0 ){

			proxyAddr += ":" + QString::number( m.port() ) ;
		}

		e.append( "-e" ) ;
		e.append( "http_proxy=" + proxyAddr ) ;

		e.append( "-e" ) ;
		e.append( "https_proxy=" + proxyAddr ) ;

		e.append( "--proxy-user=" + m.user() ) ;
		e.append( "--proxy-password=" + m.password() ) ;
	}else{
		e.append( "-e" ) ;
		e.append( "http_proxy=" + s ) ;
		e.append( "-e" ) ;
		e.append( "https_proxy=" + s ) ;
	}
}

QString wget::updateTextOnCompleteDownlod( const QString& uiText,
					   const QString& bkText,
					   const QString& dopts,
					   const QString& tabName,
					   const finishedState& f )
{
	if( f.cancelled() ){

		return engines::engine::baseEngine::updateTextOnCompleteDownlod( bkText,dopts,tabName,f ) ;

	}else if( f.success() ){

		const auto& m = [ & ](){

			if( uiText.isEmpty() ){

				return bkText ;
			}else{
				return uiText ;
			}
		}() ;

		return engines::engine::baseEngine::updateTextOnCompleteDownlod( m,dopts,tabName,f ) ;
	}else{
		using functions = engines::engine::baseEngine ;

		if( uiText.contains( "failed: Temporary failure in name resolution" ) ){

			return functions::errorString( f,functions::errors::noNetwork,bkText ) ;

		}else if( uiText.contains( "failed: Name or service not known" ) ){

			return functions::errorString( f,functions::errors::unknownUrl,bkText ) ;
		}else{
			auto m = engines::engine::baseEngine::processCompleteStateText( f ) ;
			return m + "\n" + bkText ;
		}
	}
}

bool wget::wget2() const
{
	return m_isWget2_legacy || m_isWget2 ;
}

wget::~wget()
{
	*m_alive = false ;
}

wget::wgetFilter::wgetFilter( const engines::engine& engine,int id,bool l,bool m ) :
	engines::engine::baseEngine::filter( engine,id ),m_isWget2_legacy( l ),m_isWget2( m )
{
}

QByteArray wget::wgetFilter::uiText( const QByteArray& e,const QByteArray& p,const QByteArray& length )
{
	QString result = "\n" ;

	auto m = util::split( e,' ',true ) ;

	auto size = m.size() ;

	if( size > 1 ){

		auto e = m[ 1 ] ;

		auto s = e.indexOf( "/s" ) ;

		if( s != -1 ){

			result += QObject::tr( "Speed:" ) + " " + e.mid( 0,s + 2 ) ;
		}else{
			result += QObject::tr( "Speed:" ) + " " + e ;
		}
	}

	if( size > 3 && !this->wget2() ){

		auto w = m[ 3 ] ;

		auto t = QObject::tr( "Time Left" ) ;

		if( !result.endsWith( '\n' ) && !result.endsWith( ", " ) ){

			result += ", " ;
		}

		result += t + ": " + w ;

		if( size > 4 ){

			result += " " + m[ 4 ] ;
		}
	}

	if( size ){

		auto w = m[ 0 ] ;

		auto t = QObject::tr( "Downloaded" ) ;

		if( !result.endsWith( '\n' ) && !result.endsWith( ", " ) ){

			result += ", " ;
		}

		result += t + ": " + w ;

		if( !length.isEmpty() && length != "N/A" ){

			result += " / " + length ;
		}

		if( !p.isEmpty() ){

			result += " (" + p + ")" ;
		}
	}

	return result.toUtf8() ;
}

const QByteArray& wget::wgetFilter::operator()( Logger::Data& e )
{
	if( e.doneDownloading() ){

		auto m = e.toLine() ;

		if( m.contains( "failed: Temporary failure in name resolution" ) ){

			m_tmp = "failed: Temporary failure in name resolution" ;

			return m_tmp ;

		}else if( m.contains( "failed: Name or service not known" ) ){

			m_tmp = "failed: Name or service not known" ;

			return m_tmp ;
		}

		if( !m_title.isEmpty() ){

			e.addFileName( m_title ) ;
		}

		return m_title ;
	}else{
		auto line = e.toLines() ;

		if( m_isWget2_legacy ){

			return this->processWget2( line,e ) ;

		}else if( m_isWget2 ){

			if( line.contains( "Saving " ) ){

				return this->processWget2( line,e ) ;
			}
		}else{
			if( line.contains( "Saving to: " ) ){

				return this->processWget1( line,e ) ;
			}
		}

		return m_preProcessing.text() ;
	}
}

wget::wgetFilter::~wgetFilter()
{
}

QByteArray wget::wgetFilter::wget2ProgressLine( const QByteArray& m )
{
	auto s = m.indexOf( "% [" ) ;

	if( s != -1 ){

		auto l = m.mid( s ) ;

		for( int i = s - 1 ; i >= 0 ; i-- ){

			if( m[ i ] != ' ' ){

				l.prepend( m[ i ] ) ;
			}else{
				break ;
			}
		}

		auto a = l.indexOf( '[' ) ;

		auto b = l.indexOf( ']' ) ;

		if( a != -1 && b != -1 ){

			auto aa = l.mid( 0,a ) ;

			auto bb = l.mid( b + 1 ) ;

			return this->uiText( bb,aa,{} ).mid( 1 ) ;
		}else{
			return {} ;
		}
	}else{
		auto b = m.indexOf( ']' ) ;

		if( b != -1 ){

			return this->uiText( m.mid( b + 1 ),{},{} ) ;
		}else{
			return {} ;
		}
	}
}

QByteArray wget::wgetFilter::wget1ProgressLine( const QByteArray& m )
{
	auto s = m.indexOf( "%[" ) ;

	if( s != -1 ){

		auto l = m.mid( s ) ;

		for( int i = s - 1 ; i >= 0 ; i-- ){

			if( m[ i ] != ' ' ){

				l.prepend( m[ i ] ) ;
			}else{
				break ;
			}
		}

		auto a = l.indexOf( '[' ) ;

		auto b = l.indexOf( ']' ) ;

		if( a != -1 && b != -1 ){

			auto aa = l.mid( 0,a ) ;

			auto bb = l.mid( b + 1 ) ;

			return this->uiText( bb,aa,m_length ) ;
		}else{
			return {} ;
		}
	}else{
		auto b = m.indexOf( ']' ) ;

		if( b != -1 ){

			return this->uiText( m.mid( b + 1 ),"",m_length ) ;
		}else{
			return {} ;
		}
	}
}

const QByteArray& wget::wgetFilter::processWget1( const QByteArray& line,Logger::Data& e )
{
	this->setwget1Title( line ) ;

	return this->processWget( this->wget1ProgressLine( e.lastText() ) ) ;
}

const QByteArray& wget::wgetFilter::processWget2( const QByteArray& line,Logger::Data& e )
{
	this->setwget2Title( line,e ) ;

	return this->processWget( this->wget2ProgressLine( e.lastText() ) ) ;
}

const QByteArray& wget::wgetFilter::processWget( const QByteArray& m )
{
	if( !m.isEmpty() ){

		m_progress = m ;
	}

	if( m_title.isEmpty() ){

		if( m_progress.isEmpty() ){

			m_tmp = m_preProcessing.text() ;
		}else{
			m_tmp = m_progress ;
		}
	}else{
		auto separator = m_progress.startsWith( "\n" ) ? "" : "\n" ;

		if( m_progress.isEmpty() ){

			m_tmp = m_title + separator + m_preProcessing.text() ;
		}else{
			m_tmp = m_title + separator + m_progress ;
		}
	}

	return m_tmp ;
}

QByteArray wget::wgetFilter::wgetFileName( const QByteArray& name )
{
	if( name.size() >= 2 && name.startsWith( '\'' ) && name.endsWith( '\'' ) ){

		return name.mid( 1,name.size() - 2 ) ;

	}else if( name.startsWith( "‘" ) && name.endsWith( "’" ) ){

		auto quoteSize = QByteArray( "‘" ).size() ;

		return name.mid( quoteSize,name.size() - 2 * quoteSize ) ;
	}else{
		return name ;
	}
}

bool wget::wgetFilter::wget2() const
{
	return m_isWget2 || m_isWget2_legacy ;
}

void wget::wgetFilter::setwget2Title( const QByteArray& line,Logger::Data& e )
{
	const auto& m = e.lastText() ;

	if( m_isWget2 ){

		utility::reverseIterator( util::split( line,'\n' ) ).forEach( [ & ]( const QByteArray& it ){

			auto m = it.indexOf( "Saving '" ) ;

			if( m != -1 ){

				auto s = this->wgetFileName( it.mid( m + 7 ) ) ;

				if( m_title != s ){

					m_title = s ;
				}

				return true ;
			}else{
				return false ;
			}
		} ) ;
	}else{
		auto s = m.indexOf( "%" ) ;

		if( s != -1 && !m.contains( "0 files" ) ){

			int i = s ;

			for( ; i >= 0 ; i-- ){

				if( m[ i ] == ' ' ){

					break ;
				}
			}

			QByteArray cmd ;

			e.forEach( [ & ]( int,const QByteArray& e ){

				cmd = QDir::fromNativeSeparators( e ).toUtf8() ;

				return true ;
			} ) ;

			if( !cmd.isEmpty() && i > 0 ){

				auto parts = util::split( cmd,'/' ) ;

				if( !parts.isEmpty() ){

					auto e = parts.last() ;

					if( e.endsWith( '"' ) || e.endsWith( '\'' ) ){

						e.chop( 1 ) ;
					}

					m_title = m.mid( 0,i ).trimmed() ;

					if( !m_title.isEmpty() && e.startsWith( m_title ) ){

						m_title = e ;
					}
				}
			}
		}
	}
}

void wget::wgetFilter::setwget1Title( const QByteArray& line )
{
	if( m_title.isEmpty() || m_length.isEmpty() ){

		const auto lines = util::split( line,'\n' ) ;

		if( m_title.isEmpty() ){

			for( const auto& it : lines ){

				if( it.startsWith( "Saving to: " ) ){

					m_title = this->wgetFileName( it.mid( 11 ) ) ;

					break ;
				}
			}
		}

		if( m_length.isEmpty() ){

			for( const auto& it : lines ){

				if( it.startsWith( "Length: " ) ){

					auto m = util::split( it,' ',true ) ;

					if( m.size() > 2 ){

						if( m[ 1 ] == "unspecified" ){

							m_length = "N/A" ;
						}else{
							m_length = m[ 2 ].toUtf8() ;

							m_length.replace( "(","" ) ;
							m_length.replace( ")","" ) ;
							m_length.replace( ",","" ) ;
						}
					}

					break ;
				}
			}
		}
	}
}
