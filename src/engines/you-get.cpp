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

#include "you-get.h"
#include "../settings.h"
#include "../util.hpp"
#include "../utility.h"

you_get::you_get( const engines& engines,const engines::engine& engine,QJsonObject& ) :
	engines::engine::baseEngine( engines.Settings(),engine,engines.processEnvironment() )
{
}

QString you_get::updateCmdPath( const QString& e )
{
	const auto& name = engines::engine::baseEngine::engine().name() ;

	return e + "/" + name + "/" + name ;
}

bool you_get::foundNetworkUrl( const QString& url )
{
	if( url.startsWith( "you_get" ) || url.startsWith( "you-get" ) ){

		return url.endsWith( this->archiveExtension() ) ;
	}else{
		return false ;
	}
}

void you_get::setProxySetting( engines::engine::baseEngine::optionsEnvironment&,QStringList& e,const QString& s )
{
	e.append( "--http-proxy" ) ;
	e.append( s ) ;
}

engines::engine::baseEngine::renameArchiveFolderStatus
you_get::renameArchiveFolder( const QString& archivePath,const QString& binPath )
{
	auto m = this->archiveExtension() ;

	const auto& name = engines::engine::baseEngine::engine().name() ;

	auto fileName = QFileInfo( archivePath ).fileName() ;

	if( fileName.endsWith( m ) ){

		fileName.chop( m.size() ) ;
	}

	auto oldPath = binPath + "/" + fileName ;
	auto newPath = binPath + "/" + name ;

	QString s ;

	if( oldPath != newPath ){

		s = utility::rename( oldPath,newPath ) ;
	}

	return { oldPath,newPath,s } ;
}

std::vector<engines::engine::baseEngine::mediaInfo> you_get::mediaProperties( Logger& l,const QByteArray& e )
{
	auto json = utility::jsonDoc( e ) ;

	std::vector<engines::engine::baseEngine::mediaInfo> s ;

	if( json.notValid() ){

		utility::failedToParseJsonData( l,json.error() ) ;
	}else{
		const auto obj = json.toObject().value( "streams" ).toObject() ;

		Logger::locale locale ;

		for( auto it = obj.begin() ; it != obj.end() ; it++ ){

			QStringList urls ;

			auto oo = it.value().toObject() ;

			auto url = oo.value( "url" ) ;

			if( url.isUndefined() ){

				const auto arr = oo.value( "src" ).toArray() ;

				for( const auto& srcItem : arr ){

					if( srcItem.isString() ){

						urls.append( srcItem.toString() ) ;

					}else if( srcItem.isArray() ){

						const auto xrr = srcItem.toArray() ;

						for( const auto& xt : xrr ){

							urls.append( xt.toString() ) ;
						}
					}
				}
			}else{
				urls.append( url.toString() ) ;
			}

			auto a   = oo.value( "itag" ).toString() ;
			auto b   = oo.value( "container" ).toString() ;
			auto c   = oo.value( "quality" ).toString().replace( " ","\n" ) ;
			auto d   = util::jsonByteCount( oo.value( "size" ) ) ;
			auto sz  = locale.formattedDataSize( d ) ;
			auto f   = QString::number( d ) ;
			auto g   = "type: " + oo.value( "type" ).toString() ;

			s.emplace_back( urls,a,b,c,sz,f,g,"","" ) ;
		}
	}

	return s ;
}

bool you_get::installed( const engines::enginePaths& enginePaths )
{
	const auto base = enginePaths.binPath() + "/you-get" ;

	return engines::filePathIsValid( QFileInfo( base + "/you-get" ) ) ||
	       engines::filePathIsValid( QFileInfo( base ) ) ;
}

you_get::~you_get()
{
}

engines::engine::baseEngine::DataFilter you_get::Filter( int id )
{
	auto& s = engines::engine::baseEngine::Settings() ;
	const auto& engine = engines::engine::baseEngine::engine() ;

	return { util::types::type_identity< you_get::you_getFilter >(),s,engine,id } ;
}

QString you_get::updateTextOnCompleteDownlod( const QString& uiText,
					      const QString& bkText,
					      const QString& dopts,
					      const QString& tabName,
					      const engines::engine::baseEngine::finishedState& f )
{
	if( f.success() ){

		return engines::engine::baseEngine::updateTextOnCompleteDownlod( uiText,dopts,tabName,f ) ;

	}else if( f.cancelled() ){

		return engines::engine::baseEngine::updateTextOnCompleteDownlod( bkText,dopts,tabName,f ) ;

	}else if( uiText.startsWith( "you-get: [Error]" ) ){

		using functions = engines::engine::baseEngine ;

		if( uiText.contains( "Invalid video format" ) ){

			return functions::errorString( f,functions::errors::unknownFormat,bkText ) ;
		}else{
			auto s = uiText.mid( 16 ) ;
			auto m = engines::engine::baseEngine::updateTextOnCompleteDownlod( s,dopts,tabName,f ) ;

			return m + "\n" + bkText ;
		}
	}else{
		auto m = engines::engine::baseEngine::processCompleteStateText( f ) ;
		return m + "\n" + bkText ;
	}
}

you_get::you_getFilter::you_getFilter( settings&,const engines::engine& engine,int id ) :
	engines::engine::baseEngine::filter( engine,id ),
	m_processId( id )
{
	Q_UNUSED( m_processId )
}

const QByteArray& you_get::you_getFilter::operator()( Logger::Data& data )
{
	if( data.doneDownloading() ){

		bool foundError = false ;

		data.toStringList().forEach( [ & ]( const QByteArray& e ){

			if( e.startsWith( "you-get: [Error]" ) ){

				m_title = e ;

				if( m_title.endsWith( '.' ) ){

					m_title.truncate( m_title.size() - 1 ) ;
				}

				foundError = true ;

				return true ;
			}else{
				return false ;
			}
		} ) ;

		if( !foundError && !m_fileName.isEmpty() ){

			data.addFileName( m_fileName ) ;
		}

		return ( !foundError && !m_fileName.isEmpty() ) ? m_fileName : m_title ;

	}else if( data.lastLineIsProgressLine() ){

		if( m_title.isEmpty() ){

			return data.lastText() ;
		}else{
			m_tmp = m_title + "\n" + data.lastText() ;
			return m_tmp ;
		}
	}else{
		auto m = data.toLines() ;

		auto strLen = []( utils::misc::string str ){

			return static_cast< int >( str.size() ) ;
		} ;

		if( m_title.isEmpty() ){

			auto a = m.indexOf( "title:               " ) ;

			if( a != -1 ){

				auto len = strLen( "title:               " ) ;
				auto b   = m.indexOf( "stream:",a + len ) ;

				if( b > a + len ){

					m_title = m.mid( a + len,b - ( a + len ) ).trimmed() ;
				}
			}
		}

		const auto skipPos   = m.lastIndexOf( "Skipping ./" ) ;
		const auto mergedPos = m.lastIndexOf( "Merged into " ) ;

		if( mergedPos != -1 && mergedPos > skipPos ){

			const auto start = mergedPos + strLen( "Merged into " ) ;

			auto end = m.size() ;

			const char * const markers[] = { "\n","Saving","Skipping " } ;

			for( const auto marker : markers ){

				const auto idx = m.indexOf( marker,start ) ;

				if( idx != -1 && idx < end ){

					end = idx ;
				}
			}

			if( end > start ){

				m_fileName = m.mid( start,end - start ).trimmed() ;
				m_title = m_fileName ;

				return m_title ;
			}
		}

		if( skipPos != -1 ){

			const auto len = strLen( "Skipping ./" ) ;
			const auto b   = m.indexOf( ": file already exists",skipPos + len ) ;

			if( b > skipPos + len ){

				m_fileName = m.mid( skipPos + len,b - ( skipPos + len ) ).trimmed() ;
				m_title = m_fileName ;

				return m_title ;
			}
		}

		const auto dlPos = m.lastIndexOf( "Downloading " ) ;

		if( dlPos != -1 ){

			const auto start = dlPos + strLen( "Downloading " ) ;
			const auto end   = m.indexOf( " ...",start ) ;

			if( end > start ){

				auto fn = m.mid( start,end - start ).trimmed() ;

				if( !fn.isEmpty() && !fn.contains( '\n' ) ){

					m_fileName = fn ;
				}
			}
		}

		return m_preProcessing.text() ;
	}
}

you_get::you_getFilter::~you_getFilter()
{
}
