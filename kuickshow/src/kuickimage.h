/****************************************************************************
** $Id: .emacs,v 1.3 2002/02/20 15:06:53 gis Exp $
**
** Created : 2002
**
** Copyright (C) 2002 Carsten Pfeiffer <pfeiffer@kde.org> 
**
****************************************************************************/

#ifndef KUICKIMAGE_H
#define KUICKIMAGE_H

#include <tqimage.h>
#include <tqobject.h>

#include <kurl.h>

#include "kuickdata.h"
#include "kuickfile.h"

// #include those AFTER TQt-includes!
#include <Imlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
// #include <X11/extensions/shape.h>


class KuickImage : public TQObject
{
  TQ_OBJECT
  

public:
  enum ResizeMode { FAST, SMOOTH };

  KuickImage( const KuickFile * file, ImlibImage *im, ImlibData *id );
  ~KuickImage();

  int 		width() 	const { return myWidth;   }
  int 		height()	const { return myHeight;  }
  int 		originalWidth() const { return myOrigWidth; }
  int 		originalHeight() const { return myOrigHeight; }

  void 		resize( int width, int height, KuickImage::ResizeMode mode );
  void 		restoreOriginalSize();
  void 		rotate( Rotation rot ) { flipRotate(rot); }
  void 		flip( FlipMode flipMode ) { flipRotate( FlipRotation::fromFlipMode(flipMode) ); }
  void 		flipRotate( FlipRotation fr );
  bool 		flipRotateAbs( FlipRotation fr );
  ImlibImage *	imlibImage()	const { return myIm.im; }
  Pixmap& 	pixmap();
  void 		renderPixmap();
  const KuickFile& file()       const { return *myFile; }
  const KURL& url()             const { return myFile->url(); }

  void		setDirty( bool d )    { myIsDirty = d;    }
  bool		isDirty()       const { return myIsDirty; }
  Rotation	absRotation()   const { return myIm.orient.rot; }
  bool		flipMode()      const { return myIm.orient.flip; }

  TQImage* toTQImage() const; // Note: caller must delete returned image
  static ImlibImage* fromTQImage(ImlibData *id, TQImage &image);

private:
  // Image with its attached dihedral state, to track rotation and flipping
  struct ImOrientedImage
  {
    ImlibImage *im;
    FlipRotation orient;
  };

  void fastResize( int newWidth, int newHeight );
  bool smoothResize( int width, int height );
  void saveOrigImage();
  void restoreSavedImage();
  void orientSavedImage();
  void flipRotateImage(ImOrientedImage *image, FlipRotation fr);

  const KuickFile * myFile;

  int 		myWidth;
  int 		myHeight;
  int 		myOrigWidth;
  int 		myOrigHeight;

  ImlibData  * 	myId;
  Pixmap 	myPixmap;
  bool 		myIsDirty;

  ImOrientedImage myIm;
  ImOrientedImage mySavedIm;

signals:
  void 		startRendering();
  void 		stoppedRendering();
};


#endif // KUICKIMAGE_H
