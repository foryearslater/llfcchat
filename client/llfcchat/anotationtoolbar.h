#ifndef ANNOTATIONTOOLBAR_H
#define ANNOTATIONTOOLBAR_H

#include <QWidget>
#include <QPixmap>
#include <QPainter>
#include <QToolButton>
#include <QMouseEvent>
class AnnotationToolbar : public QWidget
{
    Q_OBJECT
public:
    explicit AnnotationToolbar(const QPixmap &screenshot, QWidget *parent = nullptr);

    enum ToolType { Pen, Arrow, Rectangle, Text, Undo };

signals:
    void annotationFinished(const QPixmap &result);
    void cancelled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void setupToolbar();
    void drawArrow(QPainter &painter, const QPoint &start, const QPoint &end);
    QPoint lastPos;
    QPoint currentPos;
    QPixmap baseImage;
    QPixmap currentImage;
    ToolType currentTool = Pen;
    QColor penColor = Qt::red;
    int penWidth = 3;
    QList<QPixmap> undoStack;
};

#endif // ANNOTATIONTOOLBAR_H
