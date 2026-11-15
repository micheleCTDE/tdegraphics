
/*
   Copyright (c) 2003,2004,2005 Clarence Dang <dang@kde.org>
   All rights reserved.

   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   1. Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
   2. Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.

   THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
   IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
   OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
   IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
   INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
   NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
   DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
   THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
   (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
   THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/


#ifndef __kpfloodfill_h__
#define __kpfloodfill_h__

#include <tqimage.h>
#include <tqvaluelist.h>
#include <tqvaluevector.h>

#include <kpcolor.h>

class TQPixmap;

class kpFloodFill
{
public:
    kpFloodFill (TQPixmap *pixmap, int x, int y,
                 const kpColor &color,
                 int processedColorSimilarity);
    ~kpFloodFill ();

    int size () const;
    
    kpColor color () const { return m_color; }
    int processedColorSimilarity () const { return m_processedColorSimilarity; }

    // you should call [prepareColorToChange(),[prepare(),[fill()]]]
    bool prepareColorToChange ();

    // (only valid after prepareColorToChange())
    kpColor colorToChange () const { return m_colorToChange; };

    bool prepare ();
    TQRect boundingRect () const;  // only valid after prepare()

    bool fill ();

private:
    TQPixmap *m_pixmapPtr;
    int m_x, m_y;
    kpColor m_color;
    int m_processedColorSimilarity;

    int m_initState;

    TQRect m_boundingRect;

    struct FillLine
    {
        FillLine (int y = -1, int x1 = -1, int x2 = -1)
            : m_y (y), m_x1 (x1), m_x2 (x2)
        {
        }

        static int size ()
        {
            return sizeof (FillLine);
        }
        
        int m_y, m_x1, m_x2;
    };

    int fillLinesListSize (const TQValueList <kpFloodFill::FillLine> &fillLines) const;
    
    void addLine (int y, int x1, int x2);
    kpColor pixelColor (int x, int y, bool *beenHere = nullptr) const;
    bool shouldGoTo (int x, int y) const;
    void findAndAddLines (const FillLine &fillLine, int dy);
    int findMinX (int y, int x) const;
    int findMaxX (int y, int x) const;

    TQValueList <FillLine> m_fillLines;

    // Init info
    TQImage m_image;
    TQValueVector < TQValueList <FillLine> > m_fillLinesCache;
    kpColor m_colorToChange;
};

#endif  // __kpfloodfill_h__
