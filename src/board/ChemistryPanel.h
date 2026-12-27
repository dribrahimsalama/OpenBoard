#pragma once

#include <QtWidgets>
#include "pdf/PDFRenderer.h"
#include "frameworks/UBPlatformUtils.h"

// A child of the lesson window keeps the sheet visible in window-only sharing.
class ChemistryPanel final : public QWidget
{
    QComboBox *board;
    QComboBox *topic;
    QGraphicsView *view;
    QGraphicsScene *sheet;
    QLabel *caption;
    QPushButton *importButton;
    QJsonArray catalog;
    QString folder;
    QString file;
    bool manualZoom=false;

    QJsonObject entry() const { return catalog.at(board->currentIndex()).toObject(); }
    void fit(){
        manualZoom=false;
        if(!sheet->items().isEmpty())view->fitInView(sheet->sceneRect(),Qt::KeepAspectRatio);
    }
    void zoom(double factor){
        if(sheet->items().isEmpty())return;
        double w=view->transform().m11()*sheet->width()*factor;
        if(w>view->width()*6 || w<view->width()*0.16)return;
        manualZoom=true;
        view->scale(factor,factor);
    }
    void showPage(){
        sheet->clear();
        importButton->setEnabled(false);
        auto data=entry().value("topics").toArray().at(topic->currentIndex()).toObject();
        file=folder+data.value("file").toString();
        if(!QFileInfo::exists(file)){
            caption->setText(tr("Open the board source to view this sheet online."));
            return;
        }
        auto *renderer=PDFRenderer::rendererForUuid(QUuid::createUuid(),file);
        renderer->attach();
        if(!renderer->isValid() || renderer->pageCount()!=1){
            renderer->detach();
            caption->setText(tr("Sheet unavailable. Open the board source for the original."));
            return;
        }
        const auto size=renderer->pageSizeF(1);
        const double scale=2450./qMax(size.width(),size.height());
        QPixmap pix((size*scale).toSize());
        pix.fill(Qt::white);
        {
            QPainter painter(&pix);
            painter.scale(scale,scale);
            renderer->render(&painter,1,false);
        }
        renderer->detach();
        sheet->addPixmap(pix)->setTransformationMode(Qt::SmoothTransformation);
        sheet->setSceneRect(pix.rect());
        caption->setText(tr("%1   ·   PDF page %2").arg(entry().value("edition").toString()).arg(data.value("page").toInt()));
        importButton->setEnabled(true);
        fit();
    }
    void chooseBoard(){
        const QSignalBlocker block(topic);
        topic->clear();
        for(auto value:entry().value("topics").toArray())
            topic->addItem(value.toObject().value("title").toString());
        topic->setCurrentIndex(0);
        showPage();
    }
    void arrange(){
        const auto area=parentWidget()->rect().adjusted(12,12,-12,-12);
        setGeometry(area);
        if(!manualZoom)QTimer::singleShot(0,this,[this]{if(!manualZoom)fit();});
    }
    bool eventFilter(QObject *watched,QEvent *event) override{
        if(watched==parentWidget() && event->type()==QEvent::Resize)arrange();
        return QWidget::eventFilter(watched,event);
    }

public:
    explicit ChemistryPanel(QWidget *parent,std::function<void(QString)> importPage)
        : QWidget(parent),folder(UBPlatformUtils::applicationResourcesDirectory()+"/Chemistry/")
    {
        setObjectName("chemistryPanel");
        setAttribute(Qt::WA_StyledBackground);
        setStyleSheet("QWidget#chemistryPanel{background:#f4f7fb;border:1px solid #9baabb;border-radius:12px;}"
            "#chemistryPanel QLabel{color:#203951;font-size:14px;}"
            "#chemistryPanel QPushButton,#chemistryPanel QComboBox{background:white;color:#163754;border:1px solid #bdcbd9;border-radius:6px;padding:6px 10px;font-size:14px;}"
            "#chemistryPanel QPushButton:hover{background:#dcedfc;}"
            "#chemistryPanel QPushButton#addSheet{background:#006b68;color:white;border:none;padding:7px 16px;}"
            "#chemistryPanel QComboBox QAbstractItemView{background:white;color:#163754;selection-background-color:#d9edff;selection-color:#163754;}");
        auto *col=new QVBoxLayout(this);
        col->setContentsMargins(14,12,14,12);
        auto *top=new QHBoxLayout;
        auto *bottom=new QHBoxLayout;
        auto button=[this](QHBoxLayout *row,QString title){
            auto *b=new QPushButton(title,this);
            b->setCursor(Qt::PointingHandCursor);
            row->addWidget(b);
            return b;
        };
        col->addLayout(top);
        auto *heading=new QLabel(tr("Chemistry"),this);
        heading->setStyleSheet("font-size:18px;font-weight:600;color:#006b68;");
        top->addWidget(heading);
        board=new QComboBox(this);
        board->setObjectName("chemBoard");
        board->setAccessibleName(tr("Exam board and qualification"));
        topic=new QComboBox(this);
        topic->setObjectName("chemTopic");
        topic->setAccessibleName(tr("Data sheet"));
        top->addWidget(board,2);
        top->addWidget(topic,2);
        auto *close=button(top,tr("Close  ×"));
        sheet=new QGraphicsScene(this);
        view=new QGraphicsView(sheet,this);
        view->setBackgroundBrush(QColor("#dce4ec"));
        view->setFrameShape(QFrame::NoFrame);
        view->setDragMode(QGraphicsView::ScrollHandDrag);
        view->setTransformationAnchor(QGraphicsView::AnchorViewCenter);
        col->addWidget(view,1);
        col->addLayout(bottom);
        auto *minus=button(bottom,tr("−"));
        auto *reset=button(bottom,tr("Fit"));
        auto *plus=button(bottom,tr("+"));
        minus->setAccessibleName(tr("Zoom out"));
        plus->setAccessibleName(tr("Zoom in"));
        caption=new QLabel(this);
        bottom->addWidget(caption,1);
        auto *source=button(bottom,tr("Original PDF ↗"));
        importButton=button(bottom,tr("Open on board"));
        importButton->setObjectName("addSheet");
        importButton->setToolTip(tr("Import this page as a separate lesson for annotation"));
        auto dismiss=[this]{hide();sheet->clear();parentWidget()->setFocus();};
        connect(close,&QPushButton::clicked,this,dismiss);
        auto *esc=new QShortcut(QKeySequence(Qt::Key_Escape),this);
        esc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(esc,&QShortcut::activated,this,dismiss);
        connect(minus,&QPushButton::clicked,this,[this]{zoom(0.8);});
        connect(plus,&QPushButton::clicked,this,[this]{zoom(1.25);});
        connect(reset,&QPushButton::clicked,this,[this]{fit();});
        connect(source,&QPushButton::clicked,this,[this]{
            QUrl url(entry().value("url").toString());
            url.setFragment("page="+QString::number(entry().value("topics").toArray().at(topic->currentIndex()).toObject().value("page").toInt()));
            QDesktopServices::openUrl(url);
        });
        connect(importButton,&QPushButton::clicked,this,[=]{dismiss();importPage(file);});
        QFile index(folder+"index.json");
        if(index.open(QIODevice::ReadOnly))catalog=QJsonDocument::fromJson(index.readAll()).array();
        for(auto obj:catalog){
            auto e=obj.toObject();
            board->addItem(e.value("level").toString()+"   ·   "+e.value("board").toString()+"   "+e.value("code").toString());
        }
        connect(board,&QComboBox::currentIndexChanged,this,[this]{chooseBoard();});
        connect(topic,&QComboBox::currentIndexChanged,this,[this]{showPage();});
        parent->installEventFilter(this);
        hide();
    }
    void toggle(){
        if(isVisible()){hide();sheet->clear();return;}
        if(catalog.isEmpty()){
            QMessageBox::warning(this,tr("Chemistry"),tr("The offline chemistry pack is missing."));
            return;
        }
        arrange();
        show();
        raise();
        if(topic->count())showPage();else chooseBoard();
        view->setFocus();
    }
};
