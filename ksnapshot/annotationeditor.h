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

#ifndef KSNAPSHOT_ANNOTATIONEDITOR_H
#define KSNAPSHOT_ANNOTATIONEDITOR_H

#include <kdialogbase.h>

#include <tqcolor.h>
#include <tqfont.h>
#include <tqpoint.h>
#include <tqpixmap.h>

#include <vector>

class AnnotationCanvas;
class AnnotationScrollView;
class TQPushButton;
class TQLabel;
class TQSpinBox;
class TQComboBox;
class TDEToolBar;

class KSnapshotAnnotationEditor : public KDialogBase
{
    TQ_OBJECT

public:
    KSnapshotAnnotationEditor(const TQPixmap &image, TQWidget *parent = 0);
    TQPixmap annotatedPixmap() const;

private slots:
    void slotToolSelected(int tool);
    void slotToolSelect();
    void slotToolArrow();
    void slotToolRectangle();
    void slotToolText();
    void slotToolPixelate();
    void slotToolSolidCover();
    void slotToolMarker();
    void slotWidthChanged(int width);
    void slotPixelBlockSizeChanged(int size);
    void slotMarkerSizeChanged(int size);
    void slotDeleteSelectedMarker();
    void slotTextSizeChanged(int size);
    void slotChooseColor();
    void slotChooseFont();
    void slotUndo();
    void slotRedo();
    void slotHistoryChanged(bool canUndo, bool canRedo);
    void slotZoomAction(int action);
    void slotZoomSelected(int index);
    void slotZoomIn();
    void slotZoomOut();
    void slotZoomActualSize();
    void slotZoomFit();

private:
    void updateColorIndicator();
    void updateFontButtonText();
    friend class AnnotationCanvas;

    AnnotationCanvas *m_canvas;
    AnnotationScrollView *m_scrollView;
    TDEToolBar *m_toolBar;
    TQPushButton *m_colorButton;
    TQLabel *m_colorSwatch;
    TQPushButton *m_fontButton;
    TQSpinBox *m_textSize;
    TQSpinBox *m_pixelBlockSize;
    TQSpinBox *m_markerSize;
    TQComboBox *m_zoomCombo;
    TQPushButton *m_undoButton;
    TQPushButton *m_redoButton;
    TQColor m_color;
    TQFont m_textFont;
    int m_width;
};

#endif
