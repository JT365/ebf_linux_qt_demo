/******************************************************************
 Copyright (C) 2017 - All Rights Reserved by
 文 件 名 : appconfig.cpp --- AppConfig
 作 者    : Niyh  (QQ:393320854)
 编写日期 : 2019
 说 明    :
 历史纪录 :
 <作者>    <日期>        <版本>        <内容>
           2019/9/25
*******************************************************************/
#include "appconfig.h"
#include <QSettings>
#include <QApplication>
#include <QScreen>
#include <QDebug>

QString AppConfig::m_strSettingsFile = "conf/config.ini";
bool    AppConfig::m_bMouseInsert = false;
bool    AppConfig::m_bPlayVideo = false;

void AppConfig::SaveSetting(const QString &group, const QString &name, const QVariant &value)
{
    QSettings settings(m_strSettingsFile, QSettings::IniFormat);
    settings.beginGroup(group);
    settings.setValue(name, value);
    settings.endGroup();
}

QVariant AppConfig::ReadSetting(const QString &group, const QString &name, const QVariant &value)
{
    QSettings settings(m_strSettingsFile, QSettings::IniFormat);
    settings.beginGroup(group);
    QVariant keyValue = settings.value(name, value);
    settings.endGroup();

    return keyValue;
}

QSize AppConfig::GetDesktopSize() {
#ifdef __arm__
    int lcd_width, lcd_height;

    QScreen *screen = QGuiApplication::primaryScreen();
    QRect mm = screen->availableGeometry();
    lcd_width = mm.width();
    lcd_height = mm.height();
    qDebug()<<lcd_width<<lcd_height;

    return QSize(lcd_width, lcd_height);
#else
    return QSize(1280, 480);
#endif
}
