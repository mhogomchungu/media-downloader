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

#include "library.h"
#include "tableWidget.h"
#include "mainwindow.h"

#include <QDir>
#include <QPointer>

library::library( const Context& ctx ) :
	m_ctx( ctx ),
	m_settings( m_ctx.Settings() ),
	m_continue( false ),
	m_ui( m_ctx.Ui() ),
	m_table( *m_ui.tableWidgetLibrary,0,m_ctx.mainWidget().font() ),
	m_downloadFolder( QDir::fromNativeSeparators( m_settings.downloadFolder() ) ),
	m_currentPath( m_downloadFolder ),
	m_folderIcon( m_settings.getIcon( "folder" ).pixmap( 30,40 ) ),
	m_videoIcon( m_settings.getIcon( "video" ).pixmap( 30,40 ) )
{
	qRegisterMetaType< directoryEntries::iter >() ;

	this->setRenameUiVisible( false ) ;

	connect( m_ui.pbLibraryCancel,&QPushButton::clicked,[ this ](){

		this->cancelRunningOp() ;
	} ) ;

	connect( m_ui.pbLibraryCancelRename,&QPushButton::clicked,[ this ](){

		this->setRenameUiVisible( false ) ;
	} ) ;

	connect( m_ui.pbLibrarySetNewFileName,&QPushButton::clicked,[ this ](){

		this->setRenameUiVisible( false ) ;

		auto m = m_ui.pbLibrarySetNewFileName->objectName() ;

		if( m == "Rename" ){

			this->renameFile( m_table.currentRow() ) ;

		}else if( m == "Delete" ){

			this->deleteEntry( m_table.currentRow() ) ;

		}else if( m == "DeleteAll" ){

			this->deleteAll() ;

		}else if( m == "DeleteSelectedItems" ){

			m_continue = true ;

			this->disableAll() ;

			m_ui.pbLibraryCancel->setEnabled( true ) ;

			this->deleteEntries( m_table.selectedRows() ) ;
		}
	} ) ;

	connect( this,&library::addEntrySignal,this,&library::addEntrySlot,Qt::QueuedConnection ) ;

	m_table.setUpHeaderMenu( [ this ]( int column ){

		this->arrangeEntries( column ) ;
	} ) ;

	/*
	connect( m_ui.cbLibraryTabEnable,&QCheckBox::clicked,[ this ]( bool e ){

		if( e ){

			this->enableAll() ;
			this->showContents( m_currentPath ) ;
		}else{
			m_table.clear() ;
			this->disableAll() ;
			m_ui.pbLibraryQuit->setEnabled( true ) ;
			m_ui.pbLibraryDowloadFolder->setEnabled( true ) ;
		}
	} ) ;
	*/

	auto cc = &QTableWidget::currentItemChanged ;

	m_table.connect( cc,[ this ]( QTableWidgetItem * c,QTableWidgetItem * p ){

		this->setRenameUiVisible( false ) ;

		m_table.selectRow( c,p,1 ) ;
	} ) ;

	m_table.connect( &QTableWidget::itemSelectionChanged,[ this ](){

		this->setRenameUiVisible( false ) ;
	} ) ;

	m_table.connect( &QTableWidget::customContextMenuRequested,this,&library::cxMenuRequested ) ;

	connect( m_ui.pbLibraryQuit,&QPushButton::clicked,[ this ](){

		m_ctx.mainWindow().quitApp() ;
	} ) ;

	connect( m_ui.pbLibraryDowloadFolder,&QPushButton::clicked,[ this ](){

		utility::openDownloadFolderPath( m_currentPath ) ;
	} ) ;

	connect( m_ui.pbLibraryHome,&QPushButton::clicked,[ this ](){

		auto m = m_settings.downloadFolder() ;

		m_downloadFolder = QDir::fromNativeSeparators( m ) ;

		if( m_downloadFolder != m_currentPath ){

			m_currentPath = m_downloadFolder ;

			this->showContents( m_currentPath ) ;
		}
	} ) ;

	connect( m_ui.pbLibraryUp,&QPushButton::clicked,[ this ](){

		this->moveUp() ;
	} ) ;

	connect( m_ui.pbLibraryRefresh,&QPushButton::clicked,[ this ](){

		this->showContents( m_currentPath ) ;
	} ) ;

	m_table.connect( &QTableWidget::cellDoubleClicked,[ this ]( int row,int column ){

		Q_UNUSED( column )

		auto s = m_table.item( row,1 ).text() ;

		if( m_table.stuffAt( row ) == directoryEntries::ICON::FOLDER ){

			m_currentPath +=  "/" + s ;

			this->showContents( m_currentPath ) ;
		}else{
			m_ctx.Engines().openUrls( m_currentPath + "/" + s ) ;
		}
	} ) ;
}

void library::moveUp()
{
	if( m_currentPath != m_downloadFolder ){

		auto m = m_currentPath.lastIndexOf( '/' ) ;

		if( m != -1 ){

			m_currentPath.truncate( m ) ;
		}

		this->showContents( m_currentPath ) ;
	}
}

void library::init_done()
{
	if( m_settings.enableLibraryTab() ){

		this->enableAll() ;
	}else{
		this->disableAll() ;
		m_ui.pbLibraryQuit->setEnabled( true ) ;
		m_ui.pbLibraryDowloadFolder->setEnabled( true ) ;
	}
}

void library::resetMenu()
{
}

void library::cancelRunningOp()
{
	m_continue = false ;

	if( m_opContinue ){

		*m_opContinue = false ;
	}
}

std::shared_ptr< std::atomic_bool > library::startRunningOp()
{
	if( m_opContinue ){

		*m_opContinue = false ;
	}

	m_opContinue = std::make_shared< std::atomic_bool >( true ) ;

	m_continue = true ;

	return m_opContinue ;
}

void library::exiting()
{
	this->cancelRunningOp() ;

	++m_generation ;
}

void library::retranslateUi()
{
}

void library::tabEntered()
{
	if( m_settings.enableLibraryTab() && m_table.rowCount() == 0 ){

		this->showContents( m_currentPath ) ;
	}
}

void library::tabExited()
{
	this->cancelRunningOp() ;
}

void library::textAlignmentChanged( Qt::LayoutDirection )
{
}

bool library::hasMultipleSelections()
{
	int multipleSelections = 0 ;

	for( int row = 0 ; row < m_table.rowCount() ; row++ ){

		if( m_table.isSelected( row ) ){

			multipleSelections++ ;
		}
	}

	return multipleSelections > 1 ;
}

bool library::deletePath( const QString& m,std::atomic_bool& cont )
{
	if( !cont ){

		return true ;
	}

	QFileInfo mm( m ) ;

	if( mm.isSymLink() ){

#ifdef Q_OS_WIN
		if( mm.isDir() ){

			QDir().rmdir( m ) ;
		}else{
			QFile::remove( m ) ;
		}
#else
		QFile::remove( m ) ;
#endif
	}else if( mm.isDir() ){

		directoryManager::removeDirectory( m,cont ) ;
	}else{
		QFile::remove( m ) ;
	}

	mm.refresh() ;

	return mm.exists() ;
}

void library::deleteEntries( library::iter items )
{
	if( items.empty() || !m_continue ){

		return this->enableAll() ;
	}

	auto row = items.next() ;

	if( row < 0 || row >= m_table.rowCount() ){

		return this->deleteEntries( items.move() ) ;
	}

	auto path = m_currentPath + "/" + m_table.item( row,1 ).text() ;

	auto cont = this->startRunningOp() ;

	class meaw
	{
	public:
		meaw( library * lib,
		      library::iter items,
		      int row,
		      QString path,
		      std::shared_ptr< std::atomic_bool > cont ) :
			m_parent( lib ),
			m_items( items.move() ),
			m_row( row ),
			m_path( std::move( path ) ),
			m_continue( std::move( cont ) )
		{
		}
		bool bg()
		{
			return library::deletePath( m_path,*m_continue ) ;
		}
		void fg( bool s )
		{
			if( !m_parent ){

				return ;
			}

			if( !s && m_row >= 0 && m_row < m_parent->m_table.rowCount() ){

				m_parent->m_table.removeRow( m_row ) ;
			}

			m_parent->deleteEntries( m_items.move() ) ;
		}
	private:
		QPointer< library > m_parent ;
		library::iter m_items ;
		int m_row ;
		QString m_path ;
		std::shared_ptr< std::atomic_bool > m_continue ;
	} ;

	utils::qthread::run( meaw( this,items.move(),row,std::move( path ),std::move( cont ) ) ) ;
}

void library::setRenameUiVisible( bool e )
{
	m_ui.labelLibrarySetNewFileName->setVisible( e ) ;
	m_ui.pbLibraryCancelRename->setVisible( e ) ;
	m_ui.pbLibrarySetNewFileName->setVisible( e ) ;
	m_ui.plainTextLibrarySetNewName->setVisible( e ) ;
	m_ui.labelLibraryWidgetOverMainTable->setVisible( e ) ;
}

void library::renameFile( int row )
{
	if( row < 0 || row >= m_table.rowCount() ){

		return ;
	}

	auto nn = m_ui.plainTextLibrarySetNewName->toPlainText() ;

	auto& item = m_table.item( row,1 ) ;

	utility::rename( m_ctx,item,m_currentPath,nn,item.text() ) ;
}

void library::keyPressed( utility::mainWindowKeyCombo m )
{
	if( m == utility::mainWindowKeyCombo::CTRL_D ){

		if( m_table.selectedRows().empty() ){

			return ;
		}

		auto a = tr( "Are You Sure You Want To Delete Selected Items?" ) ;

		m_ui.labelLibrarySetNewFileName->setText( a ) ;

		m_ui.pbLibrarySetNewFileName->setObjectName( "DeleteSelectedItems" ) ;

		m_ui.pbLibrarySetNewFileName->setText( tr( "Yes" ) ) ;

		m_ui.pbLibraryCancelRename->setText( tr( "No" ) ) ;

		this->setRenameUiVisible( true ) ;

		m_ui.plainTextLibrarySetNewName->setVisible( false ) ;
	}else{
		utility::keyPressed( m_table,m ) ;
	}
}

void library::deleteEntry( int row )
{
	if( row < 0 || row >= m_table.rowCount() ){

		return ;
	}

	if( m_table.isSelected( row ) ){

		m_continue = true ;

		this->disableAll() ;

		m_ui.pbLibraryCancel->setEnabled( true ) ;

		this->deleteEntries( row ) ;
	}
}

void library::deleteAll()
{
	this->disableAll() ;

	m_ui.pbLibraryCancel->setEnabled( true ) ;

	auto cont = this->startRunningOp() ;

	class meaw
	{
	public:
		meaw( library * lib,
		      QString path,
		      std::shared_ptr< std::atomic_bool > cont ) :
			m_parent( lib ),
			m_path( std::move( path ) ),
			m_continue( std::move( cont ) )
		{
		}
		void bg()
		{
			directoryManager::removeDirectoryContents( m_path,*m_continue ) ;
		}
		void fg()
		{
			if( m_parent ){

				m_parent->showContents( m_parent->m_currentPath ) ;
			}
		}
	private:
		QPointer< library > m_parent ;
		QString m_path ;
		std::shared_ptr< std::atomic_bool > m_continue ;
	} ;

	utils::qthread::run( meaw( this,m_currentPath,std::move( cont ) ) ) ;
}

void library::enableAll()
{
	m_table.setEnabled( true ) ;
	m_ui.pbLibraryQuit->setEnabled( true ) ;
	m_ui.pbLibraryCancel->setEnabled( true ) ;
	m_ui.pbLibraryHome->setEnabled( true ) ;
	m_ui.pbLibraryDowloadFolder->setEnabled( true ) ;
	m_ui.pbLibraryRefresh->setEnabled( true ) ;
	m_ui.pbLibraryUp->setEnabled( true ) ;
}

void library::disableAll()
{
	m_table.setEnabled( false ) ;
	m_ui.pbLibraryQuit->setEnabled( false ) ;
	m_ui.pbLibraryCancel->setEnabled( false ) ;
	m_ui.pbLibraryHome->setEnabled( false ) ;
	m_ui.pbLibraryDowloadFolder->setEnabled( false ) ;
	m_ui.pbLibraryRefresh->setEnabled( false ) ;
	m_ui.pbLibraryUp->setEnabled( false ) ;
}

void library::addItem( const directoryEntries::iter& s )
{
	auto icon = s.icon() ;

	auto row = m_table.addRow( icon ) ;

	auto label = new QLabel() ;

	if( icon == directoryEntries::ICON::FILE ){

		label->setPixmap( m_videoIcon ) ;
	}else{
		label->setPixmap( m_folderIcon ) ;
	}

	label->setAlignment( Qt::AlignCenter ) ;

	m_table.get().setCellWidget( row,0,label ) ;

	auto& item = m_table.item( row,1 ) ;

	item.setText( s.value() ) ;
	item.setTextAlignment( Qt::AlignCenter ) ;
	item.setFont( m_ctx.mainWidget().font() ) ;
}

void library::addEntrySlot( const directoryEntries::iter& s,quint64 generation )
{
	if( generation != m_generation ){

		return ;
	}

	if( s.hasNext() && m_continue ){

		this->addItem( s ) ;

		m_table.setLastRow() ;

		emit this->addEntrySignal( s.next(),generation ) ;
	}else{
		m_table.setLastRow() ;

		this->enableAll() ;
	}
}

void library::cxMenuRequested( QPoint )
{
	auto row = m_table.currentRow() ;

	if( row == -1 ){

		return ;
	}

	QMenu m ;

	auto hasMultipleSelections = this->hasMultipleSelections() ;

	connect( m.addAction( tr( "Delete" ) ),&QAction::triggered,[ this,row,hasMultipleSelections ](){

		if( hasMultipleSelections ){

			m_ui.pbLibrarySetNewFileName->setObjectName( "DeleteSelectedItems" ) ;

			auto a = tr( "Are You Sure You Want To Delete Selected Items?" ) ;

			m_ui.labelLibrarySetNewFileName->setText( a ) ;

			this->setRenameUiVisible( true ) ;

			m_ui.plainTextLibrarySetNewName->setVisible( false ) ;
		}else{
			if( m_table.stuffAt( row ) == directoryEntries::ICON::FILE ){

				auto a = tr( "Are You Sure You Want To Delete Below File?" ) ;

				m_ui.labelLibrarySetNewFileName->setText( a ) ;
			}else{
				auto a = tr( "Are You Sure You Want To Delete Below Folder?" ) ;

				m_ui.labelLibrarySetNewFileName->setText( a ) ;
			}

			m_ui.pbLibrarySetNewFileName->setObjectName( "Delete" ) ;

			auto m = m_table.item( row,1 ).text() ;

			m_ui.plainTextLibrarySetNewName->setPlainText( m ) ;

			m_ui.plainTextLibrarySetNewName->setReadOnly( true ) ;

			this->setRenameUiVisible( true ) ;
		}

		m_ui.pbLibrarySetNewFileName->setText( tr( "Yes" ) ) ;

		m_ui.pbLibraryCancelRename->setText( tr( "No" ) ) ;
	} ) ;

	auto ac = m.addAction( tr( "Delete All" ) ) ;

	ac->setEnabled( !hasMultipleSelections ) ;

	connect( ac,&QAction::triggered,[ this ](){

		auto a = tr( "Are You Sure You Want To Delete All Files And Folders?" ) ;

		m_ui.labelLibrarySetNewFileName->setText( a ) ;

		m_ui.pbLibrarySetNewFileName->setObjectName( "DeleteAll" ) ;

		m_ui.pbLibrarySetNewFileName->setText( tr( "Yes" ) ) ;

		m_ui.pbLibraryCancelRename->setText( tr( "No" ) ) ;

		this->setRenameUiVisible( true ) ;

		m_ui.plainTextLibrarySetNewName->setVisible( false ) ;
	} ) ;

	ac = m.addAction( tr( "Rename" ) ) ;

	ac->setEnabled( !hasMultipleSelections ) ;

	connect( ac,&QAction::triggered,[ this,row ](){

		if( m_table.stuffAt( row ) == directoryEntries::ICON::FILE ){

			auto a = tr( "Rename File To Below Text" ) ;

			m_ui.labelLibrarySetNewFileName->setText( a ) ;
		}else{
			auto a = tr( "Rename Folder To Below Text" ) ;

			m_ui.labelLibrarySetNewFileName->setText( a ) ;
		}

		m_ui.pbLibrarySetNewFileName->setObjectName( "Rename" ) ;

		m_ui.pbLibrarySetNewFileName->setText( tr( "Rename" ) ) ;

		m_ui.pbLibraryCancelRename->setText( tr( "Cancel" ) ) ;

		auto m = m_table.item( row,1 ).text() ;

		m_ui.plainTextLibrarySetNewName->setPlainText( m ) ;

		m_ui.plainTextLibrarySetNewName->moveCursor( QTextCursor::End ) ;

		m_ui.plainTextLibrarySetNewName->setReadOnly( false ) ;

		m_ui.plainTextLibrarySetNewName->setFocus() ;

		this->setRenameUiVisible( true ) ;
	} ) ;

	m.exec( QCursor::pos() ) ;
}

void library::arrangeAndShow()
{
	if( m_settings.libraryArrangeAscending() ){

		if( m_settings.libraryArrangeByDate() ){

			m_directoryEntries.sortByDateAscending() ;
		}else{
			m_directoryEntries.sortByNameAscending() ;
		}
	}else{
		if( m_settings.libraryArrangeByDate() ){

			m_directoryEntries.sortByDateDescending() ;
		}else{
			m_directoryEntries.sortByNameDescending() ;
		}
	}

	auto generation = ++m_generation ;

	m_table.clear() ;

	m_directoryEntries.join( m_settings.libraryShowFolderFirst() ) ;

	this->addEntrySlot( m_directoryEntries.Iter(),generation ) ;
}

namespace Library
{
	static void set_option( QMenu& m,const QString& tr,const QString& utr,bool o )
	{
		auto ac = m.addAction( tr ) ;
		ac->setObjectName( utr ) ;
		ac->setCheckable( true ) ;
		ac->setChecked( o ) ;
		m.addAction( ac ) ;
	}
}

void library::arrangeEntries( int )
{
	QMenu m ;

	auto a = m_settings.libraryShowFolderFirst() ;

	Library::set_option( m,QObject::tr( "Show Folders First" ),"Show Folders First",a ) ;

	a = m_settings.libraryArrangeAscending() ;

	Library::set_option( m,QObject::tr( "Arrange In Ascending Order" ),"Arrange In Ascending Order",a ) ;

	a = m_settings.libraryArrangeByDate() ;

	Library::set_option( m,QObject::tr( "Arrange By Date" ),"Arrange By Date",a ) ;

	Library::set_option( m,QObject::tr( "Arrange By Name" ),"Arrange By Name",!a ) ;

	QObject::connect( &m,&QMenu::triggered,[ this ]( QAction * ac ){

		auto e = ac->objectName() ;

		auto checked = ac->isChecked() ;

		if( e == "Show Folders First" ){

			m_settings.setLibraryShowFolderFirst( checked ) ;

		}else if( e == "Arrange In Ascending Order" ){

			m_settings.setLibraryArrangeAscending( checked ) ;

		}else if( e == "Arrange By Date" ){

			m_settings.setLibraryArrangeByDate( checked ) ;

		}else if( e == "Arrange By Name" ){

			auto m = m_settings.libraryArrangeByDate() ;

			m_settings.setLibraryArrangeByDate( !m ) ;
		}

		this->disableAll() ;

		m_ui.pbLibraryCancel->setEnabled( true ) ;

		m_continue = true ;

		this->arrangeAndShow() ;
	} ) ;

	m.exec( QCursor::pos() ) ;
}

void library::showContents( const QString& path )
{
	this->setRenameUiVisible( false ) ;

	m_table.get().setHorizontalHeaderItem( 1,new QTableWidgetItem( m_currentPath ) ) ;

	this->disableAll() ;

	m_ui.pbLibraryCancel->setEnabled( true ) ;

	auto scanContinue = this->startRunningOp() ;

	auto generation = ++m_generation ;

	class meaw
	{
	public:
		meaw( library * lib,
		      const QString& path,
		      std::shared_ptr< std::atomic_bool > cont,
		      quint64 generation ) :
			m_parent( lib ),
			m_path( path ),
			m_continue( std::move( cont ) ),
			m_generation( generation )
		{
		}
		directoryEntries bg()
		{
			return directoryManager::readAll( m_path,*m_continue ) ;
		}
		void fg( directoryEntries entries )
		{
			if( m_parent && m_generation == m_parent->m_generation ){

				m_parent->m_directoryEntries = std::move( entries ) ;
				m_parent->arrangeAndShow() ;
			}
		}
	private:
		QPointer< library > m_parent ;
		QString m_path ;
		std::shared_ptr< std::atomic_bool > m_continue ;
		quint64 m_generation ;
	} ;

	utils::qthread::run( meaw( this,path,std::move( scanContinue ),generation ) ) ;
}
