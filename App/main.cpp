/******************************************************************
 Copyright (C) 2019 - All Rights Reserved by
 文 件 名 : main.cpp ---
 作 者    : Niyh(lynnhua)
 编写日期 : 2019
 说 明    :
 历史纪录 :
 <作者>    <日期>        <版本>        <内容>
  Niyh	   2019    	1.0.0 1     文件创建
*******************************************************************/
#include "mainwindow.h"
#include "splashscreen.h"
#include "unit.h"
#include "skin.h"
#include "appconfig.h"

#include <QApplication>
#include <QTextCodec>
#include <QDesktopWidget>
#include <QScreen>
#include <QDir>
#include <QTranslator>
#include <QDebug>

void CheckDir(const QString &path) {
    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath(path);
    }
}

void CheckDirs(const QString &path, const QStringList &dirs) {
    for (int i = 0; i < dirs.size(); i++) {
        CheckDir(path + dirs.at(i));
    }
}


int main(int argc, char *argv[])
{
    // 设置输入法
#if 1
    qputenv("QT_IM_MODULE", QByteArray("xyinput"));
#else
    qputenv("QT_IM_MODULE", QByteArray("qtkeyboard"));
#endif

    QApplication a(argc, argv);
    // 初始化皮肤文件
    Skin::InitSkin();

    // 检查目录
    CheckDirs(a.applicationDirPath() + "/",
              QStringList() << "conf" << "music" << "video" << "nes" << "translations"
              << "ebook" << "notepad" << "photos" << "record" << "download");

    // 设置程序中文编码
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF8"));
    // 设置配置文件路径
    AppConfig::m_strSettingsFile = a.applicationDirPath() + "/conf/config.ini";

    // 安装翻译文件
    QString strTemp = qApp->applicationDirPath() + "/translations/";
    strTemp += AppConfig::ReadSetting("System", "language", "qt_zh.qm").toString();
    QTranslator translator;
    if (translator.load(strTemp)) a.installTranslator(&translator);

#if 0
    // 启动界面
    SplashScreen *splash = new SplashScreen();
    a.processEvents();

    // 启动主程序
    splash->SetMainWidget(new MainWindow);
    splash->Start();
#else
    QWidget * screen = new QWidget();
    screen->setWindowTitle(QStringLiteral("Elephant Qt Demo"));
    QPalette pal = screen->palette();
    pal.setColor(QPalette::Window, Qt::black); // 或 QPalette::Background
    screen->setPalette(pal);
    screen->setAutoFillBackground(true);

    // 主要是控制HDMI输出，如果是LCD显示，此行无关紧要
    QSize screenSize = AppConfig::GetDesktopSize();
    screen->resize(screenSize);
    int x=0;
    int y=0;
    if (screenSize.width()>854) {
        x=(screenSize.width()-854)/2;
        screenSize.setWidth(854);
    }
    if (screenSize.height()>515)
        screenSize.setHeight(515);

    MainWindow *w = new MainWindow();
    qDebug() << "Resize main window to" << screenSize.width() << screenSize.height();
    w->resize(screenSize);
    w->setParent(screen);
    w->move(x,y);
    screen->show();

#endif

    return a.exec();
}
