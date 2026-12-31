/*
 *
 *  Copyright (c) 2023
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

#include "proxy.h"
#include "utility.h"

namespace proxy
{
namespace local
{

static QString find_proxy( const QProcessEnvironment& )
{
	return {} ;
}

template< typename ... Args >
static QString find_proxy( const QProcessEnvironment& env,const char * first,Args&& ... rest )
{
	auto m = env.value( first ) ;

	if( m.isEmpty() ){

		return find_proxy( env,std::forward< Args >( rest ) ... ) ;
	}else{
		return m ;
	}
}

static QString proxy_find( const Context& ctx )
{
	const auto& env = ctx.Engines().processEnvironment() ;

	return find_proxy( env,"all_proxy","ALL_PROXY","https_proxy","http_proxy","HTTPS_PROXY","HTTP_PROXY" ) ;
}

static int hex_nibble( char ch )
{
	if( ch >= '0' && ch <= '9' ){

		return ch - '0' ;

	}else if( ch >= 'a' && ch <= 'f' ){

		return ch - 'a' + 10 ;

	}else if( ch >= 'A' && ch <= 'F' ){

		return ch - 'A' + 10 ;
	}else{
		return -1 ;
	}
}

static QByteArray hex_to_decimal( const QByteArray& mm )
{
	if( mm.size() != 2 ){

		return {} ;
	}

	auto a = hex_nibble( mm[ 0 ] ) ;
	auto b = hex_nibble( mm[ 1 ] ) ;

	if( a < 0 || b < 0 ){

		return {} ;
	}

	return QByteArray::number( 16 * a + b ) ;
}

static QByteArray ip_address( const QByteArray& e )
{
	if( e.size() != 8 ){

		return {} ;
	}

	auto a = proxy::local::hex_to_decimal( e.mid( 0,2 ) ) ;
	auto b = proxy::local::hex_to_decimal( e.mid( 2,2 ) ) ;
	auto c = proxy::local::hex_to_decimal( e.mid( 4,2 ) ) ;
	auto d = proxy::local::hex_to_decimal( e.mid( 6,2 ) ) ;

	if( a.isEmpty() || b.isEmpty() || c.isEmpty() || d.isEmpty() ){

		return {} ;
	}

	return d + "." + c + "." + b + "." + a ;
}

static void get_proxy_from_gateway_linux( Context& ctx,const QByteArray& addr,bool firstTime )
{
	QFile file( "/proc/net/route" ) ;

	if( !file.open( QIODevice::ReadOnly ) ){

		ctx.setNetworkProxy( firstTime ) ;

		return ;
	}

	const auto mm = util::split( file.readAll(),'\n' ) ;

	for( const auto& it : mm ){

		auto s = util::split( it,'\t' ) ;

		if( s.size() > 2 && s[ 1 ] == "00000000" && s[ 2 ] != "00000000" ){

			auto ip = proxy::local::ip_address( s[ 2 ] ) ;

			if( !ip.isEmpty() ){

				QString proxy = addr ;

				proxy.replace( "${gateway}",ip ) ;

				ctx.setNetworkProxy( proxy,firstTime ) ;
			}else{
				ctx.setNetworkProxy( firstTime ) ;
			}

			return ;
		}
	}

	ctx.setNetworkProxy( firstTime ) ;
}

static void get_proxy_from_gateway_win( Context& ctx,const QByteArray& addr,bool firstTime )
{
	auto m = utility::windowsGateWayAddress() ;

	if( m.isEmpty() ){

		ctx.setNetworkProxy( firstTime ) ;
	}else{
		QString s = addr ;

		s.replace( "${gateway}",m ) ;

		ctx.setNetworkProxy( s,firstTime ) ;
	}
}

}
}

using mm = settings::proxySettings ;

void proxy::set( Context& ctx,bool firstTime,const QByteArray& proxyAddress,const mm::type& m )
{
	if( utility::platformIsWindows() && m.system() ){

		class meaw
		{
		public:
			meaw( Context& ctx,bool firstTime ) :
				m_ctx( ctx ),m_firstTime( firstTime )
			{
			}
			QList< QNetworkProxy > bg()
			{
				return QNetworkProxyFactory::systemProxyForQuery() ;
			}
			void fg( const QList< QNetworkProxy >& m )
			{
				for( const auto& it : m ){

					if( !it.hostName().isEmpty() ){

						return m_ctx.setNetworkProxy( it,m_firstTime ) ;
					}
				}

				m_ctx.setNetworkProxy( m_firstTime ) ;
			}
		private:
			Context& m_ctx ;
			bool m_firstTime ;
		} ;

		utils::qthread::run( meaw( ctx,firstTime ) ) ;

	}else if( m.none() ){

		ctx.setNetworkProxy( firstTime ) ;

	}else if( m.env() ){

		ctx.setNetworkProxy( proxy::local::proxy_find( ctx ),firstTime ) ;

	}else if( proxyAddress.contains( "${gateway}" ) ){

		if( utility::platformIsLinux() ){

			proxy::local::get_proxy_from_gateway_linux( ctx,proxyAddress,firstTime ) ;

		}else if( utility::platformIsWindows() ){

			proxy::local::get_proxy_from_gateway_win( ctx,proxyAddress,firstTime ) ;
		}else{
			ctx.setNetworkProxy( firstTime ) ;
		}
	}else{
		ctx.setNetworkProxy( proxyAddress,firstTime ) ;
	}
}
