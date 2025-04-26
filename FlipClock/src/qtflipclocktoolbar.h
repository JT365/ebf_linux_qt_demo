/******************************************************************
 Copyright (C) 2017 - All Rights Reserved by
 文 件 名 : qtplaytoolbar.h --- QtPlayToolBar
 作 者    : Niyh  (QQ:393320854)
 编写日期 : 2019
 说 明    :
 历史纪录 :
 <作者>    <日期>        <版本>        <内容>
           2019/9/14
*******************************************************************/
#ifndef QTFLIPCLOCKTOOLBAR_H
#define QTFLIPCLOCKTOOLBAR_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QBoxLayout>
#include <QLabel>
#include "qtsliderbar.h"
#include "qttoolbar.h"

class FlipClockTitleBarWidget : public QtToolBar
{
    Q_OBJECT
public:
    explicit FlipClockTitleBarWidget(QWidget *parent = 0);
    ~FlipClockTitleBarWidget();

public slots:
    void SetText(const QString &text);

signals:
    void signalBack();
    void signalMenu();

private:
    QString m_strText;
    QRect   m_rectBack;
    QRect   m_rectMenu;

protected:
    void paintEvent(QPaintEvent *);
    void mousePressEvent(QMouseEvent *e);
};

#endif // QTFLIPCLOCKTOOLBAR_H
