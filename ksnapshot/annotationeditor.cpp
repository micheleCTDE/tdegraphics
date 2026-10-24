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
#include <tqlabel.h>
#include <tqlayout.h>
#include <tqpainter.h>
#include <tqpushbutton.h>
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
enum Tool { SelectTool, ArrowTool, RectangleTool, TextTool };
const unsigned int MaximumHistoryStates = 100;

struct Annotation
{
    enum Type { Arrow, Rectangle, Text };

    Type type;
    TQPoint start;
    TQPoint end;
    TQString text;
    TQColor color;
    int width;
    TQFont font;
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
    return normalizedRect(annotation.start, annotation.end);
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
          m_changedDuringDrag(false), m_historyPosition(0), m_scale(1.0),
          m_offset(0, 0)
    {
        setName("annotation_canvas");
        setMinimumSize(500, 300);
        setMouseTracking(true);
        setFocusPolicy(TQWidget::StrongFocus);
        TQFont annotationFont(font());
        annotationFont.setPointSize(18);
        setFont(annotationFont);
        m_textFont = annotationFont;
        m_history.push_back(m_annotations);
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
    void setTextFont(const TQFont &font) { m_textFont = font; }

    bool canUndo() const { return m_historyPosition > 0; }
    bool canRedo() const { return m_historyPosition + 1 < m_history.size(); }

    void undo()
    {
        if (!canUndo())
            return;
        m_annotations = m_history[--m_historyPosition];
        m_selected = -1;
        update();
        updateHistoryButtons();
    }

    void redo()
    {
        if (!canRedo())
            return;
        m_annotations = m_history[++m_historyPosition];
        m_selected = -1;
        update();
        updateHistoryButtons();
    }

    TQPixmap renderedPixmap() const
    {
        TQPixmap result(m_image);
        if (!result.isNull()) {
            TQPainter painter(&result);
            painter.setFont(font());
            drawAnnotations(painter, false);
        }
        return result;
    }

protected:
    void paintEvent(TQPaintEvent *)
    {
        TQPainter painter(this);
        painter.fillRect(rect(), colorGroup().mid());
        if (m_image.isNull())
            return;

        updateTransform();
        const int w = static_cast<int>(m_image.width() * m_scale);
        const int h = static_cast<int>(m_image.height() * m_scale);
        painter.fillRect(TQRect(m_offset, TQSize(w, h)), TQt::black);
        painter.save();
        painter.translate(m_offset.x(), m_offset.y());
        painter.scale(m_scale, m_scale);
        painter.drawPixmap(0, 0, m_image);
        drawAnnotations(painter, true);
        if (m_drawing) {
            painter.setPen(TQPen(m_current.color, m_current.width));
            if (m_current.type == Annotation::Arrow)
                drawArrow(painter, m_current);
            else
                painter.drawRect(normalizedRect(m_current.start, m_current.end));
        }
        painter.restore();
    }

    void resizeEvent(TQResizeEvent *) { update(); }

    void mousePressEvent(TQMouseEvent *event)
    {
        if (event->button() != TQt::LeftButton || m_image.isNull())
            return;
        const TQSize imageSize(static_cast<int>(m_image.width() * m_scale),
                              static_cast<int>(m_image.height() * m_scale));
        if (event->pos().x() < m_offset.x() || event->pos().y() < m_offset.y() ||
            event->pos().x() >= m_offset.x() + imageSize.width() ||
            event->pos().y() >= m_offset.y() + imageSize.height())
            return;
        const TQPoint point = imagePoint(event->pos());
        setFocus();

        if (m_tool == SelectTool) {
            m_selected = hitTest(point);
            m_dragging = m_selected >= 0;
            m_changedDuringDrag = false;
            m_dragStart = point;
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

        m_current.type = m_tool == ArrowTool ? Annotation::Arrow : Annotation::Rectangle;
        m_current.start = point;
        m_current.end = point;
        m_current.text = TQString::null;
        m_current.color = m_color;
        m_current.width = m_width;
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
            update();
        }
    }

private:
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
        const double sx = static_cast<double>(width()) / m_image.width();
        const double sy = static_cast<double>(height()) / m_image.height();
        m_scale = std::min(sx, sy);
        if (m_scale <= 0.0)
            m_scale = 1.0;
        m_offset.setX((width() - static_cast<int>(m_image.width() * m_scale)) / 2);
        m_offset.setY((height() - static_cast<int>(m_image.height() * m_scale)) / 2);
    }

    TQPoint imagePoint(const TQPoint &point) const
    {
        const int x = static_cast<int>((point.x() - m_offset.x()) / m_scale);
        const int y = static_cast<int>((point.y() - m_offset.y()) / m_scale);
        return TQPoint(std::max(0, std::min(x, m_image.width() - 1)),
                       std::max(0, std::min(y, m_image.height() - 1)));
    }

    int hitTest(const TQPoint &point) const
    {
        for (int i = static_cast<int>(m_annotations.size()) - 1; i >= 0; --i) {
            TQRect bounds = annotationBounds(m_annotations[i]);
            bounds.addCoords(-6, -6, 6, 6);
            if (bounds.contains(point))
                return i;
        }
        return -1;
    }

    void drawAnnotations(TQPainter &painter, bool selection) const
    {
        for (unsigned int i = 0; i < m_annotations.size(); ++i) {
            const Annotation &item = m_annotations[i];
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
    TQPoint m_offset;
    TQColor m_color;
    TQFont m_textFont;
    int m_width;
};

KSnapshotAnnotationEditor::KSnapshotAnnotationEditor(const TQPixmap &image,
                                                       TQWidget *parent)
    : KDialogBase(parent, "ksnapshot_annotation_editor", true,
                  i18n("Annotate Snapshot"), Ok | Cancel, Ok, true),
      m_canvas(0), m_toolBar(0), m_colorButton(0), m_colorSwatch(0),
      m_fontButton(0), m_textSize(0), m_undoButton(0), m_redoButton(0),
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
        i18n("Select and move annotations (Ctrl+1)"),
        i18n("Draw an arrow (Ctrl+2)"),
        i18n("Draw a rectangle (Ctrl+3)"),
        i18n("Add text (Ctrl+4)")
    };
    const TQString whatsThis[] = {
        i18n("Select an annotation to move it."),
        i18n("Draw an arrow on the snapshot."),
        i18n("Draw a rectangle on the snapshot."),
        i18n("Add a text annotation to the snapshot.")
    };
    const TQPixmap icons[] = {
        annotationToolIcon("move", TQString::null),
        annotationToolIcon("1rightarrow", "arrowforward"),
        annotationToolIcon("rectangle", "view_fit_window"),
        annotationToolIcon("text", TQString::null)
    };
    for (int i = 0; i < 4; ++i) {
        const int id = i + 1;
        m_toolBar->insertButton(icons[i], id, TQ_SIGNAL(clicked(int)), this,
                                TQ_SLOT(slotToolSelected(int)), true, toolTips[i]);
        m_toolBar->setToggle(id);
        TDEToolBarButton *button = m_toolBar->getButton(id);
        button->setName(i == SelectTool ? "annotation_select"
                        : i == ArrowTool ? "annotation_arrow"
                        : i == RectangleTool ? "annotation_rectangle"
                                             : "annotation_text_tool");
        TQWhatsThis::add(button, whatsThis[i]);
    }
    m_toolBar->setButton(SelectTool + 1, true);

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

    m_canvas = new AnnotationCanvas(image, this, vbox);
    m_canvas->setColor(m_color);
    m_canvas->setWidth(m_width);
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
    accelerators->connectItem(accelerators->insertItem(CTRL + SHIFT + Key_C),
                              this, TQ_SLOT(slotChooseColor()));
    accelerators->connectItem(accelerators->insertItem(CTRL + SHIFT + Key_F),
                              this, TQ_SLOT(slotChooseFont()));
    resize(850, 650);
}

TQPixmap KSnapshotAnnotationEditor::annotatedPixmap() const
{
    return m_canvas->renderedPixmap();
}

void KSnapshotAnnotationEditor::slotToolSelected(int tool)
{
    tool -= 1;
    if (tool < SelectTool || tool > TextTool)
        return;
    for (int i = SelectTool; i <= TextTool; ++i)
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

void KSnapshotAnnotationEditor::slotWidthChanged(int width)
{
    m_width = width;
    m_canvas->setWidth(width);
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

#include "annotationeditor.moc"
