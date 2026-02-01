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

    Digits(const QSize &size, const QString &fontdesc, const QString &pattern, QRgb &canvas, QRgb &frame, QRgb &digital, QRgb &daylight, int period, QWidget *parent);

    int transition() const;

    // 设置时分秒的数字
    void setNumber(int n);

    // 切换到下一状态.
    void flipTo(int n);

private:
    // 绘制数字背景.
    void drawFrame(QPainter *p, const QRect &rect);

    // 绘制数字.
    QPixmap drawDigits(int n, const QRect &rect);

    // 绘制数字图像.
    void preparePixmap();

    // 绘制静止.
    void paintStatic();

    // 绘制滑动.
    void paintSlide();

    // 绘制翻页.
    void paintFlip(QPaintEvent *event);
    void paintFlipPixmap(QPixmap *pix);
    void flipSkeleton(QPaintEvent *event);

    // 绘制旋转.
    void paintRotate();

private slots:
    void updateFrame(int);

protected:
    void resizeEvent(QResizeEvent*) override;

    void paintEvent(QPaintEvent *event) override;

private:
    int m_number;// 数字.
    int m_transition;// 动效.
    int m_shadowindex;
    int m_whitestrip;
    int m_forceupdate;
    QRect m_currentrect;

    QPixmap m_pixmap;// 当前数字图像.
    QPixmap m_lastPixmap;// 上一幅数字图像.
    QTimeLine m_animator;
    QRect m_fr;

    QRgb canvas_col;
    QRgb frame_col;
    QRgb digi_col;
    QRgb day_col;

    QString font_desc;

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

    static bool getPixMan(int num, int index, QPixmap** pixmap);
    static void setPixMan(int num, int index, QPixmap* pixmap);

    void initPixMan(const QSize &size);
private:
    // 刷新时间.
    void updateTime();

protected:
    void resizeEvent(QResizeEvent*) override;

private:
    QTimer m_timer;
    Digits *m_hour;
    Digits *m_minute;
    Digits *m_second;
    QGraphicsScene *mc_hour;
    QGraphicsScene *mc_minute;
    QGraphicsScene *mc_second;
    QGraphicsView *mg_hour;
    QGraphicsView *mg_minute;
    QGraphicsView *mg_second;
    QVBoxLayout* vlayout;
    QHBoxLayout* hlayout;
    QString time_format;
    QString _theme;
    QRgb canvas_col;
};

#endif
