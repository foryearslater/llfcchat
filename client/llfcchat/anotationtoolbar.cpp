#include "anotationtoolbar.h"
#include <QHBoxLayout>
#include <QPushButton>
// AnnotationToolbar.h
#include <QMouseEvent>
#include <QWidget>
#include <cmath>

AnnotationToolbar::AnnotationToolbar(const QPixmap &screenshot, QWidget *parent)
    : QWidget(parent), baseImage(screenshot), currentImage(screenshot)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setupToolbar();
    setFixedSize(currentImage.size());
}

void AnnotationToolbar::setupToolbar()
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setAlignment(Qt::AlignTop | Qt::AlignRight);

    QPushButton *closeBtn = new QPushButton("关闭", this);
    closeBtn->setStyleSheet(
        "QPushButton {"
        "  background: #f44336;"
        "  color: white;"
        "  border: none;"
        "  padding: 8px 16px;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background: #e53935; }"
    );
    connect(closeBtn, &QPushButton::clicked, this, &AnnotationToolbar::close);

    QPushButton *saveBtn = new QPushButton("保存", this);
    saveBtn->setStyleSheet(
        "QPushButton {"
        "  background: #4CAF50;"
        "  color: white;"
        "  border: none;"
        "  padding: 8px 16px;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover { background: #45a049; }"
    );
    connect(saveBtn, &QPushButton::clicked, [this]() {
        emit annotationFinished(currentImage);
        close();
    });
    layout->addWidget(closeBtn);
    layout->addWidget(saveBtn);
}

void AnnotationToolbar::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.drawPixmap(0, 0, currentImage);
}

void AnnotationToolbar::mousePressEvent(QMouseEvent *event)
{
    lastPos = event->pos();
}

void AnnotationToolbar::mouseMoveEvent(QMouseEvent *event)
{
    currentPos = event->pos();
}

void AnnotationToolbar::mouseReleaseEvent(QMouseEvent *event)
{
    QPainter painter(&currentImage);
    painter.setPen(QPen(penColor, penWidth));

    switch (currentTool) {
    case Pen:
        painter.drawLine(lastPos, event->pos());
        break;
    case Arrow:
        drawArrow(painter, lastPos, event->pos());
        break;
    case Rectangle:
        painter.drawRect(QRect(lastPos, event->pos()));
        break;
    }

    update();
    lastPos = QPoint();
}

void AnnotationToolbar::drawArrow(QPainter &painter, const QPoint &start, const QPoint &end)
{
    painter.drawLine(start, end);
    double angle = atan2(end.y()-start.y(), end.x()-start.x());
    QPointF arrowP1 = end + QPointF(sin(angle + M_PI/3) * 10, cos(angle + M_PI/3) * 10);
    QPointF arrowP2 = end + QPointF(sin(angle + M_PI - M_PI/3) * 10, cos(angle + M_PI - M_PI/3) * 10);
    painter.drawLine(end, arrowP1.toPoint());
    painter.drawLine(end, arrowP2.toPoint());
}
