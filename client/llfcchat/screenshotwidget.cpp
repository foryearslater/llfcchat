#include "ScreenshotWidget.h"
#include <QGuiApplication>
#include <QScreen>
#include <QApplication>

ScreenshotWidget::ScreenshotWidget(QWidget *parent) : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);

    QScreen *screen = QGuiApplication::primaryScreen();
    background = screen->grabWindow(0);
    resize(screen->size());
}

void ScreenshotWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.drawPixmap(0, 0, background);

    painter.setBrush(QColor(0, 0, 0, 160));
    painter.drawRect(rect());

    if (isSelecting) {
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.drawPixmap(selectionArea, background, selectionArea);

        painter.setPen(QPen(Qt::red, 2));
        painter.drawRect(selectionArea);

        QString sizeText = QString("%1×%2").arg(selectionArea.width()).arg(selectionArea.height());
        painter.setPen(Qt::white);
        painter.drawText(selectionArea.bottomRight() + QPoint(5, 15), sizeText);
    }
}

void ScreenshotWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        origin = event->pos();
        endpoint = event->pos();
        isSelecting = true;
        update();
    }
}

void ScreenshotWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (isSelecting) {
        endpoint = event->pos();
        selectionArea = QRect(origin, endpoint).normalized();
        update();
    }
}

void ScreenshotWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        isSelecting = false;
        if (selectionArea.width() > 10 && selectionArea.height() > 10) {
            emit screenshotCaptured(background.copy(selectionArea));
        }
        close();
    }
}

void ScreenshotWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit cancelled();
        close();
    }
}

QPixmap ScreenshotWidget::getSelectedImage() const
{
    return background.copy(selectionArea);
}
