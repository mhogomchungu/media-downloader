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

#include <memory>
#include <cstring>
#include <type_traits>
#include <QtGlobal>
#include <QString>

namespace utils
{
	namespace misc
	{
		class string
		{
		public:
			template< size_t N >
			string( const char ( &str )[ N ] ) : m_str( str ),m_size( N - 1 )
			{
			}
			size_t size() const
			{
				return m_size ;
			}
			const char * data() const
			{
				return m_str ;
			}
			bool operator==( const char * s ) const
			{
				if( !s ){

					return false ;
				}

				return std::strcmp( this->data(),s ) == 0 ;
			}
			bool operator==( const utils::misc::string& other ) const
			{
				if( this->size() == other.size() ){

					return std::strcmp( this->data(),other.data() ) == 0 ;
				}else{
					return false ;
				}
			}
			operator QString() const
			{
				return m_str ;
			}
		private:
			const char * m_str ;
			size_t m_size ;
		};

		template< typename Value,typename Opt >
		bool equalsAny( const Value& v,const Opt& opt )
		{
			return v == opt ;
		}

		template< typename Value,typename Opt,typename ... Opts >
		bool equalsAny( const Value& v,const Opt& opt,Opts&& ... opts )
		{
			if( v == opt ){

				return true ;
			}else{
				return misc::equalsAny( v,std::forward< Opts >( opts ) ... ) ;
			}
		}

		template< typename Value,typename Opt >
		bool containsAny( const Value& v,const Opt& opt )
		{
			return v.contains( opt ) ;
		}

		template< typename Value,typename Opt,typename ... Opts >
		bool containsAny( const Value& v,const Opt& opt,Opts&& ... opts )
		{
			if( v.contains( opt ) ){

				return true ;
			}else{
				return misc::containsAny( v,std::forward< Opts >( opts ) ... ) ;
			}
		}

		template< typename Value,typename Opt >
		bool containsAll( const Value& v,const Opt& opt )
		{
			return v.contains( opt ) ;
		}

		template< typename Value,typename Opt,typename ... Opts >
		bool containsAll( const Value& v,const Opt& opt,Opts&& ... opts )
		{
			if( !v.contains( opt ) ){

				return false ;
			}else{
				return misc::containsAll( v,std::forward< Opts >( opts ) ... ) ;
			}
		}

		template< typename Value,typename Opt >
		bool startsWithAny( const Value& v,const Opt& opt )
		{
			return v.startsWith( opt ) ;
		}

		template< typename Value,typename Opt,typename ... Opts >
		bool startsWithAny( const Value& v,const Opt& opt,Opts&& ... opts )
		{
			if( v.startsWith( opt ) ){

				return true ;
			}else{
				return misc::startsWithAny( v,std::forward< Opts >( opts ) ... ) ;
			}
		}
		/*
		 * This method takes a function that returns a resource,a function that deletes
		 * the resource and arguments that are to be passed to the function that returns a
		 * resource.
		 *
		 * example usecase of a function:
		 *
		 * auto woof = utility2::unique_rsc( ::fopen,::fclose,"/woof/foo/bar","r" ) ;
		 */
		template< typename Function,typename Deleter,typename ... Arguments >
		auto unique_rsc( Function&& function,Deleter&& deleter,Arguments&& ... args )
		{
		#if __cplusplus >= 201703L
			using A = std::remove_pointer_t< std::invoke_result_t< Function,Arguments&& ... > > ;
		#else
			using A = std::remove_pointer_t< std::result_of_t< Function( Arguments&& ... ) > > ;
		#endif
			using B = std::decay_t< Deleter > ;

			return std::unique_ptr< A,B >( function( std::forward< Arguments >( args ) ... ),
						       std::forward< Deleter >( deleter ) ) ;
		}
		template< typename T >
		class unique_ptr
		{
		public:
			template< typename U,
				  typename std::enable_if< !std::is_same< std::decay_t< U >,unique_ptr >::value,int >::type = 0 >
			unique_ptr( U&& u ) : m_handle( std::forward< U >( u ) )
			{
			}
			unique_ptr()
			{
			}
			void reset()
			{
				m_handle.reset() ;
			}
			T& operator*() const
			{
				return m_handle.operator*() ;
			}
			T * operator->() const
			{
				return m_handle.operator->() ;
			}
			T * get() const
			{
				return m_handle.get() ;
			}
		private:
		#if QT_VERSION < QT_VERSION_CHECK( 5,10,0 )
			//Old version of Qt seems to not like unique_ptr in signals
			std::shared_ptr< T > m_handle ;
		#else
			std::unique_ptr< T > m_handle ;
		#endif
		};
	}
}
