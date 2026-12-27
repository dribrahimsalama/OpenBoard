#pragma once
#include <QtWidgets>
#include <stdio.h>
#include "adaptors/UBMetadataDcSubsetAdaptor.h"
#include "domain/UBGraphicsScene.h"
#include "board/UBDrawingController.h"
#include "frameworks/UBFileSystemUtils.h"

// The resume record only stores a pointer to a library page.
namespace TeacherLesson {
inline QString path(){return UBSettings::userDataDirectory()+"/TeacherSession.ini";}
inline bool meaningful(){
    auto *bc=UBApplication::boardController;
    if(!bc || !bc->activeScene() || !bc->selectedDocument())return false;
    auto page=bc->activeScene();
    return page!=bc->initialDocumentScene() || !page->isEmpty() ||
           page->property("teacherExtra").toDouble()>0 || bc->selectedDocument()->pageCount()>1;
}
inline void remember(){
    if(!meaningful())return;
    auto *bc=UBApplication::boardController;
    QSettings state(path(),QSettings::IniFormat);
    state.setValue("last/folder",bc->selectedDocument()->documentFolderName());
    state.setValue("last/page",bc->activeSceneIndex());
}
// OpenBoard writes pages on navigation. Keep one private, copy-on-write
// baseline for the active lesson, independent of the autosave timer.
struct Baseline {
    std::weak_ptr<UBDocumentProxy> document;
    QString folder;
    int page = 0;
    int pages = 0;
    bool scratch = false;
    std::unique_ptr<QTemporaryDir> temp;
    QString copy() const { return temp->path()+"/lesson"; }
    bool ready() const {
        if(!temp || !temp->isValid())return false;
        if(scratch)return true;
        if(pages<1 || QFileInfo(copy()+"/metadata.rdf").size()<=0)return false;
        for(int i=0;i<pages;++i)
            if(QFileInfo(copy()+UBFileSystemUtils::digitFileFormat("/page%1.svg",i)).size()<=0)return false;
        return true;
    }
};
inline Baseline &baseline(){
    static Baseline value;
    return value;
}
inline void checkpoint(bool manual=false){
    auto *bc=UBApplication::boardController;
    auto doc=bc->selectedDocument();
    auto &base=baseline();
    if(!doc || (!manual && base.document.lock()==doc))return;
    base=Baseline();
    base.document=doc;
    base.folder=doc->persistencePath();
    base.page=bc->activeSceneIndex();
    base.pages=doc->pageCount();
    base.scratch=!manual && bc->initialDocumentScene()==bc->activeScene() && !meaningful();
#if defined(Q_OS_MAC) || defined(Q_OS_WIN)
    if(!QFileInfo(base.folder).isDir() || QFileInfo(base.folder).isSymLink())return;
#ifdef Q_OS_WIN
    // Keep both renames on the library volume. Never traverse junctions.
    base.temp.reset(new QTemporaryDir(UBSettings::userDataDirectory()+"/TeacherUndo-XXXXXX"));
    if(!base.temp->isValid() || base.scratch)return;
    QDir root(base.folder);
    QDirIterator it(base.folder,QDir::AllEntries|QDir::Hidden|QDir::System|QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    if(!QDir().mkpath(base.copy())){base.temp.reset();return;}
    while(it.hasNext()){
        QFileInfo item(it.next());
        auto dest=base.copy()+"/"+root.relativeFilePath(item.filePath());
        if(item.isSymLink() || item.isJunction() ||
           !(item.isDir() ? QDir().mkpath(dest) : QFile::copy(item.filePath(),dest))){
            base.temp.reset();
            return;
        }
    }
#else
    base.temp.reset(new QTemporaryDir(QDir::tempPath()+"/TeacherUndo-XXXXXX"));
    if(!base.temp->isValid() || (!base.scratch &&
       QProcess::execute("/bin/cp",QStringList{"-cR",base.folder,base.copy()})!=0))
        base.temp.reset();
#endif
#endif
}
inline bool discardChanges(){
    auto *bc=UBApplication::boardController;
    auto &base=baseline();
    auto doc=bc->selectedDocument();
#if defined(Q_OS_MAC) || defined(Q_OS_WIN)
    if(doc && base.document.lock()==doc && doc->persistencePath()==base.folder &&
       base.ready() && !UBPersistenceManager::persistenceManager()->pageWritesPending()){
#ifdef Q_OS_WIN
        QDir disk;
        const auto edited=base.temp->filePath("edited");
        bool restored=disk.rename(base.folder,edited);
        if(restored && !base.scratch && !disk.rename(base.copy(),base.folder)){
            restored=false;
            if(!disk.rename(edited,base.folder)){
                base.temp->setAutoRemove(false);
                QMessageBox::critical(UBApplication::mainWindow,QObject::tr("Recovery required"),
                    QObject::tr("Both versions are preserved in %1").arg(base.temp->path()));
                return false;
            }
        }
        if(restored){
#else
        auto original=QFile::encodeName(base.folder);
        auto backup=QFile::encodeName(base.copy());
        // Exchange the directories atomically. A failed exchange leaves the live lesson intact.
        if(::renamex_np(original.constData(),backup.constData(),base.scratch ? RENAME_EXCL : RENAME_SWAP)==0){
#endif
            bc->setProperty("teacherDiscard",true);
            QSettings state(path(),QSettings::IniFormat);
            if(!base.scratch){
                state.setValue("last/folder",doc->documentFolderName());
                state.setValue("last/page",base.page);
            }else if(state.value("last/folder").toString()==doc->documentFolderName()){
                state.remove("last");
            }
            return true;
        }
    }
#endif
    QMessageBox::warning(UBApplication::mainWindow,QObject::tr("Cannot discard changes"),
        QObject::tr("The saved version could not be restored safely. Your lesson is still open."));
    return false;
}
inline bool save(bool manual){
    auto *bc=UBApplication::boardController;
    if(!meaningful()){
        if(manual)UBApplication::showMessage(QObject::tr("This board is empty."));
        return true;
    }
    auto *pm=UBPersistenceManager::persistenceManager();
    if(pm->pageWritesPending()){
        if(manual)QMessageBox::information(UBApplication::mainWindow,QObject::tr("Saving pages"),
            QObject::tr("A page is still being written. Please try again in a moment."));
        return false;
    }
    auto doc=bc->selectedDocument();
    auto page=bc->activeScene();
    if(manual)page->clearFocus();
    if(page->isModified())bc->persistCurrentScene(true,true);
    auto file=doc->persistencePath()+UBFileSystemUtils::digitFileFormat("/page%1.svg",bc->activeSceneIndex());
    if(page->isModified() || QFileInfo(file).size()<=0 || !UBMetadataDcSubsetAdaptor::persist(doc)){
        page->setModified(true);
        if(manual)QMessageBox::warning(UBApplication::mainWindow,QObject::tr("Save failed"),
            QObject::tr("The lesson could not be saved. Keep the window open and check disk space and permissions."));
        else UBApplication::showMessage(QObject::tr("Autosave failed. Check available disk space."));
        return false;
    }
    remember();
    if(manual){
        checkpoint(true);
        UBApplication::showMessage(QObject::tr("Saved in Documents"));
    }
    return true;
}
inline bool confirmQuit(){
    static bool asking=false;
    if(asking)return false;
    QScopedValueRollback<bool> guard(asking,true);
    if(!meaningful())return true;
    auto *bc=UBApplication::boardController;
    QMessageBox box(QMessageBox::Question,QObject::tr("OpenBoard Teacher"),
        QObject::tr("Save your lesson before quitting?"),QMessageBox::Cancel,UBApplication::mainWindow);
    box.setTextFormat(Qt::PlainText);
    auto doc=bc->selectedDocument();
    box.setInformativeText(QObject::tr("%1  ·  Page %2\n%3")
        .arg(doc->name()).arg(bc->currentPage()).arg(baseline().scratch ?
            QObject::tr("Discard removes this new, unsaved lesson, including autosaves.") :
            QObject::tr("Discard restores all pages to your last manual save or the version you opened.")));
#if defined(Q_OS_MAC) || defined(Q_OS_WIN)
    auto discard=box.addButton(QObject::tr("Discard Changes"),QMessageBox::DestructiveRole);
#endif
    auto yes=box.addButton(QObject::tr("Save && Quit"),QMessageBox::AcceptRole);
    box.setDefaultButton(yes);
    box.setEscapeButton(QMessageBox::Cancel);
    box.setObjectName("teacherConfirmQuit");
    box.exec();
    if(doc!=bc->selectedDocument())return false;
#if defined(Q_OS_MAC) || defined(Q_OS_WIN)
    if(box.clickedButton()==discard)return discardChanges();
#endif
    return box.clickedButton()==yes && save(true);
}
inline void offerResume(){
    auto *bc=UBApplication::boardController;
    if(!bc || meaningful() || QApplication::activeModalWidget() || UBApplication::isClosing)return;
    QSettings state(path(),QSettings::IniFormat);
    auto folder=state.value("last/folder").toString();
    if(folder.isEmpty())return;
    auto model=UBPersistenceManager::persistenceManager()->mDocumentTreeStructureModel;
    auto doc=model->findDocumentByFolderName(folder);
    if(!doc || doc->pageCount()<1)return;
    int index=qBound(0,state.value("last/page").toInt(),doc->pageCount()-1);
    if(!QFileInfo::exists(doc->persistencePath()+UBFileSystemUtils::digitFileFormat("/page%1.svg",index)))return;
    QMessageBox box(QMessageBox::Question,QObject::tr("OpenBoard Teacher"),
        QObject::tr("Reopen your last lesson?"),QMessageBox::NoButton,UBApplication::mainWindow);
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(QObject::tr("%1  ·  Page %2 of %3").arg(doc->name()).arg(index+1).arg(doc->pageCount()));
    auto open=box.addButton(QObject::tr("Reopen"),QMessageBox::AcceptRole);
    auto blank=box.addButton(QObject::tr("Start blank"),QMessageBox::RejectRole);
    box.setDefaultButton(open);
    box.setEscapeButton(blank);
    box.setObjectName("teacherResume");
    box.exec();
    if(box.clickedButton()!=open || meaningful())return;
    UBApplication::documentController->selectDocument(doc,true,false);
    bc->setActiveDocumentScene(doc,index);
    UBApplication::applicationController->showBoard();
}
inline void install(bool startup){
    auto *bc=UBApplication::boardController;
    checkpoint();
    QObject::connect(bc,&UBBoardController::activeSceneChanged,bc,[]{checkpoint();});
    QObject::connect(qApp,&QCoreApplication::aboutToQuit,bc,[]{baseline().temp.reset();});
    auto window=UBApplication::mainWindow;
    auto saveAction=new QAction(window->style()->standardIcon(QStyle::SP_DialogSaveButton),QObject::tr("Save"),window);
    saveAction->setObjectName("teacherSave");
    window->actionSnap->setShortcut(QKeySequence("Ctrl+Alt+G"));
    saveAction->setShortcut(QKeySequence::Save);
    window->boardToolBar->insertAction(bc->findChild<QAction*>("teacherOpenFile"),saveAction);
    QObject::connect(saveAction,&QAction::triggered,bc,[]{save(true);});
    auto timer=new QTimer(bc);
    QObject::connect(timer,&QTimer::timeout,bc,[bc]{
        if(UBApplication::isClosing || QApplication::activeModalWidget() || QApplication::mouseButtons()!=Qt::NoButton ||
           UBApplication::applicationController->displayMode()!=UBApplicationController::Board || !meaningful())return;
        if(bc->activeScene()->isModified())save(false);
        else remember();
    });
    timer->start(20000);
    if(startup)QTimer::singleShot(600,bc,[]{offerResume();});
}
}
