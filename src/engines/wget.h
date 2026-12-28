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

#include <QByteArray>
#include <QRegularExpression>
#include <memory>
#include "../engines.h"

class wget : public engines::engine::baseEngine
{
public:
	static const char * testData() ;

	static QJsonObject version1( QJsonObject,const QJsonObject& ) ;
	static QJsonObject version2( QJsonObject,const QJsonObject& ) ;

	static void init( Logger& logger,const engines::enginePaths& enginePath ) ;
	~wget() override ;
	wget( const engines& e,const engines::engine& s,QJsonObject& ) ;
	void updateDownLoadCmdOptions( const engines::engine::baseEngine::updateOpts&,
				       bool,
				       const QStringList& ) override ;

	engines::engine::baseEngine::DataFilter Filter( int ) override ;

	bool foundNetworkUrl( const QString& s ) override ;

	void checkExePath( const QString& ) override ;

	QString updateCmdPath( const QString& ) override ;

	bool skipCondition( const QByteArray& ) override ;

	const QByteArray& replaceUndesirableText( const QByteArray& ) override ;

	void setProxySetting( engines::engine::baseEngine::optionsEnvironment&,QStringList&,const QString& ) override ;

	QString updateTextOnCompleteDownlod( const QString& uiText,
					     const QString& bkText,
					     const QString& downloadingOptions,
					     const QString& tabName,
					     const engines::engine::baseEngine::finishedState& ) override ;

	class wgetFilter : public engines::engine::baseEngine::filter
	{
	public:
		wgetFilter( const engines::engine&,int,bool,bool ) ;

		const QByteArray& operator()( Logger::Data& e ) override ;

		~wgetFilter() override ;
	private:
		bool m_isWget2_legacy ;
		bool m_isWget2 ;
		QByteArray m_title ;
		QByteArray m_length ;
		QByteArray m_tmp ;
		QByteArray m_progress ;
		QByteArray wget1ProgressLine( const QByteArray& ) ;
		QByteArray wget2ProgressLine( const QByteArray& ) ;
		engines::engine::baseEngine::preProcessing m_preProcessing ;
		QByteArray uiText( const QByteArray&,const QByteArray&,const QByteArray& ) ;
		const QByteArray& processWget1( const QByteArray&,Logger::Data& ) ;
		const QByteArray& processWget2( const QByteArray&,Logger::Data& ) ;
		const QByteArray& processWget( const QByteArray& ) ;
		QByteArray wgetFileName( const QByteArray& name );
		bool wget2() const ;
		void setwget2Title( const QByteArray&,Logger::Data& ) ;
		void setwget1Title( const QByteArray& ) ;
	} ;
private:
	void setWgetVersion( const utils::qprocess::outPut& ) ;
	bool wget2() const ;
	bool m_isWget2_legacy = false ;
	bool m_isWget2 = false ;
	std::shared_ptr< bool > m_alive = std::make_shared< bool >( true ) ;
	QByteArray m_tmp ;
	QRegularExpression m_csi_regex ;
};
