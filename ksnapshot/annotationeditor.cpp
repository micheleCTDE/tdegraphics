/***************************************************************************
 *   This file is part of the TDE project.                                 *
 *                                                                         *
 *   Copyright (C) 2026 Trinity Desktop Project                            *
 *                                                                         *
 *   This library is free software; you can redistribute it and/or         *
 *   modify it under the terms of the GNU General Public License as        *
 *   published by the Free Software Foundation; either version 2 of       *
 *   the License, or (at your option) any later version.                   *
 ***************************************************************************/

#include "annotationeditor.h"

#include <kcolordialog.h>
#include <tdefontdialog.h>
#include <tdelocale.h>
#include <tdeglobal.h>
#include <kiconloader.h>
#include <tdetoolbar.h>
#include <tdetoolbarbutton.h>

#include <tqaccel.h>
#include <tqcursor.h>
#include <tqevent.h>
#include <tqfontmetrics.h>
#include <tqhbox.h>
#include <tqcombobox.h>
#include <tqlabel.h>
#include <tqlayout.h>
#include <tqpainter.h>
#include <tqimage.h>
#include <tqpushbutton.h>
#include <tqscrollview.h>
#include <tqspinbox.h>
#include <tqstringlist.h>
#include <tqtextedit.h>
#include <tqtooltip.h>
#include <tqvbox.h>
#include <tqwhatsthis.h>

#include <algorithm>
#include <cmath>

namespace
{
enum Tool { SelectTool, ArrowTool, RectangleTool, TextTool, PixelateTool, SolidCoverTool,
            MarkerTool };
enum ZoomAction { ZoomInAction = 8, ZoomOutAction, ZoomActualSizeAction, ZoomFitAction };
const unsigned int MaximumHistoryStates = 100;
const int MaximumCanvasDimension = 32767;
const int AnnotationZoomLevels[] = { 0, 25, 50, 100, 200, 400, 800 };

struct Annotation
{
    enum Type { Arrow, Rectangle, Text, Pixelate, SolidCover, Marker };

    Type type;
    TQPoint start;
    TQPoint end;
    TQString text;
    TQColor color;
    int width;
    TQFont font;
    int pixelBlockSize;
    int markerSize;
};

typedef std::vector<Annotation> AnnotationList;
typedef std::vector<AnnotationList> AnnotationHistory;

TQStringList textLines(const TQString &text)
{
    TQStringList lines;
    int start = 0;
    int newline = 0;
    while ((newline = text.find('\n', start)) >= 0) {
        lines.append(text.mid(start, newline - start));
        start = newline + 1;
    }
    lines.append(text.mid(start));
    return lines;
}

TQRect normalizedRect(const TQPoint &first, const TQPoint &second)
{
    TQRect result(first, second);
    result.normalize();
    return result;
}

TQPixmap annotationToolIcon(const TQString &name, const TQString &fallback)
{
    TQPixmap icon = TDEGlobal::iconLoader()->loadIcon(
        name, TDEIcon::Toolbar, TDEIcon::SizeSmallMedium,
        TDEIcon::DefaultState, 0, true);
    if (icon.isNull() && !fallback.isEmpty())
        icon = TDEGlobal::iconLoader()->loadIcon(
            fallback, TDEIcon::Toolbar, TDEIcon::SizeSmallMedium,
            TDEIcon::DefaultState, 0, true);
    return icon;
}

TQRect annotationBounds(const Annotation &annotation)
{
    if (annotation.type == Annotation::Text) {
        const TQFontMetrics metrics(annotation.font);
        const TQStringList lines = textLines(annotation.text);
        int lineWidth = 0;
        for (TQStringList::ConstIterator it = lines.begin(); it != lines.end(); ++it)
            lineWidth = std::max(lineWidth, metrics.width(*it));
        return TQRect(annotation.start.x(), annotation.start.y() - metrics.ascent(),
                      lineWidth, metrics.lineSpacing() * lines.count());
    }
    if (annotation.type == Annotation::Marker) {
        const int half = annotation.markerSize / 2;
        return TQRect(annotation.start.x() - half, annotation.start.y() - half,
                      annotation.markerSize, annotation.markerSize);
    }
    return normalizedRect(annotation.start, annotation.end);
}

bool isRedaction(const Annotation &annotation)
{
    return annotation.type == Annotation::Pixelate ||
           annotation.type == Annotation::SolidCover;
}

void drawMarker(TQPainter &painter, const Annotation &annotation, int number)
{
    const TQRect bounds = annotationBounds(annotation);
    const int brightness = 299 * annotation.color.red() +
                           587 * annotation.color.green() +
                           114 * annotation.color.blue();
    const TQColor contrast = brightness >= 128000 ? TQt::black : TQt::white;
    const int outlineWidth = std::max(1, annotation.markerSize / 24);
    painter.setPen(TQPen(contrast, outlineWidth));
    painter.setBrush(annotation.color);
    painter.drawEllipse(bounds);

    const TQString label = TQString::number(number);
    const int available = std::max(1, annotation.markerSize - 4);
    int fontSize = std::max(1, annotation.markerSize / 2);
    TQFont markerFont(painter.font());
    markerFont.setBold(true);
    markerFont.setPixelSize(fontSize);
    while (fontSize > 1) {
        const TQFontMetrics candidateMetrics(markerFont);
        if (candidateMetrics.width(label) <= available)
            break;
        markerFont.setPixelSize(--fontSize);
    }
    const TQFontMetrics metrics(markerFont);
    painter.setFont(markerFont);
    painter.setPen(contrast);
    painter.setBrush(TQt::NoBrush);
    const int baseline = bounds.center().y() +
                         (metrics.ascent() - metrics.descent()) / 2;
    painter.drawText(bounds.center().x() - metrics.width(label) / 2,
                     baseline, label);
}

class AnnotationTextDialog : public KDialogBase
{
public:
    explicit AnnotationTextDialog(TQWidget *parent)
        : KDialogBase(parent, "annotation_text_dialog", true,
                      i18n("Add Text"), Ok | Cancel, NoDefault, true),
          m_textEdit(0)
    {
        TQVBox *vbox = makeVBoxMainWidget();
        new TQLabel(i18n("Text:"), vbox);
        m_textEdit = new TQTextEdit(vbox);
        m_textEdit->setName("annotation_text");
        m_textEdit->setTextFormat(TQt::PlainText);
        m_textEdit->setWordWrap(TQTextEdit::WidgetWidth);
        m_textEdit->setMinimumSize(320, 120);
        m_textEdit->setFocusPolicy(TQWidget::StrongFocus);
        setFocusProxy(m_textEdit);
        m_textEdit->setFocus();
    }

    TQString text() const { return m_textEdit->text(); }

protected:
    void showEvent(TQShowEvent *event)
    {
        KDialogBase::showEvent(event);
        m_textEdit->setFocus();
    }

    void focusInEvent(TQFocusEvent *event)
    {
        KDialogBase::focusInEvent(event);
        m_textEdit->setFocus();
    }

private:
    TQTextEdit *m_textEdit;
};

void drawArrow(TQPainter &painter, const Annotation &annotation)
{
    painter.setBrush(annotation.color);
    painter.drawLine(annotation.start, annotation.end);
    const double dx = annotation.end.x() - annotation.start.x();
    const double dy = annotation.end.y() - annotation.start.y();
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length < 1.0)
        return;

    const double ux = dx / length;
    const double uy = dy / length;
    const double size = std::min(14.0, std::max(7.0, annotation.width * 4.0));
    TQPointArray head(3);
    head.setPoint(0, annotation.end);
    head.setPoint(1, TQPoint(static_cast<int>(annotation.end.x() - size * (ux + uy * .55)),
                             static_cast<int>(annotation.end.y() - size * (uy - ux * .55))));
    head.setPoint(2, TQPoint(static_cast<int>(annotation.end.x() - size * (ux - uy * .55)),
                             static_cast<int>(annotation.end.y() - size * (uy + ux * .55))));
    painter.drawPolygon(head);
}
}

class AnnotationCanvas : public TQWidget
{
public:
    AnnotationCanvas(const TQPixmap &image, KSnapshotAnnotationEditor *editor,
                     TQWidget *parent)
        : TQWidget(parent), m_image(image), m_editor(editor), m_tool(SelectTool),
          m_selected(-1), m_drawing(false), m_dragging(false),
          m_resizing(false), m_changedDuringDrag(false), m_historyPosition(0), m_scale(1.0),
          m_zoom(1.0), m_fitMode(true), m_viewportSize(500, 300),
          m_scaledImageSize(0, 0), m_offset(0, 0), m_pixelBlockSize(12),
          m_markerSize(32), m_redactionCacheValid(false)
    {
        setName("annotation_canvas");
        setBackgroundMode(TQWidget::NoBackground);
        setMouseTracking(true);
        setFocusPolicy(TQWidget::StrongFocus);
        TQFont annotationFont(font());
        annotationFont.setPointSize(18);
        setFont(annotationFont);
        m_textFont = annotationFont;
        m_history.push_back(m_annotations);
        updateTransform();
    }

    void setViewportSize(const TQSize &size)
    {
        m_viewportSize = size;
        updateTransform();
        update();
    }

    void setZoomPercent(int percent)
    {
        m_fitMode = false;
        const double requested = percent / 100.0;
        const double maximum = maximumZoom();
        m_zoom = std::max(0.10, std::min(requested, maximum));
        updateTransform();
        update();
    }

    int zoomPercent() const
    {
        return static_cast<int>(m_scale * 100.0 + 0.5);
    }

    void fitToWindow()
    {
        m_fitMode = true;
        updateTransform();
        update();
    }

    void setTool(int tool)
    {
        m_tool = tool;
        m_selected = -1;
        setCursor(TQCursor(tool == SelectTool ? TQt::ArrowCursor : TQt::CrossCursor));
        update();
    }

    void setColor(const TQColor &color) { m_color = color; }
    void setWidth(int width) { m_width = width; }
    void setPixelBlockSize(int size) { m_pixelBlockSize = size; }
    void setMarkerSize(int size) { m_markerSize = size; }
    void setTextFont(const TQFont &font) { m_textFont = font; }

    bool canUndo() const { return m_historyPosition > 0; }
    bool canRedo() const { return m_historyPosition + 1 < m_history.size(); }

    void undo()
    {
        if (!canUndo())
            return;
        m_annotations = m_history[--m_historyPosition];
        m_redactionCacheValid = false;
        m_selected = -1;
        update();
        updateHistoryButtons();
    }

    void redo()
    {
        if (!canRedo())
            return;
        m_annotations = m_history[++m_historyPosition];
        m_redactionCacheValid = false;
        m_selected = -1;
        update();
        updateHistoryButtons();
    }

    void deleteSelectedMarker()
    {
        if (m_tool != SelectTool || m_selected < 0 ||
            m_annotations[m_selected].type != Annotation::Marker)
            return;
        m_annotations.erase(m_annotations.begin() + m_selected);
        m_selected = -1;
        recordChange();
        update();
    }

    TQPixmap renderedPixmap() const
    {
        TQPixmap result(redactedPixmap(false));
        if (!result.isNull()) {
            TQPainter painter(&result);
            painter.setFont(font());
            drawAnnotations(painter, false);
        }
        return result;
    }

protected:
    void paintEvent(TQPaintEvent *event)
    {
        const TQRect dirtyRect = event->rect();
        if (m_frameBuffer.size() != dirtyRect.size())
            m_frameBuffer.resize(dirtyRect.size());

        TQPainter framePainter(&m_frameBuffer);
        framePainter.translate(-dirtyRect.x(), -dirtyRect.y());
        framePainter.fillRect(rect(), colorGroup().mid());
        if (!m_image.isNull()) {
            framePainter.fillRect(TQRect(m_offset, m_scaledImageSize), TQt::black);
            framePainter.save();
            framePainter.translate(m_offset.x(), m_offset.y());
            framePainter.scale(m_scale, m_scale);
            framePainter.drawPixmap(0, 0,
                redactedPixmap(m_drawing && isRedaction(m_current)));
            drawAnnotations(framePainter, true);
            if (m_drawing) {
                framePainter.setPen(TQPen(m_current.color, m_current.width));
                if (isRedaction(m_current)) {
                    framePainter.setPen(TQPen(m_current.color, 1, TQt::DashLine));
                    framePainter.setBrush(TQt::NoBrush);
                    framePainter.drawRect(normalizedRect(m_current.start, m_current.end));
                } else if (m_current.type == Annotation::Arrow)
                    drawArrow(framePainter, m_current);
                else
                    framePainter.drawRect(normalizedRect(m_current.start, m_current.end));
            }
            framePainter.restore();
        }
        framePainter.end();

        TQPainter painter(this);
        painter.drawPixmap(dirtyRect.topLeft(), m_frameBuffer);
    }

    void resizeEvent(TQResizeEvent *) { update(); }

    void mousePressEvent(TQMouseEvent *event)
    {
        if (event->button() != TQt::LeftButton || m_image.isNull())
            return;
        if (event->pos().x() < m_offset.x() || event->pos().y() < m_offset.y() ||
            event->pos().x() >= m_offset.x() + m_scaledImageSize.width() ||
            event->pos().y() >= m_offset.y() + m_scaledImageSize.height())
            return;
        const TQPoint point = imagePoint(event->pos());
        setFocus();

        if (m_tool == SelectTool) {
            m_selected = hitTest(point);
            m_dragging = m_selected >= 0;
            m_changedDuringDrag = false;
            m_dragStart = point;
            m_resizing = m_dragging && isRedaction(m_annotations[m_selected]) &&
                         nearResizeHandle(m_annotations[m_selected], point);
            if (m_dragging)
                m_dragOriginal = m_annotations[m_selected];
            update();
            return;
        }

        if (m_tool == TextTool) {
            AnnotationTextDialog dialog(this);
            if (dialog.exec() == TQDialog::Accepted && !dialog.text().isEmpty()) {
                Annotation item;
                item.type = Annotation::Text;
                item.start = point;
                item.end = point;
                item.text = dialog.text();
                item.color = m_color;
                item.width = m_width;
                item.font = m_textFont;
                m_annotations.push_back(item);
                recordChange();
                update();
            }
            return;
        }

        if (m_tool == MarkerTool) {
            Annotation item;
            item.type = Annotation::Marker;
            item.start = point;
            item.end = point;
            item.text = TQString::null;
            item.color = m_color;
            item.width = m_width;
            item.markerSize = std::min(m_markerSize,
                                       std::min(m_image.width(), m_image.height()));
            clampMarkerCenter(item.start, item.markerSize);
            item.end = item.start;
            m_annotations.push_back(item);
            m_selected = static_cast<int>(m_annotations.size()) - 1;
            recordChange();
            update();
            return;
        }

        m_current.type = m_tool == ArrowTool ? Annotation::Arrow
            : m_tool == RectangleTool ? Annotation::Rectangle
            : m_tool == PixelateTool ? Annotation::Pixelate : Annotation::SolidCover;
        m_current.start = point;
        m_current.end = point;
        m_current.text = TQString::null;
        m_current.color = m_color;
        m_current.width = m_width;
        m_current.pixelBlockSize = m_pixelBlockSize;
        m_drawing = true;
        update();
    }

    void mouseMoveEvent(TQMouseEvent *event)
    {
        const TQPoint point = imagePoint(event->pos());
        if (m_drawing) {
            m_current.end = point;
            update();
        } else if (m_dragging && m_selected >= 0) {
            TQPoint delta = point - m_dragStart;
            if (m_resizing) {
                Annotation &item = m_annotations[m_selected];
                item.end = point;
                clampAnnotationPoint(item.end);
                m_changedDuringDrag = m_changedDuringDrag || item.end != m_dragOriginal.end;
                m_redactionCacheValid = false;
                update();
                return;
            }
            TQRect bounds = annotationBounds(m_dragOriginal);
            const int padding = m_dragOriginal.type == Annotation::Arrow
                ? 15 + m_dragOriginal.width : m_dragOriginal.width;
            bounds.addCoords(-padding, -padding, padding, padding);
            delta.setX(clampedDelta(delta.x(), bounds.left(), bounds.right(),
                                    m_image.width(), m_dragOriginal.start.x()));
            delta.setY(clampedDelta(delta.y(), bounds.top(), bounds.bottom(),
                                    m_image.height(), m_dragOriginal.start.y()));
            Annotation &item = m_annotations[m_selected];
            item.start = m_dragOriginal.start + delta;
            item.end = m_dragOriginal.end + delta;
            m_changedDuringDrag = m_changedDuringDrag || !delta.isNull();
            if (isRedaction(item))
                m_redactionCacheValid = false;
            update();
        }
    }

    void mouseReleaseEvent(TQMouseEvent *event)
    {
        if (event->button() != TQt::LeftButton)
            return;
        if (m_drawing) {
            m_current.end = imagePoint(event->pos());
            m_drawing = false;
            if (m_current.start != m_current.end) {
                m_annotations.push_back(m_current);
                recordChange();
            }
            update();
        }
        if (m_dragging) {
            m_dragging = false;
            if (m_changedDuringDrag &&
                (m_annotations[m_selected].start != m_dragOriginal.start ||
                 m_annotations[m_selected].end != m_dragOriginal.end))
                recordChange();
            m_resizing = false;
            update();
        }
    }

private:
    void clampAnnotationPoint(TQPoint &point) const
    {
        point.setX(std::max(0, std::min(point.x(), m_image.width() - 1)));
        point.setY(std::max(0, std::min(point.y(), m_image.height() - 1)));
    }

    void clampMarkerCenter(TQPoint &point, int size) const
    {
        const int leftExtent = size / 2;
        const int rightExtent = size - 1 - leftExtent;
        point.setX(std::max(leftExtent,
                            std::min(point.x(), m_image.width() - 1 - rightExtent)));
        point.setY(std::max(leftExtent,
                            std::min(point.y(), m_image.height() - 1 - rightExtent)));
    }

    bool nearResizeHandle(const Annotation &item, const TQPoint &point) const
    {
        const int tolerance = std::max(2, static_cast<int>(std::ceil(7.0 / m_scale)));
        return std::abs(point.x() - item.end.x()) <= tolerance &&
               std::abs(point.y() - item.end.y()) <= tolerance;
    }

    void applyRedaction(TQImage &image, const Annotation &item) const
    {
        TQRect area = normalizedRect(item.start, item.end) &
                      TQRect(0, 0, image.width(), image.height());
        if (area.isEmpty())
            return;
        if (item.type == Annotation::SolidCover) {
            const TQRgb color = tqRgb(item.color.red(), item.color.green(), item.color.blue());
            for (int y = area.top(); y <= area.bottom(); ++y)
                for (int x = area.left(); x <= area.right(); ++x)
                    image.setPixel(x, y, color);
            return;
        }

        const int block = std::max(2, item.pixelBlockSize);
        for (int top = area.top(); top <= area.bottom(); top += block) {
            const int bottom = std::min(area.bottom(), top + block - 1);
            for (int left = area.left(); left <= area.right(); left += block) {
                const int right = std::min(area.right(), left + block - 1);
                unsigned long red = 0, green = 0, blue = 0, count = 0;
                for (int y = top; y <= bottom; ++y)
                    for (int x = left; x <= right; ++x) {
                        const TQRgb pixel = image.pixel(x, y);
                        red += tqRed(pixel);
                        green += tqGreen(pixel);
                        blue += tqBlue(pixel);
                        ++count;
                    }
                const TQRgb average = tqRgb(red / count, green / count, blue / count);
                for (int y = top; y <= bottom; ++y)
                    for (int x = left; x <= right; ++x) {
                        const int alpha = tqAlpha(image.pixel(x, y));
                        image.setPixel(x, y, tqRgba(tqRed(average), tqGreen(average),
                                                    tqBlue(average), alpha));
                    }
            }
        }
    }

    TQPixmap redactedPixmap(bool includeCurrent) const
    {
        if (!m_redactionCacheValid) {
            m_redactionCache = m_image.convertToImage();
            for (AnnotationList::const_iterator it = m_annotations.begin();
                 it != m_annotations.end(); ++it)
                if (isRedaction(*it))
                    applyRedaction(m_redactionCache, *it);
            m_redactionCacheValid = true;
        }
        TQImage result = m_redactionCache;
        if (includeCurrent)
            applyRedaction(result, m_current);
        return TQPixmap(result);
    }

    int clampedDelta(int delta, int first, int last, int extent, int anchor) const
    {
        const int minimum = -first;
        const int maximum = extent - 1 - last;
        if (minimum <= maximum)
            return std::max(minimum, std::min(delta, maximum));
        return std::max(-anchor, std::min(delta, extent - 1 - anchor));
    }

    void updateTransform()
    {
        if (m_image.isNull()) {
            m_scaledImageSize = TQSize(0, 0);
            return;
        }

        const int viewportWidth = std::max(1, m_viewportSize.width());
        const int viewportHeight = std::max(1, m_viewportSize.height());
        if (m_fitMode) {
            const double sx = static_cast<double>(viewportWidth) / m_image.width();
            const double sy = static_cast<double>(viewportHeight) / m_image.height();
            m_scale = std::min(sx, sy);
            if (m_scale <= 0.0)
                m_scale = 1.0 / std::max(m_image.width(), m_image.height());
        } else {
            m_scale = std::max(0.10, std::min(m_zoom, maximumZoom()));
        }

        const int imageWidth = scaledDimension(m_image.width(), m_scale);
        const int imageHeight = scaledDimension(m_image.height(), m_scale);
        const int contentWidth = std::max(viewportWidth, imageWidth);
        const int contentHeight = std::max(viewportHeight, imageHeight);
        m_scaledImageSize = TQSize(imageWidth, imageHeight);
        m_offset.setX((contentWidth - imageWidth) / 2);
        m_offset.setY((contentHeight - imageHeight) / 2);
        if (size() != TQSize(contentWidth, contentHeight))
            resize(contentWidth, contentHeight);
    }

    int scaledDimension(int dimension, double scale) const
    {
        const double scaled = std::ceil(dimension * scale);
        return std::max(1, std::min(MaximumCanvasDimension,
                                    static_cast<int>(std::min<double>(scaled,
                                        MaximumCanvasDimension))));
    }

    double maximumZoom() const
    {
        if (m_image.isNull())
            return 8.0;
        return std::max(0.10, std::min(8.0,
            std::min(static_cast<double>(MaximumCanvasDimension) / m_image.width(),
                     static_cast<double>(MaximumCanvasDimension) / m_image.height())));
    }

    TQPoint imagePoint(const TQPoint &point) const
    {
        const int x = static_cast<int>(std::floor((point.x() - m_offset.x()) / m_scale));
        const int y = static_cast<int>(std::floor((point.y() - m_offset.y()) / m_scale));
        return TQPoint(std::max(0, std::min(x, m_image.width() - 1)),
                       std::max(0, std::min(y, m_image.height() - 1)));
    }

    int hitTest(const TQPoint &point) const
    {
        for (int i = static_cast<int>(m_annotations.size()) - 1; i >= 0; --i) {
            TQRect bounds = annotationBounds(m_annotations[i]);
            const int tolerance = std::max(1, static_cast<int>(std::ceil(6.0 / m_scale)));
            bounds.addCoords(-tolerance, -tolerance, tolerance, tolerance);
            if (bounds.contains(point))
                return i;
        }
        return -1;
    }

    void drawAnnotations(TQPainter &painter, bool selection) const
    {
        int markerNumber = 0;
        for (unsigned int i = 0; i < m_annotations.size(); ++i) {
            const Annotation &item = m_annotations[i];
            if (item.type == Annotation::Marker) {
                drawMarker(painter, item, ++markerNumber);
                if (selection && static_cast<int>(i) == m_selected) {
                    painter.setPen(TQPen(colorGroup().foreground(), 1, TQt::DashLine));
                    painter.setBrush(TQt::NoBrush);
                    painter.drawRect(annotationBounds(item));
                }
                continue;
            }
            if (isRedaction(item)) {
                if (selection && static_cast<int>(i) == m_selected) {
                    painter.setPen(TQPen(colorGroup().foreground(), 1, TQt::DashLine));
                    painter.setBrush(TQt::NoBrush);
                    painter.drawRect(annotationBounds(item));
                    const int handle = std::max(2, static_cast<int>(std::ceil(5.0 / m_scale)));
                    painter.fillRect(TQRect(item.end.x() - handle, item.end.y() - handle,
                                            handle * 2 + 1, handle * 2 + 1),
                                     colorGroup().foreground());
                }
                continue;
            }
            painter.setPen(TQPen(item.color, item.width));
            painter.setBrush(TQt::NoBrush);
            if (item.type == Annotation::Arrow)
                drawArrow(painter, item);
            else if (item.type == Annotation::Rectangle)
                painter.drawRect(normalizedRect(item.start, item.end));
            else {
                painter.setFont(item.font);
                const TQFontMetrics textMetrics(item.font);
                int baseline = item.start.y();
                const TQStringList lines = textLines(item.text);
                for (TQStringList::ConstIterator it = lines.begin(); it != lines.end(); ++it) {
                    painter.drawText(item.start.x(), baseline, *it);
                    baseline += textMetrics.lineSpacing();
                }
            }

            if (selection && static_cast<int>(i) == m_selected) {
                painter.setPen(TQPen(colorGroup().foreground(), 1, TQt::DashLine));
                painter.setBrush(TQt::NoBrush);
                painter.drawRect(annotationBounds(item));
            }
        }
    }

    void recordChange()
    {
        if (m_historyPosition + 1 < m_history.size())
            m_history.erase(m_history.begin() + m_historyPosition + 1, m_history.end());
        m_history.push_back(m_annotations);
        if (m_history.size() > MaximumHistoryStates)
            m_history.erase(m_history.begin());
        m_historyPosition = m_history.size() - 1;
        m_redactionCacheValid = false;
        updateHistoryButtons();
    }

    void updateHistoryButtons()
    {
        m_editor->slotHistoryChanged(canUndo(), canRedo());
    }

    TQPixmap m_image;
    KSnapshotAnnotationEditor *m_editor;
    AnnotationList m_annotations;
    AnnotationHistory m_history;
    Annotation m_current;
    Annotation m_dragOriginal;
    int m_tool;
    int m_selected;
    bool m_drawing;
    bool m_dragging;
    bool m_changedDuringDrag;
    TQPoint m_dragStart;
    unsigned int m_historyPosition;
    double m_scale;
    double m_zoom;
    bool m_fitMode;
    TQSize m_viewportSize;
    TQSize m_scaledImageSize;
    TQPoint m_offset;
    TQColor m_color;
    TQFont m_textFont;
    int m_width;
    bool m_resizing;
    int m_pixelBlockSize;
    int m_markerSize;
    mutable bool m_redactionCacheValid;
    mutable TQImage m_redactionCache;
    TQPixmap m_frameBuffer;
};

class AnnotationScrollView : public TQScrollView
{
public:
    explicit AnnotationScrollView(TQWidget *parent)
        : TQScrollView(parent), m_canvas(0)
    {
        setName("annotation_scroll_view");
        setResizePolicy(TQScrollView::Manual);
        setHScrollBarMode(TQScrollView::Auto);
        setVScrollBarMode(TQScrollView::Auto);
        setMinimumSize(500, 300);
    }

    void setCanvas(AnnotationCanvas *canvas)
    {
        m_canvas = canvas;
        addChild(canvas);
        syncCanvasGeometry();
    }

    void syncCanvasGeometry()
    {
        if (!m_canvas)
            return;
        m_canvas->setViewportSize(viewport()->size());
        resizeContents(m_canvas->width(), m_canvas->height());
        updateScrollBars();
    }

protected:
    void viewportResizeEvent(TQResizeEvent *event)
    {
        TQScrollView::viewportResizeEvent(event);
        syncCanvasGeometry();
    }

private:
    AnnotationCanvas *m_canvas;
};

KSnapshotAnnotationEditor::KSnapshotAnnotationEditor(const TQPixmap &image,
                                                       TQWidget *parent)
    : KDialogBase(parent, "ksnapshot_annotation_editor", true,
                  i18n("Annotate Snapshot"), Ok | Cancel, Ok, true),
      m_canvas(0), m_scrollView(0), m_toolBar(0), m_colorButton(0), m_colorSwatch(0),
      m_fontButton(0), m_textSize(0), m_pixelBlockSize(0), m_markerSize(0), m_zoomCombo(0),
      m_undoButton(0), m_redoButton(0),
      m_color(TQt::red), m_width(3)
{
    TQVBox *vbox = makeVBoxMainWidget();
    m_toolBar = new TDEToolBar(vbox, "annotation_tools", false, false);
    m_toolBar->setIconText(TDEToolBar::IconOnly);
    m_toolBar->setIconSize(TDEIcon::SizeSmallMedium);
    m_toolBar->setMovingEnabled(false);
    m_toolBar->setFlat(true);
    m_toolBar->setMargin(1);
    m_toolBar->setMaximumHeight(32);

    const TQString toolTips[] = {
        i18n("Select and move annotations (Ctrl+1, Delete removes a selected marker)"),
        i18n("Draw an arrow (Ctrl+2)"),
        i18n("Draw a rectangle (Ctrl+3)"),
        i18n("Add text (Ctrl+4)"),
        i18n("Pixelate a selected region (Ctrl+5)"),
        i18n("Cover a selected region with a solid color (Ctrl+6)"),
        i18n("Add a numbered marker (Ctrl+7)")
    };
    const TQString whatsThis[] = {
        i18n("Select an annotation to move it."),
        i18n("Draw an arrow on the snapshot."),
        i18n("Draw a rectangle on the snapshot."),
        i18n("Add a text annotation to the snapshot."),
        i18n("Replace the selected region with visible pixel blocks."),
        i18n("Replace the selected region with an opaque solid color."),
        i18n("Add numbered markers in click order. Select a marker and press Delete to remove it.")
    };
    const TQPixmap icons[] = {
        annotationToolIcon("move", TQString::null),
        annotationToolIcon("1rightarrow", "arrowforward"),
        annotationToolIcon("rectangle", "view_fit_window"),
        annotationToolIcon("text", TQString::null),
        annotationToolIcon("colorize", "snap_to_grid"),
        annotationToolIcon("color_fill", "fill"),
        annotationToolIcon("bookmark_add", "list-add")
    };
    for (int i = 0; i < 7; ++i) {
        const int id = i + 1;
        m_toolBar->insertButton(icons[i], id, TQ_SIGNAL(clicked(int)), this,
                                TQ_SLOT(slotToolSelected(int)), true, toolTips[i]);
        m_toolBar->setToggle(id);
        TDEToolBarButton *button = m_toolBar->getButton(id);
        button->setName(i == SelectTool ? "annotation_select"
                        : i == ArrowTool ? "annotation_arrow"
                        : i == RectangleTool ? "annotation_rectangle"
                        : i == TextTool ? "annotation_text_tool"
                        : i == PixelateTool ? "annotation_pixelate"
                        : i == SolidCoverTool ? "annotation_solid_cover"
                                              : "annotation_marker");
        TQWhatsThis::add(button, whatsThis[i]);
    }
    m_toolBar->setButton(SelectTool + 1, true);

    m_toolBar->insertSeparator();
    const TQString zoomTips[] = {
        i18n("Zoom in (Ctrl+=)"), i18n("Zoom out (Ctrl+-)"),
        i18n("Actual size (100%, Ctrl+0)"), i18n("Fit to window (Ctrl+F)")
    };
    const TQPixmap zoomIcons[] = {
        annotationToolIcon("zoom-in", "viewmag+"),
        annotationToolIcon("zoom-out", "viewmag-"),
        annotationToolIcon("zoom-original", "viewmag1"),
        annotationToolIcon("zoom-fit-best", "view_fit_window")
    };
    for (int i = 0; i < 4; ++i) {
        const int id = ZoomInAction + i;
        m_toolBar->insertButton(zoomIcons[i], id, TQ_SIGNAL(clicked(int)), this,
                                TQ_SLOT(slotZoomAction(int)), true, zoomTips[i]);
        TDEToolBarButton *button = m_toolBar->getButton(id);
        button->setName(i == 0 ? "annotation_zoom_in"
                        : i == 1 ? "annotation_zoom_out"
                        : i == 2 ? "annotation_zoom_actual"
                                 : "annotation_zoom_fit");
        TQWhatsThis::add(button, zoomTips[i]);
    }

    TQHBox *controls = new TQHBox(vbox);
    controls->setSpacing(4);
    controls->setMaximumHeight(34);
    TQLabel *colorLabel = new TQLabel(i18n("Color:"), controls);
    m_colorButton = new TQPushButton(i18n("Choose..."), controls);
    colorLabel->setBuddy(m_colorButton);
    m_colorSwatch = new TQLabel(controls);
    m_colorSwatch->setName("annotation_color_swatch");
    m_colorSwatch->setFixedSize(20, 20);
    m_colorSwatch->setFrameStyle(TQFrame::Panel | TQFrame::Sunken);
    m_colorSwatch->setPaletteBackgroundColor(m_color);
    TQWhatsThis::add(m_colorSwatch,
                    i18n("Current color used for new annotations."));
    TQToolTip::add(m_colorSwatch,
                  i18n("Current annotation color: %1").arg(m_color.name()));
    TQToolTip::add(m_colorButton, i18n("Choose annotation color (Ctrl+Shift+C)"));
    TQWhatsThis::add(m_colorButton,
                    i18n("Choose the color used for new annotations."));
    connect(m_colorButton, TQ_SIGNAL(clicked()), this, TQ_SLOT(slotChooseColor()));

    new TQLabel(i18n("Line width:"), controls);
    TQSpinBox *width = new TQSpinBox(1, 32, 1, controls);
    width->setName("annotation_width");
    width->setMaximumWidth(48);
    width->setValue(m_width);
    TQToolTip::add(width, i18n("Width of new arrows and rectangles."));
    connect(width, TQ_SIGNAL(valueChanged(int)), this, TQ_SLOT(slotWidthChanged(int)));

    m_fontButton = new TQPushButton(i18n("Text font..."), controls);
    m_fontButton->setName("annotation_font");
    TQWhatsThis::add(m_fontButton,
                    i18n("Choose the font used for new text annotations."));
    TQToolTip::add(m_fontButton, i18n("Choose text font (Ctrl+Shift+F)"));
    connect(m_fontButton, TQ_SIGNAL(clicked()), this, TQ_SLOT(slotChooseFont()));

    new TQLabel(i18n("Text size:"), controls);
    m_textSize = new TQSpinBox(6, 200, 1, controls);
    m_textSize->setName("annotation_text_size");
    m_textSize->setMaximumWidth(48);
    m_textSize->setValue(18);
    TQWhatsThis::add(m_textSize,
                    i18n("Font size used for new text annotations."));
    TQToolTip::add(m_textSize, i18n("Text annotation size in points."));
    connect(m_textSize, TQ_SIGNAL(valueChanged(int)),
            this, TQ_SLOT(slotTextSizeChanged(int)));

    new TQLabel(i18n("Pixel block:"), controls);
    m_pixelBlockSize = new TQSpinBox(2, 64, 1, controls);
    m_pixelBlockSize->setName("annotation_pixel_block_size");
    m_pixelBlockSize->setMaximumWidth(48);
    m_pixelBlockSize->setValue(12);
    TQToolTip::add(m_pixelBlockSize,
                  i18n("Pixel block size used for new pixelation regions."));
    TQWhatsThis::add(m_pixelBlockSize,
                    i18n("Choose the size of the square blocks used to pixelate new regions."));
    connect(m_pixelBlockSize, TQ_SIGNAL(valueChanged(int)),
            this, TQ_SLOT(slotPixelBlockSizeChanged(int)));

    new TQLabel(i18n("Marker size:"), controls);
    m_markerSize = new TQSpinBox(16, 96, 2, controls);
    m_markerSize->setName("annotation_marker_size");
    m_markerSize->setMaximumWidth(48);
    m_markerSize->setValue(32);
    TQToolTip::add(m_markerSize, i18n("Size of new numbered markers."));
    TQWhatsThis::add(m_markerSize,
                    i18n("Choose the diameter of newly inserted numbered markers."));
    connect(m_markerSize, TQ_SIGNAL(valueChanged(int)),
            this, TQ_SLOT(slotMarkerSizeChanged(int)));

    m_undoButton = new TQPushButton(i18n("Undo"), controls);
    m_redoButton = new TQPushButton(i18n("Redo"), controls);
    m_undoButton->setName("annotation_undo");
    m_redoButton->setName("annotation_redo");
    TQWhatsThis::add(m_undoButton, i18n("Undo the last annotation change."));
    TQWhatsThis::add(m_redoButton,
                    i18n("Redo the last undone annotation change."));
    TQToolTip::add(m_undoButton, i18n("Undo (Ctrl+Z)"));
    TQToolTip::add(m_redoButton, i18n("Redo (Ctrl+Y)"));
    m_undoButton->setEnabled(false);
    m_redoButton->setEnabled(false);
    connect(m_undoButton, TQ_SIGNAL(clicked()), this, TQ_SLOT(slotUndo()));
    connect(m_redoButton, TQ_SIGNAL(clicked()), this, TQ_SLOT(slotRedo()));

    TQLabel *zoomLabel = new TQLabel(i18n("Zoom:"), controls);
    m_zoomCombo = new TQComboBox(false, controls);
    m_zoomCombo->setName("annotation_zoom_level");
    m_zoomCombo->insertItem(i18n("Fit to Window"));
    m_zoomCombo->insertItem(i18n("25%"));
    m_zoomCombo->insertItem(i18n("50%"));
    m_zoomCombo->insertItem(i18n("100%"));
    m_zoomCombo->insertItem(i18n("200%"));
    m_zoomCombo->insertItem(i18n("400%"));
    m_zoomCombo->insertItem(i18n("800%"));
    m_zoomCombo->setCurrentItem(0);
    m_zoomCombo->setMaximumWidth(112);
    zoomLabel->setBuddy(m_zoomCombo);
    TQToolTip::add(m_zoomCombo, i18n("Set the image zoom level."));
    TQWhatsThis::add(m_zoomCombo,
                    i18n("Choose a zoom level or fit the snapshot to the window."));
    connect(m_zoomCombo, TQ_SIGNAL(activated(int)),
            this, TQ_SLOT(slotZoomSelected(int)));

    m_scrollView = new AnnotationScrollView(vbox);
    m_canvas = new AnnotationCanvas(image, this, 0);
    m_scrollView->setCanvas(m_canvas);
    m_canvas->setColor(m_color);
    m_canvas->setWidth(m_width);
    m_canvas->setPixelBlockSize(m_pixelBlockSize->value());
    m_canvas->setMarkerSize(m_markerSize->value());
    m_textFont = m_canvas->font();
    m_textSize->setValue(m_textFont.pointSize());
    m_canvas->setTextFont(m_textFont);
    updateFontButtonText();

    TQAccel *accelerators = new TQAccel(this);
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_Z),
                              this, TQ_SLOT(slotUndo()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_Y),
                              this, TQ_SLOT(slotRedo()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_1),
                              this, TQ_SLOT(slotToolSelect()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_2),
                              this, TQ_SLOT(slotToolArrow()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_3),
                              this, TQ_SLOT(slotToolRectangle()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_4),
                              this, TQ_SLOT(slotToolText()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_5),
                              this, TQ_SLOT(slotToolPixelate()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_6),
                              this, TQ_SLOT(slotToolSolidCover()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_7),
                              this, TQ_SLOT(slotToolMarker()));
    accelerators->connectItem(accelerators->insertItem(Key_Delete),
                              this, TQ_SLOT(slotDeleteSelectedMarker()));
    accelerators->connectItem(accelerators->insertItem(CTRL + SHIFT + Key_C),
                              this, TQ_SLOT(slotChooseColor()));
    accelerators->connectItem(accelerators->insertItem(CTRL + SHIFT + Key_F),
                              this, TQ_SLOT(slotChooseFont()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_Equal),
                              this, TQ_SLOT(slotZoomIn()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_Minus),
                              this, TQ_SLOT(slotZoomOut()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_0),
                              this, TQ_SLOT(slotZoomActualSize()));
    accelerators->connectItem(accelerators->insertItem(CTRL + Key_F),
                              this, TQ_SLOT(slotZoomFit()));
    resize(850, 650);
}

TQPixmap KSnapshotAnnotationEditor::annotatedPixmap() const
{
    return m_canvas->renderedPixmap();
}

void KSnapshotAnnotationEditor::slotToolSelected(int tool)
{
    tool -= 1;
    if (tool < SelectTool || tool > MarkerTool)
        return;
    for (int i = SelectTool; i <= MarkerTool; ++i)
        m_toolBar->setButton(i + 1, i == tool);
    m_canvas->setTool(tool);
}

void KSnapshotAnnotationEditor::slotToolSelect()
{
    slotToolSelected(SelectTool + 1);
}

void KSnapshotAnnotationEditor::slotToolArrow()
{
    slotToolSelected(ArrowTool + 1);
}

void KSnapshotAnnotationEditor::slotToolRectangle()
{
    slotToolSelected(RectangleTool + 1);
}

void KSnapshotAnnotationEditor::slotToolText()
{
    slotToolSelected(TextTool + 1);
}

void KSnapshotAnnotationEditor::slotToolPixelate()
{
    slotToolSelected(PixelateTool + 1);
}

void KSnapshotAnnotationEditor::slotToolSolidCover()
{
    slotToolSelected(SolidCoverTool + 1);
}

void KSnapshotAnnotationEditor::slotToolMarker()
{
    slotToolSelected(MarkerTool + 1);
}

void KSnapshotAnnotationEditor::slotWidthChanged(int width)
{
    m_width = width;
    m_canvas->setWidth(width);
}

void KSnapshotAnnotationEditor::slotPixelBlockSizeChanged(int size)
{
    m_canvas->setPixelBlockSize(size);
}

void KSnapshotAnnotationEditor::slotMarkerSizeChanged(int size)
{
    m_canvas->setMarkerSize(size);
}

void KSnapshotAnnotationEditor::slotDeleteSelectedMarker()
{
    m_canvas->deleteSelectedMarker();
}

void KSnapshotAnnotationEditor::slotChooseColor()
{
    TQColor color = m_color;
    if (KColorDialog::getColor(color, this) == TQDialog::Accepted) {
        m_color = color;
        updateColorIndicator();
        m_canvas->setColor(color);
    }
}

void KSnapshotAnnotationEditor::slotTextSizeChanged(int size)
{
    m_textFont.setPointSize(size);
    m_canvas->setTextFont(m_textFont);
    updateFontButtonText();
}

void KSnapshotAnnotationEditor::slotChooseFont()
{
    TQFont font = m_textFont;
    if (TDEFontDialog::getFont(font, false, this) == TQDialog::Accepted) {
        m_textFont = font;
        if (m_textFont.pointSize() > 0)
            m_textSize->setValue(m_textFont.pointSize());
        m_canvas->setTextFont(m_textFont);
        updateFontButtonText();
    }
}

void KSnapshotAnnotationEditor::updateColorIndicator()
{
    m_colorSwatch->setPaletteBackgroundColor(m_color);
    TQToolTip::add(m_colorSwatch,
                  i18n("Current annotation color: %1").arg(m_color.name()));
}

void KSnapshotAnnotationEditor::updateFontButtonText()
{
    TQToolTip::add(m_fontButton,
                  i18n("Choose text font (Ctrl+Shift+F). Current font: %1, %2 pt")
                  .arg(m_textFont.family()).arg(m_textFont.pointSize()));
}

void KSnapshotAnnotationEditor::slotUndo() { m_canvas->undo(); }
void KSnapshotAnnotationEditor::slotRedo() { m_canvas->redo(); }

void KSnapshotAnnotationEditor::slotHistoryChanged(bool canUndo, bool canRedo)
{
    m_undoButton->setEnabled(canUndo);
    m_redoButton->setEnabled(canRedo);
}

void KSnapshotAnnotationEditor::slotZoomAction(int action)
{
    switch (action) {
    case ZoomInAction: slotZoomIn(); break;
    case ZoomOutAction: slotZoomOut(); break;
    case ZoomActualSizeAction: slotZoomActualSize(); break;
    case ZoomFitAction: slotZoomFit(); break;
    default: break;
    }
}

void KSnapshotAnnotationEditor::slotZoomSelected(int index)
{
    if (index < 0 || index >= static_cast<int>(sizeof(AnnotationZoomLevels) /
                                                sizeof(AnnotationZoomLevels[0])))
        return;
    if (index == 0)
        m_canvas->fitToWindow();
    else
        m_canvas->setZoomPercent(AnnotationZoomLevels[index]);
    m_scrollView->syncCanvasGeometry();
    if (index > 0) {
        const int actualZoom = m_canvas->zoomPercent();
        int nearest = 1;
        int nearestDistance = std::abs(actualZoom - AnnotationZoomLevels[nearest]);
        for (int i = 2; i < static_cast<int>(sizeof(AnnotationZoomLevels) /
                                             sizeof(AnnotationZoomLevels[0])); ++i) {
            const int distance = std::abs(actualZoom - AnnotationZoomLevels[i]);
            if (distance < nearestDistance) {
                nearest = i;
                nearestDistance = distance;
            }
        }
        if (nearest != index)
            m_zoomCombo->setCurrentItem(nearest);
    }
}

void KSnapshotAnnotationEditor::slotZoomIn()
{
    int index = m_zoomCombo->currentItem();
    if (index == 0)
        index = 3;
    else
        index = std::min(index + 1, m_zoomCombo->count() - 1);
    m_zoomCombo->setCurrentItem(index);
    slotZoomSelected(index);
}

void KSnapshotAnnotationEditor::slotZoomOut()
{
    int index = m_zoomCombo->currentItem();
    if (index == 0)
        index = 2;
    else
        index = std::max(1, index - 1);
    m_zoomCombo->setCurrentItem(index);
    slotZoomSelected(index);
}

void KSnapshotAnnotationEditor::slotZoomActualSize()
{
    m_zoomCombo->setCurrentItem(3);
    slotZoomSelected(3);
}

void KSnapshotAnnotationEditor::slotZoomFit()
{
    m_zoomCombo->setCurrentItem(0);
    slotZoomSelected(0);
}

#include "annotationeditor.moc"
