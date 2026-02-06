/******************************************************************
 Copyright (C) 2017 - All Rights Reserved by
 文 件 名 : flipclock.h ---
 作 者    : wdz
 编写日期 : 2025
 说 明    :
 历史纪录 :
 <作者>    <日期>        <版本>        <内容>
           2025/4/20
*******************************************************************/
#ifndef FLIPCLOCK_H
#define FLIPCLOCK_H

#include <QWidget>

#include "qtwidgetbase.h"
#include "qtfiledialog.h"
#include "animclock.h"
#include "qtflipclocktoolbar.h"

class FlipClock : public QtAnimationWidget
{
    Q_OBJECT

public:
    FlipClock(const QRect &rect, QWidget *parent = 0);
    ~FlipClock();

    typedef enum {BtnHome, BtnBack, BtnAdd, BtnSetting} ToolBtn;

private:
    QString             m_strDirPath;

    FlipClockTitleBarWidget  *m_titleBar;

    // 停留自动关闭
    QTimer     *m_timerShow;
    bool        m_bToolBarShow;

    DigiFlip            *m_animclock;
    QtFileDialog        *m_fileDialog;
    QtPixmapButton      *m_btnAdd;
    QtPixmapButton      *m_btnBack;
    QtPixmapButton      *m_btnSetting;

    QRect console;
    QString pattern;
    QString format;
    QString font;
    QString theme;
    QRgb canvas;
    QRgb frame;
    QRgb digital;
    QRgb daylight;

private:
    void LoadDigiFlip();
    void ShowToolBar();

private slots:
    void SltAutoCloseToolBar();
    void SltBackClicked();
    void SltMenuClicked();
    void SltFileSelected(const QString &fileName);
    void SltFileDialogClose();

protected:
    void resizeEvent(QResizeEvent *e);
    void mousePressEvent(QMouseEvent *);
};

#endif // FLIPCLOCK_H
