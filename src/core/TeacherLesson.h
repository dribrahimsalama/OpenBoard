#pragma once
#include <QtWidgets>
#include "adaptors/UBMetadataDcSubsetAdaptor.h"
#include "domain/UBGraphicsScene.h"
#include "board/UBDrawingController.h"
#include "frameworks/UBFileSystemUtils.h"

// Store a pointer to a library page, never a second copy of the lesson.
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
    if(manual)UBApplication::showMessage(QObject::tr("Saved in Documents"));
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
    box.setInformativeText(QObject::tr("%1  ·  Page %2\nYour lesson will be saved in Documents. You can reopen this page next time.")
        .arg(bc->selectedDocument()->name()).arg(bc->currentPage()));
    auto yes=box.addButton(QObject::tr("Save && Quit"),QMessageBox::AcceptRole);
    box.setDefaultButton(yes);
    box.setEscapeButton(QMessageBox::Cancel);
    box.setObjectName("teacherConfirmQuit");
    box.exec();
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
