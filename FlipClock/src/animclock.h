#ifndef ANIMCLOCK_H
#define ANIMCLOCK_H

#include <QtCore>
#include <QPainter>
#include <QAction>
#include <QWidget>
#include <QMainWindow>
#include <QTimer>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLayout>

// 绘制数字钟白色背景和数字.
class Digits: public QWidget
{
    Q_OBJECT

public:

    // 数字动效：滑动、翻页和旋转.
    enum {
        Slide,
        Flip,
        Rotate
    };

    Digits(const QSize &size, const QString &fontdesc, const QString &pattern, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, QWidget *parent);
    ~Digits();

    int transition() const;

    // 设置时分秒的数字
    void setNumber(int n);

    // 切换到下一状态.
    void flipTo(int n);

signals:
    void signalShiftLeft(); // 定义信号

private:
    // 绘制数字背景.
    void drawFrame(QPainter *p, const QRect &rect);

    // 绘制数字.
    virtual QPixmap drawDigits(int n, const QRect &rect);

    // 绘制数字图像.
    void preparePixmap();



    // 绘制滑动.
    void paintSlide();


    void paintFlipPixmap(QPixmap *pix);
    virtual void flipSkeleton(QPaintEvent *event);

    // 绘制旋转.
    void paintRotate();

private slots:
    void updateFrame(int);

protected:
    // 绘制静止.
    void paintStatic();

    // 绘制翻页.
    void paintFlip(QPaintEvent *event);
    void resizeEvent(QResizeEvent*) override;
    void paintEvent(QPaintEvent *event) override;

private:
    int m_number;// 数字.
    int m_transition;// 动效.
    int m_shadowindex;
    int m_forceupdate;
    QRect m_currentrect;

    QPixmap m_pixmap;// 当前数字图像.
    QPixmap m_lastPixmap;// 上一幅数字图像.
    QTimeLine m_animator;
    QRect m_fr;

protected:
    int m_whitestrip;
    QRgb canvas_col;
    QRgb frame_col;
    QRgb digi_col;
    QRgb day_col;

    QString font_desc;

};

class Hour : public Digits {
public:

    // 子类带参构造函数，显式调用父类构造函数
    Hour(const QSize &size, const QString &fontdesc, const QString &pattern, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, QWidget *parent) : Digits(size, fontdesc, pattern, canvas, frame, digital, daylight, parent) {
    }
private:

    // 绘制数字.
    QPixmap drawDigits(int n, const QRect &rect) override {
        int scaleFactor = 2;

        QString prefix;
        if (n==12) {
            prefix="PM";
        }
        else if (n>12) {
            prefix="PM";
            n=n-12;
        }
        else {
            prefix="AM";
        }
        // 如果数字只有一位，前置0.
        QString str = QString::number(n);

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

        if (str.length() == 1) {
            fontHeight = scaleFactor * 0.1 * rect.height();

            font.setPixelSize(fontHeight);
            p.setFont(font);
            p.setPen(QColor(day_col));
            if (prefix=="PM")
                p.drawText(QRect(pixmap.rect().width()/6, pixmap.height()/2, pixmap.rect().width()/2, pixmap.height()/2), Qt::AlignVCenter | Qt::AlignLeft, prefix);
            else
                p.drawText(QRect(pixmap.rect().width()/6, 0, pixmap.rect().width()/2, pixmap.height()/2), Qt::AlignVCenter | Qt::AlignLeft, prefix);

        }
        else {
            fontHeight = scaleFactor * 0.07 * rect.height();

            font.setPixelSize(fontHeight);
            p.setFont(font);
            p.setPen(QColor(day_col));
            if (prefix=="PM")
                p.drawText(QRect(pixmap.rect().width()/6, pixmap.height()/2, pixmap.rect().width()/2, pixmap.height()/2), Qt::AlignVCenter | Qt::AlignLeft, prefix);
            else
                p.drawText(QRect(pixmap.rect().width()/6, 0, pixmap.rect().width()/2, pixmap.height()/2), Qt::AlignVCenter | Qt::AlignLeft, prefix);

        }
        p.end();

        return pixmap.scaledToWidth(width(), Qt::SmoothTransformation);
    }

};

struct pixMan {
    bool valid;
    QPixmap *pixmap;
};

class DigiFlip : public QWidget
{
    Q_OBJECT

public:
    DigiFlip(const QSize &size, const QString &timeformat, const QString &fontdesc, const QString &pattern, const QString &theme, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, QWidget *parent = nullptr);
    ~DigiFlip();

    static bool getPixMan(int num, int index, QPixmap** pixmap);
    static void setPixMan(int num, int index, QPixmap* pixmap);

    static void initPixMan(const QSize &size);
    static void deinitPixMan();

public slots:
    void shiftMinute();
    void shiftHour();
    void shiftRound();
    // 刷新时间.
    void updateTime();

protected:
    void resizeEvent(QResizeEvent*) override;

private:
    QTimer m_timer;
    QTime m_t;
    Digits *m_hour;
    Digits *m_minute;
    Digits *m_second;
    QGraphicsScene *mc_hour;
    QGraphicsScene *mc_minute;
    QGraphicsScene *mc_second;
    QGraphicsView *mg_hour;
    QGraphicsView *mg_minute;
    QGraphicsView *mg_second;
    QString time_format;
    int rotation;
};

#endif
