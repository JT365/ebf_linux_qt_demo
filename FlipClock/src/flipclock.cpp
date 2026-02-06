/******************************************************************
 Copyright (C) 2017 - All Rights Reserved by
 文 件 名 : flipclock.cpp ---
 作 者    : wdz
 编写日期 : 2025
 说 明    :
 历史纪录 :
 <作者>    <日期>        <版本>        <内容>
           2025/4/20
*******************************************************************/
#include "skin.h"
#include "appconfig.h"
#include "flipclock.h"

#include <QTapAndHoldGesture>
#include <QGestureEvent>
#include <QApplication>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDir>
#include <QFileInfo>
#include <QTimer>
#include <QDebug>

FlipClock::FlipClock(const QRect &rect, QWidget *parent) : QtAnimationWidget(parent)
{
    QFileInfo fi;

    m_strDirPath = AppConfig::ReadSetting("FlipClock", "location", "/").toString();
    if (m_strDirPath == "/") {
        m_strDirPath = qApp->applicationDirPath() + "/flipclock/animation.ini";
    }

    console = rect;
    m_animclock = NULL;
    LoadDigiFlip();

    m_titleBar = new FlipClockTitleBarWidget(this);
    m_titleBar->SetText("FlipClock");
    connect(m_titleBar, SIGNAL(signalBack()), this, SLOT(SltBackClicked()));
    connect(m_titleBar, SIGNAL(signalMenu()), this, SLOT(SltMenuClicked()));

    m_timerShow = new QTimer(this);
    m_timerShow->setSingleShot(true);
    m_timerShow->setInterval(5000);
    connect(m_timerShow, SIGNAL(timeout()), this, SLOT(SltAutoCloseToolBar()));

    fi = QFileInfo(m_strDirPath);
    m_fileDialog = new QtFileDialog(this);
    m_fileDialog->setRootPath(fi.absolutePath());
    m_fileDialog->setVisible(false);
    connect(m_fileDialog, SIGNAL(signalBackHome()), this, SLOT(SltFileDialogClose()));
    connect(m_fileDialog, SIGNAL(signalSelected(QString)), this, SLOT(SltFileSelected(QString)));

}

FlipClock::~FlipClock()
{
    AppConfig::SaveSetting("FlipClock", "location", m_strDirPath);

    if (m_timerShow->isActive()) {
        m_timerShow->stop();
    }

    qDebug() << "exit flipclock";
}

void FlipClock::LoadDigiFlip()
{
    bool ok;
    DigiFlip *temp;

    qDebug() << m_strDirPath;
    QSettings settings(m_strDirPath, QSettings::IniFormat);
    QStringList groups = settings.childGroups();

    for (const QString& groupName : groups) {
        qDebug() << "Child group:" << groupName;

        settings.beginGroup(groupName);
        // Access settings within the child group
        if (settings.value("type") == "flipclock") {
            break;
        }
        settings.endGroup();
    }

    pattern = settings.value("pattern", "flip").toString();
    format = settings.value("time-format", "%r").toString();
    font = settings.value("font-desc", "Helvetica").toString();
    theme = settings.value("rotation", "basic").toString();

    canvas = (QRgb)settings.value("canvas-color", "0xFF000000").toString().toUInt(&ok, 16);
    frame = (QRgb)settings.value("frame-color", "0xFF101010").toString().toUInt(&ok, 16);
    digital = (QRgb)settings.value("digital-color", "0xFFFFFFFF").toString().toUInt(&ok, 16);
    daylight = (QRgb)settings.value("daylight-color", "0xFF8B0000").toString().toUInt(&ok, 16);
    qDebug() << "FlipClock init" << pattern << format << font << theme << canvas << frame << digital << daylight;

    temp = new DigiFlip(AppConfig::GetDesktopSize(), format, font, pattern, theme, canvas, frame, digital, daylight, this);
    if (m_animclock!=NULL) {
        qDebug() << "init a new session";
        temp->stackUnder(m_titleBar);
        delete m_animclock;
    }

    m_animclock = temp;
    m_animclock->show();
}

void FlipClock::ShowToolBar()
{
//    m_bToolBarShow = !m_bToolBarShow;
    if (m_bToolBarShow) {
        m_titleBar->SetAnimation(QPoint(console.x(), -m_titleBar->height()), QPoint(console.x(), 0));
    } else {
        m_titleBar->SetAnimation(QPoint(console.x(), 0), QPoint(console.x(), -m_titleBar->height()));
    }

//    this->setCursor(m_bToolBarShow ? Qt::ArrowCursor : Qt::BlankCursor);
}

void FlipClock::SltAutoCloseToolBar()
{
    if (m_bToolBarShow) {
        m_bToolBarShow = false;
        ShowToolBar();
    }
}

void FlipClock::SltBackClicked()
{
    emit signalBackHome();
}

void FlipClock::SltMenuClicked()
{
    QFileInfo fi;

    fi = QFileInfo(m_strDirPath);
    m_fileDialog->setSaveFileMode(false);
    m_fileDialog->setRootPath(fi.absolutePath());

    if (this->rect().width()>console.width())
        m_fileDialog->StartAnimation(QPoint(console.x(), -this->height()), QPoint(console.x(), 0), 100, true);
    else
        m_fileDialog->StartAnimation(QPoint(this->width(), -this->height()), QPoint(0, 0), 200, true);

}

void FlipClock::SltFileSelected(const QString &fileName)
{
    QFileInfo fileInfo(fileName);
    m_strDirPath = fileInfo.absoluteFilePath();

    // 重新扫描
    LoadDigiFlip();
    SltFileDialogClose();
    m_animclock->resize(this->size());
}

void FlipClock::SltFileDialogClose()
{
    if (this->rect().width()>console.width())
        m_fileDialog->StartAnimation(QPoint(console.x(), 0), QPoint(console.x(), -this->height()), 100, false);
    else
        m_fileDialog->StartAnimation(QPoint(0, 0), QPoint(this->width(), -this->height()), 200, false);
}

void FlipClock::resizeEvent(QResizeEvent *e)
{
    SetScaleValue();


    m_animclock->resize(this->size());

    m_fileDialog->resize(console.size());
//    m_scaleX = (this->width() * 1.0) / m_nBaseWidth;
//    m_scaleY = (this->height() * 1.0) / m_nBaseHeight;

    m_titleBar->resize(console.width(), 50 * m_scaleY);
    m_titleBar->move(console.x(), -m_titleBar->height());

    setGeometry(0, 0, this->width(), this->height());

    QWidget::resizeEvent(e);
}

void FlipClock::mousePressEvent(QMouseEvent *)
{
    if (m_bToolBarShow)
        m_bToolBarShow = false;
    else m_bToolBarShow = true;
    ShowToolBar();

    if (m_timerShow->isActive()) {
        m_timerShow->stop();
    }

    // 有点击重新响应
    if (m_bToolBarShow) {
        m_timerShow->start();
    }
}
