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
 
    Digits::Digits(const QSize &size, const QString &fontdesc, const QString &pattern, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, QWidget *parent)
        : QWidget(parent)
        , m_number(0)
        , canvas_col(canvas)
        , frame_col(frame)
        , digi_col(digital)
        , day_col(daylight)
    {
        int period;
        font_desc=fontdesc;

        m_shadowindex = -1;
        if(pattern=="flip") {
            m_transition = Flip;
            m_whitestrip = 0;
            m_forceupdate = 1;
            period = 900;
        }
        else if (pattern == "slide") {
            m_transition = Slide;
            period = 500;
        }
        else {
            m_transition = Rotate;
            period = 500;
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
            m_shadowindex = -1;
            update();
        }
    }
 
    // 切换到下一状态.
    void Digits::flipTo(int n)
    {

        if (m_number != n)
        {
            qDebug() << "animation start" << m_number << n;
            m_number = qBound(0, n, 99);
            m_lastPixmap = m_pixmap;
            m_shadowindex = 0;
            preparePixmap();

            if (m_transition==Flip) {
                m_currentrect=QRect(rect().x(), rect().y(), rect().width(), rect().height()/2+1);
                update(m_currentrect);
            }
            else {
                update();
            }
        }
        else {
            emit signalShiftLeft();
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
        int fontHeight;
        if (rect.width()>rect.height())
            fontHeight = scaleFactor * 0.7 * rect.height();
        else
            fontHeight = scaleFactor * 0.7 * rect.width();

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
        if (m_transition==Flip) {
 
            QPainter p;
            p.begin(&m_pixmap);

            p.fillRect(rect(), QColor(canvas_col));

            // move drawFrame here
            drawFrame(&p, m_fr);
            p.drawPixmap(0, 0, drawDigits(m_number, rect()));
            p.end();
        }
        else  {
            m_pixmap.fill(Qt::transparent);

            QPainter p;
            p.begin(&m_pixmap);

            p.drawPixmap(0, 0, drawDigits(m_number, rect()));
            p.end();
        }

    }
 
    // 绘制静止.
    void Digits::paintStatic()
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor(canvas_col));

        drawFrame(&p, m_fr);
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
        drawFrame(&p, m_fr);
        p.setClipRect(m_fr);
        //sets the clip region to the given rectangle using the given clip operation
 
        int y = height() * m_shadowindex / 10;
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

        int w = width();
        int hw = width() / 2;
        int hh = height() / 2;

        int index = m_shadowindex;
        if (index <= 5)
        {
            // redraw lower half when there is first time update
            if (m_whitestrip==0)  {

                    qDebug() << "first rotate";
                    m_whitestrip = 1;

                    p.fillRect(QRect(rect().x(), hh, w, hh+1), canvas_col);
                    p.drawPixmap(0, 0, m_lastPixmap);
            }

            // draw upper half image
            p.fillRect(QRect(rect().x(), rect().y(), w, hh+1), canvas_col);
            p.setClipRect(0, 0, w, hh*(index+1)/6);
            p.drawPixmap(0, 0, m_pixmap);
            if (index<5) {
                p.setClipRect(0, 0, w, hh);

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
                p.fillRect(QRect(rect().x(), rect().y(), w, hh+1), canvas_col);
//                drawFrame(&p, m_fr);
                p.drawPixmap(0, 0, m_pixmap);
            }
            else {

                p.setClipRect(0, hh, width(), hh);
                p.fillRect(QRect(rect().x(), rect().y()+hh, w, hh+1), canvas_col);
                p.setClipRect(0, hh*(index-5)/6, w, hh);
                p.drawPixmap(0, -hh, m_lastPixmap);

            if (index<10) {
                p.setClipRect(0, hh*(index-1)/5, w, hh*(11-index)/6);
//                drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
//                p.drawPixmap(0, 0, m_lastPixmap);
                p.setClipRect(0, hh, w, hh);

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
                // m_shadowindex == 10
                p.setClipRect(0, hh, w, hh);
//                drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
                p.drawPixmap(0, 0, m_pixmap);
            }
            }
        }

        p.setClipRect(0, 0, w, height());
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

        int w = pix->width();
        int hw = pix->width() / 2;
        int hh = pix->height() ;

        // behind is the new pixmap
        QRect fr = m_fr;
        int index = m_shadowindex;
        p.fillRect(0,0,w, hh, canvas_col);

        if (index <= 5)
        {
            if (index==5) {
                 p.setClipRect(0, 0, w, hh*(index+1)/6);

                 //            drawFrame(&p, m_fr);
                 p.drawPixmap(0, 0, m_pixmap);
            }
            else {

                p.setClipRect(0, hh*(index+1)/6, w, hh);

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
                p.setClipRect(0, hh*(index-5)/6, w, hh);
//            drawFrame(&p, m_fr);

                // the bottom part is still the old pixmap
                p.drawPixmap(0, -hh, m_lastPixmap);

                p.setClipRect(0, 0, w, hh*(index-5)/6);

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
                p.setClipRect(0, 0, w, hh);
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
        drawFrame(&p, m_fr);
        p.setClipRect(m_fr);
 
        int angle1 = -180 * m_shadowindex / 10;
        int angle2 = 180 - 180 * m_shadowindex / 10;
        int angle = (m_shadowindex <= 5) ? angle1 : angle2;
        QPixmap pix = (m_shadowindex <= 5) ? m_lastPixmap : m_pixmap;
 
        QTransform transform;
        transform.translate(width() / 2, height() / 2);
        transform.rotate(angle, Qt::XAxis);
 
        p.setTransform(transform);
        p.drawPixmap(-width() / 2, -height() / 2, pix);
    }

    // 绘制翻页.
    void Digits::flipSkeleton(QPaintEvent *event)
    {

#if 0
        if (m_whitestrip==0) {
            qDebug() << "first rotate";
            m_whitestrip = 1;
            paintStatic();
        }
#endif
        return paintFlip(event);

        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setRenderHint(QPainter::Antialiasing, true);

        int w = width();
        int hh = height() / 2;
        QPixmap * pix;

        int index = m_shadowindex;
        if (index <= 5)
        {
            p.setClipRect(0, 0, w, hh);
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
                p.setClipRect(0, 0, w, hh);
                p.fillRect(QRect(rect().x(), rect().y(), w, hh), canvas_col);
//                drawFrame(&p, m_fr);
                p.drawPixmap(0, 0, m_pixmap);
            }
            else {

            p.setClipRect(0, hh, w, hh);
            // just go if pixmap valid
            if (!DigiFlip::getPixMan(m_number, index, &pix)) {
                paintFlipPixmap(pix);
                DigiFlip::setPixMan(m_number, index, pix);
            }
            p.drawPixmap(0, hh, *pix);

            if (index==10)
                m_shadowindex = -1;
            }
        }

        p.setClipRect(0, 0, w, height());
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
        preparePixmap();
    }

    void Digits::updateFrame(int index)
    {

        if (m_animator.state() == QTimeLine::Running)
        {
            if (m_transition == Slide) {
                m_shadowindex = m_animator.currentFrame();
                update();
            }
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
            else if (m_transition == Rotate) {
                m_shadowindex = m_animator.currentFrame();
                update();
            }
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
            if (m_transition == Slide) {
                paintSlide();
                if (++m_shadowindex>10) {
                    m_shadowindex = -1;
                    emit signalShiftLeft();
                    return;
                }

                update();
            }
            else if (m_transition == Flip) {
                paintFlip(event);
                if (++m_shadowindex>10) {
                    m_shadowindex = -1;
                    emit signalShiftLeft();
                    return;
                }

                if (m_shadowindex<=5) {
                    m_currentrect=QRect(rect().x(), rect().y(), rect().width(), rect().height()/2+1);
                }
                else {
                    m_currentrect=QRect(rect().x(), rect().y()+rect().height()/2-1, rect().width(), rect().height()/2+1);
                }

                update(m_currentrect);
            }
            else if (m_transition == Rotate) {
                paintRotate();
                if (++m_shadowindex>10) {
                    m_shadowindex = -1;
                    emit signalShiftLeft();
                    return;
                }

                update();
            }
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

        // 设置窗口背景
        setAutoFillBackground(true);

        QPalette pal = palette();
        pal.setColor(QPalette::Window, QColor(canvas));
        setPalette(pal);

        rotation = 0;
        if (theme=="clockwise") {
            rotation = 90;
        }
        else if (theme=="counterclockwise") {
            rotation = 270;
        }

        int w = size.width();
        int h = size.height();

        // screen in landscape mode
        m_second = NULL;
        if (w > h) {

            if ((time_format == "%R") || (time_format == "%H:%M")) {
                m_hour = new Hour(QSize(w/2, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                m_minute = new Digits(QSize(w/2, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);

                mc_hour = new QGraphicsScene();
                mc_minute = new QGraphicsScene();

                mc_hour->addWidget(m_hour);
                mc_minute->addWidget(m_minute);

                mg_hour = new QGraphicsView(mc_hour, this);
                mg_minute = new QGraphicsView(mc_minute, this);

                mg_hour->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_hour->setStyleSheet("padding:0px;border:0px");
                mg_hour->rotate(rotation);
                mg_minute->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setStyleSheet("padding:0px;border:0px");
                mg_minute->rotate(rotation);

            }
            else {
                if ((time_format == "%r")){
                    m_hour = new Hour(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                }
                else {
                    m_hour = new Digits(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                }

                m_minute = new Digits(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                m_second = new Digits(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);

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

                mg_hour->rotate(rotation);
                mg_minute->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_minute->setStyleSheet("padding:0px;border:0px");
//                mg_minute->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_minute->setFixedHeight(size.height());

                mg_minute->rotate(rotation);
                mg_second->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
                mg_second->setStyleSheet("padding:0px;border:0px");
//                mg_second->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
//                mg_second->setFixedHeight(size.height());

                mg_second->rotate(rotation);
            }

        }
        // screen in portriate mode
        else {

            if ((time_format == "%R") || (time_format == "%H:%M")) {
                m_hour = new Digits(QSize(w, h/2), fontdesc, pattern, canvas, frame, digital, daylight,  this);
                m_minute = new Digits(QSize(w, h/2), fontdesc, pattern, canvas, frame, digital, daylight,  this);
            }
            else if ((time_format == "%r")) {
                m_hour = new Hour(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight,  nullptr);
                m_minute = new Digits(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                m_second = new Digits(QSize(w/3, h), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                if (pattern=="flip") {
                    initPixMan(QSize(w/3, h/2));
                }
            }
            else {
                m_hour = new Digits(QSize(w, h/3), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                m_minute = new Digits(QSize(w, h/3), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
                m_second = new Digits(QSize(w, h/3), fontdesc, pattern, canvas, frame, digital, daylight, nullptr);
            }
        }

        // daisy chain connect
        if (m_second) {
            connect(m_second, SIGNAL(signalShiftLeft()), this, SLOT(shiftMinute()));
        }
        connect(m_minute, SIGNAL(signalShiftLeft()), this, SLOT(shiftHour()));
        connect(m_hour, SIGNAL(signalShiftLeft()), this, SLOT(shiftRound()));

        QTime t = QTime::currentTime();
        m_hour->setNumber(t.hour());
        m_minute->setNumber(t.minute());
        if (m_second) {
             m_second->setNumber(t.second());
        }

        QTimer::singleShot(1000, this, SLOT(updateTime()));
    }

    void DigiFlip::shiftMinute()
    {
        m_minute->flipTo(m_t.minute());
    }

    void DigiFlip::shiftHour()
    {
        m_hour->flipTo(m_t.hour());
    }

    void DigiFlip::shiftRound()
    {
        QTimer::singleShot(300, this, SLOT(updateTime()));
    }

    DigiFlip::~DigiFlip()
    {
        if (m_timer.isActive()) {
            m_timer.stop();
        }

        // should release some scene objects here??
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
        m_t = QTime::currentTime();

        if (m_second)
            m_second->flipTo(m_t.second());
        else
            m_minute->flipTo(m_t.minute());
    }

    void DigiFlip::resizeEvent(QResizeEvent* e)
    {
        int digitsWidth, digitsHeight;
        int x, y;

        qDebug() << "DigiFlip resize event" << this->width() << this->height();
        if (width() > height()) {
            if ((time_format == "%R") || (time_format == "%H:%M")) {
                digitsWidth = width() / 2;
                digitsHeight = digitsWidth * 1.2;

                y = (height() - digitsHeight) / 2;
                mg_hour->resize(digitsWidth, height());
                mg_minute->resize(digitsWidth, height());

                if (rotation==90) {
                    m_hour->resize(height(), digitsWidth);
                    m_minute->resize(height(), digitsWidth);
                    mg_hour->move(width() / 2, 0);
                    mg_minute->move(0, 0);

                }
                else if(rotation==270) {
                    m_hour->resize(height(), digitsWidth);
                    m_minute->resize(height(), digitsWidth);
                    mg_hour->move(0, 0);
                    mg_minute->move(width() / 2, 0);
                }
                else {
                    m_hour->resize(digitsWidth, height());
                    m_minute->resize(digitsWidth, height());
                    mg_hour->move(0, 0);
                    mg_minute->move(width() / 2, 0);
                }

                mc_hour->setSceneRect(mc_hour->itemsBoundingRect());
                mc_minute->setSceneRect(mc_hour->itemsBoundingRect());
                mg_hour->show();
                mg_minute->show();
            }
            else {
                digitsWidth = width() / 3;
                digitsHeight = digitsWidth * 1.2;

                y = (height() - digitsHeight) / 2;

                mg_hour->resize(digitsWidth, height());
                mg_minute->resize(digitsWidth, height());
                mg_second->resize(digitsWidth, height());

                if (rotation==90) {
                    m_hour->resize(height(), digitsWidth);
                    m_minute->resize(height(), digitsWidth);
                    m_second->resize(height(), digitsWidth);
                    mg_hour->move(width() * 2 / 3, 0);
                    mg_minute->move(width() / 3, 0);
                    mg_second->move(0, 0);
                }
                else if (rotation==270) {
                    m_hour->resize(height(), digitsWidth);
                    m_minute->resize(height(), digitsWidth);
                    m_second->resize(height(), digitsWidth);
                    mg_hour->move(0, 0);
                    mg_minute->move(width() / 3, 0);
                    mg_second->move(width() * 2 / 3, 0);

                }
                else {
                    m_hour->resize(digitsWidth, height());
                    m_minute->resize(digitsWidth, height());
                    m_second->resize(digitsWidth, height());

                    mg_hour->move(0, 0);
                    mg_minute->move(width() / 3, 0);
                    mg_second->move(width() * 2 / 3, 0);
                }

                mc_hour->setSceneRect(mc_hour->itemsBoundingRect());
                mc_minute->setSceneRect(mc_hour->itemsBoundingRect());
                mc_second->setSceneRect(mc_hour->itemsBoundingRect());

                mg_hour->show();
                mg_minute->show();
                mg_second->show();
                qDebug() << "size" << mg_hour->width() << mg_hour->height();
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

