#include <QtCore>
#include <QPainter>
#include <QAction>
#include <QWidget>
#include <QMainWindow>
#include <QTimer>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QApplication>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLayout>

#include "animclock.h"
#define DIGITS_BUFFER_NUM 5
 
    Digits::Digits(const QSize &size, const QString &fontdesc, const QString &pattern, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, int period, QWidget *parent)
        : QWidget(parent)
        , m_number(0)
        , canvas_col(canvas)
        , frame_col(frame)
        , digi_col(digital)
        , day_col(daylight)
    {
        font_desc=fontdesc;

        m_shadowindex = -1;
        if(pattern=="flip") {
            m_transition = Flip;
            m_whitestrip = 0;
            m_forceupdate = 1;
        }
        else if (pattern == "slide") {
            m_transition = Slide;
        }
        else {
            m_transition = Rotate;
        }

        setAttribute(Qt::WA_OpaquePaintEvent, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
 
        // 定时刷新.
        connect(&m_animator, SIGNAL(frameChanged(int)), SLOT(updateFrame(int)));
        m_animator.setFrameRange(0, 10);
        m_animator.setDuration(period);
        m_animator.setCurveShape(QTimeLine::EaseInOutCurve);
    }

    Digits::~Digits()
    {
        if (m_animator.state() == QTimeLine::Running) {
            m_animator.stop(); // 如果在运行，则停止
        }

    }

    int Digits::transition() const
    {
        return m_transition;
    }
 
    // 设置时分秒的数字
    void Digits::setNumber(int n)
    {
        if (m_number != n)
        {
            m_number = qBound(0, n, 99);
            preparePixmap();
            update();
        }
    }
 
    // 切换到下一状态.
    void Digits::flipTo(int n)
    {
        if (m_number != n)
        {
            if (m_animator.state() == QTimeLine::Running) {
                qDebug() << "animation not finish yet" << n;
                return;
            }

            m_number = qBound(0, n, 99);
            m_lastPixmap = m_pixmap;
            preparePixmap();
            m_animator.stop();
            m_shadowindex = -1;
            m_animator.start();
        }
    }


    // 绘制数字背景.
    void Digits::drawFrame(QPainter *p, const QRect &rect)
    {
        p->setPen(Qt::NoPen);

        // 画外面的圆角矩形.
        p->setBrush(QBrush(QColor(frame_col)));
        QRect r = rect;
        p->drawRoundedRect(r, 15, 15, Qt::RelativeSize);
  
    }
 
    // 绘制数字.
    QPixmap Digits::drawDigits(int n, const QRect &rect)
    {
        int scaleFactor = 2;

        // 如果数字只有一位，前置0.
        QString str = QString::number(n);
        if (str.length() == 1)
            str.prepend("0");
 
        QFont font;
        font.setFamily(font_desc);
        int fontHeight = scaleFactor * 0.55 * rect.height();
        font.setPixelSize(fontHeight);
        font.setBold(true);
 
        QPixmap pixmap(rect.size() * scaleFactor);
        pixmap.fill(Qt::transparent);
 
        QPainter p;
        p.begin(&pixmap);
        p.setFont(font);
        QPen pen;
        pen.setBrush(QBrush(QColor(digi_col)));
        p.setPen(pen);
        p.drawText(pixmap.rect(), Qt::AlignCenter, str);
        p.end();
 
        return pixmap.scaledToWidth(width(), Qt::SmoothTransformation);
    }
 
    // 绘制数字图像.
    void Digits::preparePixmap()
    {
        m_pixmap = QPixmap(size());
//        m_pixmap.fill(Qt::transparent);
 
        QPainter p;
        p.begin(&m_pixmap);

        // move drawFrame here
        drawFrame(&p, m_fr);
        p.drawPixmap(0, 0, drawDigits(m_number, rect()));
        p.end();
    }
 
    // 绘制静止.
    void Digits::paintStatic()
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor(canvas_col));

//        drawFrame(&p, m_fr);
        p.drawPixmap(0, 0, m_pixmap);

        if (m_transition == Flip) {
            p.setPen(QPen(QColor(canvas_col), 6));
            int y = rect().top() + rect().height() / 2 ;
            p.drawLine(rect().left(), y, rect().right(), y);
        }
    }
 
    // 绘制滑动.
    void Digits::paintSlide()
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor(canvas_col));
 
        int pad = width() / 10;
        QRect fr = rect().adjusted(pad, pad, -pad, -pad);
        drawFrame(&p, fr);
        p.setClipRect(fr);
        //sets the clip region to the given rectangle using the given clip operation
 
        int y = height() * m_animator.currentFrame() / 10;
        p.drawPixmap(0, y, m_lastPixmap);
        //Draw last-time state pixmap from 0 to height()(Y Coordinate)  in 0.6 second
 
        p.drawPixmap(0, y - height(), m_pixmap);
        //Draw current-time state pixmap from -height() to 0 (Y Coordinate) in 0.6 second
    }
 
    // 绘制翻页.
    void Digits::paintFlip(QPaintEvent *event)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);

        int hw = width() / 2;
        int hh = height() / 2;
 
        // behind is the new pixmap
        QRect fr = m_fr;

        int index = m_shadowindex;
        if (index <= 5)
        {
            // draw upper half image
            p.fillRect(QRect(rect().x(), rect().y(), rect().width(), hh+1), canvas_col);
//            p.setClipRect(0, 0, width(), hh*(index+1)/6);
//            drawFrame(&p, m_fr);
            if (index==5)
            p.drawPixmap(0, 0, m_pixmap);

            if (index<5) {
                p.setClipRect(0, 0, width(), hh);

                // the top part of the old pixmap is flipping
                int angle = -180 * index / 10;
                QTransform transform;
                transform.translate(hw, hh);
                //Moves the coordinate system to the center of widget
 
                transform.rotate(angle, Qt::XAxis);
                //Rotates the coordinate system counterclockwise by angle about the X axis
 
                p.setTransform(transform);
//                drawFrame(&p, fr.adjusted(-hw, -hh, -hw, -hh));
                p.drawPixmap(-hw, -hh, m_lastPixmap);

                // the bottom part is still the old pixmap
                p.resetTransform();
            }
        }
        else
        {
            // redraw upper half when there is mouse click
            if (!m_currentrect.intersects(event->rect()))  {
                qDebug() << "redraw upper half" << event->rect() << m_currentrect;
                p.setClipRect(0, 0, width(), hh);
                p.fillRect(QRect(rect().x(), rect().y(), rect().width(), hh+1), canvas_col);
//                drawFrame(&p, m_fr);
                p.drawPixmap(0, 0, m_pixmap);
            }

            p.setClipRect(0, hh, width(), hh);
            p.fillRect(QRect(rect().x(), rect().y()+hh, rect().width(), hh+1), canvas_col);
            if (index<10) {
                p.setClipRect(0, hh*(index-1)/5, width(), hh*(11-index)/6);
//                drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
//                p.drawPixmap(0, 0, m_lastPixmap);
                p.setClipRect(0, hh, width(), hh);

                // the bottom part of the new pixmap is flipping
                int angle = 180 - 180 * m_shadowindex / 10;
                QTransform transform;
                transform.translate(hw, hh);
                transform.rotate(angle, Qt::XAxis);
                p.setTransform(transform);
//                drawFrame(&p, fr.adjusted(-hw, -hh, -hw, -hh));
                p.drawPixmap(-hw, -hh, m_pixmap);
                p.resetTransform();
            }
            else {
                p.setClipRect(0, hh, width(), hh);
//                drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
                p.drawPixmap(0, 0, m_pixmap);
            }
        }

        p.setClipRect(0, 0, width(), height());
        p.setPen(QPen(QColor(canvas_col), 6));
        int j = rect().top() + hh ;
        p.drawLine(rect().left(), j, rect().right(), j);
    }

    // 绘制翻页.
    void Digits::paintFlipPixmap(QPixmap* pix)
    {
        QPainter p(pix);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);

        int hw = pix->width() / 2;
        int hh = pix->height() ;

        // behind is the new pixmap
        QRect fr = m_fr;
        int index = m_shadowindex;
        p.fillRect(0,0,pix->width(), hh, canvas_col);

        if (index <= 5)
        {
            if (index==5) {
                 p.setClipRect(0, 0, pix->width(), hh*(index+1)/6);

                 //            drawFrame(&p, m_fr);
                 p.drawPixmap(0, 0, m_pixmap);
            }
            else {

                p.setClipRect(0, hh*(index+1)/6, pix->width(), hh);

                // the top part of the old pixmap is flipping
                int angle = -180 * index / 10;
                QTransform transform;
                transform.translate(hw, hh);
                //Moves the coordinate system to the center of widget

                transform.rotate(angle, Qt::XAxis);
                //Rotates the coordinate system counterclockwise by angle about the X axis

                p.setTransform(transform);
//            drawFrame(&p, fr.adjusted(-hw, -hh, -hw, -hh));
                p.drawPixmap(-hw, -hh, m_lastPixmap);

                // the bottom part is still the old pixmap
                p.resetTransform();
            }

        }
        else
        {

            if (index<10) {
                p.setClipRect(0, hh*(index-5)/6, pix->width(), hh);
//            drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
                p.drawPixmap(0, -hh, m_lastPixmap);

                p.setClipRect(0, 0, pix->width(), hh*(index-5)/6);

                // the bottom part of the new pixmap is flipping
                int angle = 180 - 180 * m_shadowindex / 10;
                QTransform transform;
                transform.translate(hw, 0);
                transform.rotate(angle, Qt::XAxis);
                p.setTransform(transform);
//            drawFrame(&p, fr.adjusted(-hw, -hh, -hw, -hh));
                p.drawPixmap(-hw, -hh, m_pixmap);
                p.resetTransform();
            }
            else {
                p.setClipRect(0, 0, width(), hh);
    //                drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
                p.drawPixmap(0, -hh, m_pixmap);
            }

        }

    }

    // 绘制旋转.
    void Digits::paintRotate()
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor(canvas_col));
         
        int pad = width() / 10;
        QRect fr = rect().adjusted(pad, pad, -pad, -pad);
        drawFrame(&p, fr);
        p.setClipRect(fr);
 
        int angle1 = -180 * m_animator.currentFrame() / 10;
        int angle2 = 180 - 180 * m_animator.currentFrame() / 10;
        int angle = (m_animator.currentFrame() <= 5) ? angle1 : angle2;
        QPixmap pix = (m_animator.currentFrame() <= 5) ? m_lastPixmap : m_pixmap;
 
        QTransform transform;
        transform.translate(width() / 2, height() / 2);
        transform.rotate(angle, Qt::XAxis);
 
        p.setTransform(transform);
        p.drawPixmap(-width() / 2, -height() / 2, pix);
    }

    // 绘制翻页.
    void Digits::flipSkeleton(QPaintEvent *event)
    {

        if (m_whitestrip==0) {
            qDebug() << "first rotate";
            m_whitestrip = 1;
            paintStatic();
        }
        else if (m_number >= DIGITS_BUFFER_NUM) {
            return paintFlip(event);
        }

        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);

        int hw = width() / 2;
        int hh = height() / 2;
        QPixmap * pix;

        // behind is the zero pixmap processing
        QRect fr = m_fr;

        int index = m_shadowindex;
        if (index <= 5)
        {
            p.setClipRect(0, 0, width(), hh);
            // just go if pixmap valid
            if (!DigiFlip::getPixMan(m_number, index, &pix)) {
                paintFlipPixmap(pix);
                DigiFlip::setPixMan(m_number, index, pix);
            }
            p.drawPixmap(0, 0, *pix);
        }
        else {
            // redraw upper half when there is mouse click on screen
            if (!m_currentrect.intersects(event->rect())) {
                p.setClipRect(0, 0, width(), hh);
                p.fillRect(QRect(rect().x(), rect().y(), rect().width(), hh), canvas_col);
//                drawFrame(&p, m_fr);
                p.drawPixmap(0, 0, m_pixmap);
            }

            p.setClipRect(0, hh, width(), hh);
            // just go if pixmap valid
            if (!DigiFlip::getPixMan(m_number, index, &pix)) {
                paintFlipPixmap(pix);
                DigiFlip::setPixMan(m_number, index, pix);
            }
            p.drawPixmap(0, hh, *pix);
        }
        p.setClipRect(0, 0, width(), height());
        p.setPen(QPen(QColor(canvas_col), 6));
        int j = rect().top() + hh ;
        p.drawLine(rect().left(), j, rect().right(), j);
    }

    void Digits::resizeEvent(QResizeEvent*)
    {
        int dx1,dx2,dy1,dy2;
        if (width()>height()) {
            dx1=width()/10;
            dy1=height()/40;
            dx2=-width()/10;
            dy2=-height()/40;
        }
        else {
            dx1=width()/40;
            dy1=height()/10;
            dx2=-width()/40;
            dy2=-height()/10;
        }
        m_fr = rect().adjusted(dx1, dy1, dx2, dy2);
        qDebug() << "m_fr" << rect() << m_fr;
        preparePixmap();
    }

    void Digits::updateFrame(int index)
    {

        if (m_animator.state() == QTimeLine::Running)
        {
            if (m_transition == Slide)
                update();
            else if (m_transition == Flip) {
                int hh = height() / 2;
                m_shadowindex = m_animator.currentFrame();
                if (index<=5) {
                    m_currentrect=QRect(rect().x(), rect().y(), rect().width(), hh+1);
                }
                else {
                    m_currentrect=QRect(rect().x(), rect().y()+hh-1, rect().width(), hh+1);
                }
                update(m_currentrect);
            }
            else if (m_transition == Rotate)
                update();
        }
        else {
            qDebug() << "should not arrive here";
        }

    }

    void Digits::paintEvent(QPaintEvent *event)
    {
        Q_UNUSED(event)

        if (m_shadowindex >= 0 )
        {
            if (m_transition == Slide)
                paintSlide();
            else if (m_transition == Flip) {
                flipSkeleton(event);
            }
            else if (m_transition == Rotate)
                paintRotate();
        }
        else
        {
            qDebug() << "paintStatic" << event->rect();
            paintStatic();
        }
    }
 static pixMan m_flipPixmap[5][12]; // 定义结构体成员

    DigiFlip::DigiFlip(const QSize &size, const QString &timeformat, const QString &fontdesc, const QString &pattern, const QString &theme, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, QWidget *parent)
        : QWidget(parent)
    {
        time_format = timeformat;
        _theme = theme;

        // 设置窗口背景
        setAutoFillBackground(true);

        QPalette pal = palette();
        pal.setColor(QPalette::Window, QColor(canvas));
        setPalette(pal);

        // screen in landscape mode
        if (size.width() > size.height()) {

            if ((time_format == "%R") || (time_format == "%H:%M")) {
                m_hour = new Digits(QSize(size.width()/2, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_minute = new Digits(QSize(size.width()/2, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                if (pattern=="flip") {
                    initPixMan(QSize(size.width()/2, size.height()/2));
                }

                QGraphicsScene *digit1 = new QGraphicsScene();
                QGraphicsScene *digit2 = new QGraphicsScene();
                digit1->addWidget(m_hour);
                digit2->addWidget(m_minute);
                mg_hour = new QGraphicsView(digit1, this);
                mg_minute = new QGraphicsView(digit2, this);

            }
            else if ((time_format == "%r")){
                m_hour = new Hour(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 900, nullptr);
                m_minute = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 900, nullptr);
                m_second = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 900, nullptr);
                if (pattern=="flip") {
                    initPixMan(QSize(size.width()/3, size.height()/2));
                }

                mc_hour = new QGraphicsScene();
                mc_minute = new QGraphicsScene();
                mc_second = new QGraphicsScene();
                mc_hour->addWidget(m_hour);
                mc_minute->addWidget(m_minute);
                mc_second->addWidget(m_second);
                mg_hour = new QGraphicsView(mc_hour, this);
                mg_minute = new QGraphicsView(mc_minute, this);
                mg_second = new QGraphicsView(mc_second, this);
                mg_hour->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setStyleSheet("padding:0px;border:0px");
//                mg_hour->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

//                mg_hour->setFixedHeight(size.height());

                mg_hour->rotate(0);
                mg_minute->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setStyleSheet("padding:0px;border:0px");
//                mg_minute->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_minute->setFixedHeight(size.height());

                mg_minute->rotate(0);
                mg_second->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setStyleSheet("padding:0px;border:0px");
//                mg_second->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_second->setFixedHeight(size.height());

                mg_second->rotate(0);
            }
            else {
                m_hour = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_minute = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_second = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 800, nullptr);
                if (pattern=="flip") {
                    initPixMan(QSize(size.width()/3, size.height()/2));
                }

                mc_hour = new QGraphicsScene();
                mc_minute = new QGraphicsScene();
                mc_second = new QGraphicsScene();
                mc_hour->addWidget(m_hour);
                mc_minute->addWidget(m_minute);
                mc_second->addWidget(m_second);
                mg_hour = new QGraphicsView(mc_hour, this);
                mg_minute = new QGraphicsView(mc_minute, this);
                mg_second = new QGraphicsView(mc_second, this);
                mg_hour->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_hour->setStyleSheet("padding:0px;border:0px");
//                mg_hour->setFixedHeight(size.height());

                mg_hour->rotate(0);
                mg_minute->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setStyleSheet("padding:0px;border:0px");
//                mg_minute->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_minute->setFixedHeight(size.height());

                mg_minute->rotate(0);
                mg_second->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setStyleSheet("padding:0px;border:0px");
//                mg_second->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_second->setFixedHeight(size.height());

                mg_second->rotate(0);

            }
        }
        // screen in portriate mode
        else {

            if ((time_format == "%R") || (time_format == "%H:%M")) {
                m_hour = new Digits(QSize(size.width(), size.height()/2), fontdesc, pattern, canvas, frame, digital, daylight, 1800, this);
                m_minute = new Digits(QSize(size.width(), size.height()/2), fontdesc, pattern, canvas, frame, digital, daylight, 1800, this);


            }
            else if ((time_format == "%r")) {
                m_hour = new Hour(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_minute = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_second = new Digits(QSize(size.width()/3, size.height()), fontdesc, pattern, canvas, frame, digital, daylight, 600, nullptr);
                if (pattern=="flip") {
                    initPixMan(QSize(size.width()/3, size.height()/2));
                }
            }
            else {
                m_hour = new Digits(QSize(size.width(), size.height()/3), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_minute = new Digits(QSize(size.width(), size.height()/3), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);
                m_second = new Digits(QSize(size.width(), size.height()/3), fontdesc, pattern, canvas, frame, digital, daylight, 1800, nullptr);


            }
        }

        // 一秒刷新一次.
        connect(&m_timer, &QTimer::timeout, [this]{
            this->updateTime();
        });
        m_timer.start(1000);
 
        QTime t = QTime::currentTime();
        m_hour->setNumber(t.hour());
        m_minute->setNumber(t.minute());
        m_second->setNumber(t.second());
//        updateTime();
 
    }

    DigiFlip::~DigiFlip()
    {
        if (m_timer.isActive()) {
            m_timer.stop();
        }

        deinitPixMan();
    }

    // init pixMan heap.
    void DigiFlip::initPixMan(const QSize &size)
    {
        int i,j;

        for (i=0; i<DIGITS_BUFFER_NUM; i++) {
            for (j=0; j<12; j++) {
                m_flipPixmap[i][j].valid = false;
                m_flipPixmap[i][j].pixmap = new QPixmap(size);
            }
        }
    }

    bool DigiFlip::getPixMan(int num, int index, QPixmap** pixmap)
    {
        *pixmap = m_flipPixmap[num%DIGITS_BUFFER_NUM][index].pixmap;
        return m_flipPixmap[num%DIGITS_BUFFER_NUM][index].valid;
    }

    void DigiFlip::setPixMan(int num, int index, QPixmap* pixmap)
    {
        m_flipPixmap[num%DIGITS_BUFFER_NUM][index].pixmap = pixmap;
        m_flipPixmap[num%DIGITS_BUFFER_NUM][index].valid = true;
    }

    // init pixMan heap.
    void DigiFlip::deinitPixMan()
    {
        int i,j;

        for (i=0; i<DIGITS_BUFFER_NUM; i++) {
            for (j=0; j<12; j++) {
                m_flipPixmap[i][j].valid = false;
                delete m_flipPixmap[i][j].pixmap;
            }
        }
    }

    // 刷新时间.
    void DigiFlip::updateTime()
    {
        QTime t = QTime::currentTime();
        m_hour->flipTo(t.hour());
        m_minute->flipTo(t.minute());
        m_second->flipTo(t.second());
    }

    void DigiFlip::resizeEvent(QResizeEvent* e)
    {
        int digitsWidth, digitsHeight;
        int x, y;

        if (width() > height()) {
            if ((time_format == "%R") || (time_format == "%H:%M")) {
                digitsWidth = width() / 2;
                digitsHeight = digitsWidth * 1.2;

                y = (height() - digitsHeight) / 2;

                mg_hour->resize(digitsWidth, digitsHeight);
                mg_hour->move(0, y);
                mg_hour->show();

                mg_minute->resize(digitsWidth, digitsHeight);
                mg_minute->move(width() / 2, y);
                mg_minute->show();
                mg_second->hide();
            }
            else {
                digitsWidth = width() / 3;
                digitsHeight = digitsWidth * 1.2;

                y = (height() - digitsHeight) / 2;
                m_hour->resize(digitsWidth, height());

                mc_hour->setSceneRect(mc_hour->itemsBoundingRect());
                mg_hour->resize(digitsWidth, height());
                mg_hour->move(0, 0);
//                mg_hour->setFixedHeight(height());
                mg_hour->show();
//                m_hour->move(0, 0);
//                m_hour->show();
                m_minute->resize(digitsWidth, height());
                mc_minute->setSceneRect(mc_hour->itemsBoundingRect());
                mg_minute->resize(digitsWidth, height());
                mg_minute->move(width() / 3, 0);
//                mg_minute->setFixedHeight(height());
                mg_minute->show();
//                m_minute->move(width() / 3, 0);
//                m_minute->show();

                m_second->resize(digitsWidth, height());
                mc_second->setSceneRect(mc_hour->itemsBoundingRect());
                mg_second->resize(digitsWidth, height());
                mg_second->move(width() * 2 / 3, 0);
//                mg_second->setFixedHeight(height());
                mg_second->show();
//                m_second->move(width() * 2 / 3, 0);
//                m_second->show();
            }
        }
        else {
            if ((time_format == "%R") || (time_format == "%H:%M")) {
                digitsHeight = height() / 2;
                digitsWidth = digitsHeight;

                x = (width() - digitsWidth) / 2;

                mg_hour->resize(digitsWidth, digitsHeight);
                mg_hour->move(x, 0);
                mg_hour->show();

                mg_minute->resize(digitsWidth, digitsHeight);
                mg_minute->move(x, height() / 2);
                mg_minute->show();
                mg_second->hide();
            }
            else {
                digitsHeight = height() / 3;
                digitsWidth = digitsHeight;

                x = (width() - digitsWidth) / 2;

                mg_hour->resize(digitsWidth, digitsHeight);
                mg_hour->move(x, 0);
                mg_hour->show();

                mg_minute->resize(digitsWidth, digitsHeight);
                mg_minute->move(x, height() / 3);
                mg_minute->show();

                mg_second->resize(digitsWidth, digitsHeight);
                mg_second->move(x, height() * 2 / 3);
                mg_second->show();
            }
        }

        QWidget::resizeEvent(e);
    }

