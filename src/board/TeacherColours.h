#pragma once
#include <QtWidgets>
#include "core/UBSettings.h"

namespace TeacherColours {
inline QString file(){return UBSettings::userDataDirectory()+"/TeacherColours.ini";}
inline QColor pick(QWidget *parent,QColor current,bool marker){
    QSettings settings(file(),QSettings::IniFormat);
    QDialog dialog(parent);
    dialog.setObjectName("teacherColours");
    dialog.setWindowTitle(marker?QObject::tr("Highlighter colours"):QObject::tr("Pen colours"));
    dialog.setStyleSheet("QDialog#teacherColours{background:#f6f7fc;} QLabel{color:#243353;font-size:15px;font-weight:600;} QPushButton{background:white;border:1px solid #d1d9e7;border-radius:9px;color:#243353;padding:8px;font-size:15px;} QPushButton:hover{background:#ebeaff;}");
    auto col=new QVBoxLayout(&dialog);
    col->setContentsMargins(18,16,18,16);
    col->setSpacing(10);
    auto head=new QHBoxLayout;
    col->addLayout(head);
    auto sample=new QLabel;
    head->addWidget(sample);
    head->addStretch();
    auto star=new QPushButton;
    head->addWidget(star);
    auto custom=new QPushButton(QObject::tr("Custom colour…"));
    head->addWidget(custom);
    auto selected=current;
    QStringList favourites=settings.value("favourites").toStringList();
    QStringList recent=settings.value("recent").toStringList();
    auto update=[&]{
        sample->setText((marker?QObject::tr("Highlighter"):QObject::tr("Pen"))+"   "+selected.name().toUpper());
        star->setText(favourites.contains(selected.name())?QObject::tr("★ Remove"):QObject::tr("☆ Favourite"));
    };
    update();
    auto swatch=[&](const QString &hex){
        auto b=new QPushButton;
        b->setFixedSize(45,43);
        b->setCursor(Qt::PointingHandCursor);
        b->setAccessibleName(hex);
        b->setToolTip(hex.toUpper());
        b->setAutoDefault(false);
        b->setStyleSheet(QString("QPushButton{background:%1;border:1px solid rgba(30,40,65,35);border-radius:10px;color:%2;font-size:19px;padding:0;} QPushButton:hover,QPushButton:focus{border:3px solid #7564fd;}").arg(hex,QColor(hex).lightness()>150?"#142440":"white"));
        if(hex==selected.name())b->setText("✓");
        QObject::connect(b,&QPushButton::clicked,&dialog,[&,hex]{selected=QColor(hex);dialog.accept();});
        return b;
    };
    auto row=[&](const QString &label,const QStringList &list){
        if(list.isEmpty())return;
        col->addWidget(new QLabel(label));
        auto r=new QHBoxLayout;
        for(const auto &hex:list.mid(0,10))if(QColor::isValidColorName(hex))r->addWidget(swatch(hex));
        r->addStretch();
        col->addLayout(r);
    };
    row(QObject::tr("Favourites"),favourites);
    row(QObject::tr("Recently used"),recent);
    auto grid=new QGridLayout;
    grid->setSpacing(6);
    col->addLayout(grid);
    const int hues[]={0,22,46,61,132,172,199,224,266,321};
    const int sat[]={42,104,181,246,239,222};
    const int val[]={255,255,255,250,183,112};
    for(int j=0;j<10;++j){
        const int grey=255-j*255/9;
        grid->addWidget(swatch(QColor(grey,grey,grey).name()),0,j);
        for(int i=0;i<6;++i)grid->addWidget(swatch(QColor::fromHsv(hues[j],sat[i],val[i]).name()),i+1,j);
    }
    auto note=new QLabel(QObject::tr("Choose a colour to use it. Reopen Colours to star the active ink."));
    note->setStyleSheet("color:#5a6780;font-size:13px;");
    col->addWidget(note);
    QObject::connect(star,&QPushButton::clicked,&dialog,[&]{
        if(!favourites.removeAll(selected.name()))favourites.prepend(selected.name());
        settings.setValue("favourites",favourites.mid(0,10));
        dialog.accept();
    });
    QObject::connect(custom,&QPushButton::clicked,&dialog,[&]{
        auto colour=QColorDialog::getColor(selected,&dialog,QObject::tr("Choose ink"),QColorDialog::DontUseNativeDialog);
        if(colour.isValid()){selected=colour;dialog.accept();}
    });
    if(dialog.exec()!=QDialog::Accepted)return {};
    recent.removeAll(selected.name());
    recent.prepend(selected.name());
    settings.setValue("recent",recent.mid(0,10));
    settings.setValue(marker?"marker":"pen",selected.name());
    return selected;
}
}
