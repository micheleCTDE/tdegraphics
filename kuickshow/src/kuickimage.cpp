#include "kuickimage.h"

KuickImage::KuickImage( const KuickFile * file, ImlibImage *im, ImlibData *id)
    : TQObject( 0L, 0L )
{
    myFile       = file;
    myId         = id;
    myPixmap     = 0L;
    myWidth      = im->rgb_width;
    myHeight     = im->rgb_height;

    myOrigWidth  = myWidth;
    myOrigHeight = myHeight;
    myIsDirty    = true;
    myIm.im      = im;
    myIm.rot     = ROT_0;
    myIm.flip    = false;
    myOrigIm.im  = nullptr;
}

KuickImage::~KuickImage()
{
    if ( myPixmap )
    {
	Imlib_free_pixmap( myId, myPixmap );
	myPixmap = 0L;
    }

    if ( myOrigIm.im )
    {
	// In this case, the original image loaded from file is in 'myOrigIm.im' while
	// 'myIm.im' contains a copy made out of it. There is no point in keeping
	// 'myIm.im' in the imlib cache, so use 'Imlib_kill_image' for it
	Imlib_destroy_image( myId, myOrigIm.im );
	Imlib_kill_image( myId, myIm.im );
    }
    else
    {
	// In this case, the original image loaded from file is in 'myIm.im'.
	// Keep in the internal 'imlib' cache in case we need to reload it.
	Imlib_destroy_image( myId, myIm.im );
    }
}

Pixmap& KuickImage::pixmap()
{
    if ( myIsDirty )
	renderPixmap();

    return myPixmap;
}

void KuickImage::renderPixmap()
{
    if ( !myIsDirty )
	return;

//     tqDebug("### rendering: %s", myFilename.latin1());

    if ( myPixmap )
    {
	Imlib_free_pixmap( myId, myPixmap );
	myPixmap = 0L;
    }

    emit startRendering();

// #ifndef NDEBUG
//     struct timeval tms1, tms2;
//     gettimeofday( &tms1, NULL );
// #endif

    Imlib_render( myId, myIm.im, myWidth, myHeight );
    myPixmap = Imlib_move_image( myId, myIm.im );

// #ifndef NDEBUG
//     gettimeofday( &tms2, NULL );
//     tqDebug("*** rendering image: %s, took %ld ms", myFilename.latin1(),
//            (tms2.tv_usec - tms1.tv_usec)/1000);
// #endif

    emit stoppedRendering();

    myIsDirty = false;
}

void KuickImage::rotateImage(ImlibImage *image, Rotation rot)
{
    if (rot == ROT_180)
    {
	// rotate 180 degrees
	Imlib_flip_image_horizontal(myId, image);
	Imlib_flip_image_vertical(myId, image);
    }
    else if (rot == ROT_90 || rot == ROT_270)
    {
	// 'Imlib_rotate_image' does not rotate an image but actually
	// transpose it against the top-left/bottom-right diagonal.
	Imlib_rotate_image(myId, image, 0);
	if (rot == ROT_90)
	{
	    // rotate 90 degrees
	    Imlib_flip_image_horizontal(myId, image);
	}
	else if (rot == ROT_270)
	{
	    // rotate 270 degrees
	    Imlib_flip_image_vertical(myId, image);
	}
    }
}

void KuickImage::rotate(Rotation rot)
{
    rotateImage(myIm.im, rot);
    if (rot == ROT_90 || rot == ROT_270)
    {
	tqSwap(myWidth, myHeight);
    }
    myIm.rot = (Rotation)((!myIm.flip ? (myIm.rot + rot) : (myIm.rot - rot + 4)) % 4);
    myIsDirty = true;
}

bool KuickImage::rotateAbs(Rotation rot)
{
    if (myIm.rot == rot)
    {
	return false;
    }

    int diff = (rot - myIm.rot + 4) % 4;
    rotate((Rotation)diff);
    return true;
}

void KuickImage::flip(FlipMode flipMode)
{
    if (flipMode & FlipHorizontal)
    {
	Imlib_flip_image_horizontal(myId, myIm.im);
	myIm.flip = !myIm.flip;
    }
    if (flipMode & FlipVertical)
    {
	Imlib_flip_image_vertical(myId, myIm.im);
	myIm.flip = !myIm.flip;
	myIm.rot = (Rotation)((myIm.rot + 2) % 4);
    }

    myIsDirty = true;
}

bool KuickImage::flipAbs(int mode)
{
    Rotation reqRot = (mode & FlipVertical) ? ROT_180 : ROT_0;
    bool reqFlip = (mode == FlipHorizontal) || (mode == FlipVertical);
    bool changed = false;
    if (myIm.flip ^ reqFlip)
    {
	flip(FlipHorizontal);
	changed = true;
    }
    int diff = ((!myIm.flip ? (reqRot - myIm.rot) : (myIm.rot - reqRot)) + 4 ) % 4;
    if (diff != 0)
    {
	rotate((Rotation)diff);
	changed = true;
    }
    return changed;
}


void KuickImage::restoreOriginalSize()
{
    restoreOrigImage();
    myWidth = myOrigWidth;
    myHeight = myOrigHeight;
    if (myIm.rot == ROT_90 || myIm.rot == ROT_270)
    {
	tqSwap(myWidth, myHeight);
    }
    myIsDirty = true;
}

void KuickImage::resize( int width, int height, KuickImage::ResizeMode mode )
{
    if ( myWidth == width && myHeight == height )
	return;

    if ( mode == KuickImage::SMOOTH )
    {
	if ( !smoothResize( width, height ) )
	    fastResize( width, height );
    }
    else
    {
	fastResize( width, height );
    }
}


void KuickImage::fastResize( int width, int height )
{
    // tqDebug("-- fastResize: %i x %i", width, height );

    // lazy resizing (only done when rendering pixmap)
    myWidth   = width;
    myHeight  = height;
    myIsDirty = true;
}

bool KuickImage::smoothResize( int newWidth, int newHeight )
{
    // Save original image to enhance quality of multiple smooth resizing
    saveOrigImage();
    // Orient original image to match current image state
    orientOrigImage();

    TQImage *image = getNewTQImage();
    // Note: TQImage::ScaleMin seems to have a bug (off-by-one, sometimes results in width being 1 pixel too small)
    TQImage scaledImage = image->smoothScale(newWidth, newHeight, TQImage::ScaleFree);
    delete image;

    ImlibImage *newIm = toImage(myId, scaledImage);
    if (newIm)
    {
	myIm.im = newIm;
	myWidth = newWidth;
	myHeight = newHeight;
	myIsDirty = true;
	return true;
    }

    // If the resize operation failes, restore the original image
    // to make sure we still show something on the screen
    restoreOrigImage();
    return false;
}

// Store a reference to 'myIm.im' in 'myOrigIm.im' before modifying it, so we
// can keep using the original-resolution pixels in smoothResize().
void KuickImage::saveOrigImage()
{
    if (myOrigIm.im)
    {
	return;
    }
    myOrigIm = myIm;
    myIm.im = nullptr;
}

void KuickImage::restoreOrigImage()
{
    if (!myOrigIm.im)
    {
	return;
    }
    orientOrigImage();
    // 'myIm.im' contains a copy made out of 'myOrigIm.im', there is no point in keeping
    // 'myIm.im' in the imlib cache, so use 'Imlib_kill_image' for it
    Imlib_kill_image(myId, myIm.im);
    myIm = myOrigIm;
    myOrigIm.im = nullptr;
}

// Rotate/flip 'myOrigIm' to match the current orientation of 'myIm'
void KuickImage::orientOrigImage()
{
    if (!myOrigIm.im || (myOrigIm.rot == myIm.rot && myOrigIm.flip == myIm.flip))
    {
	return;
    }
    if (myOrigIm.flip ^ myIm.flip)
    {
	Imlib_flip_image_horizontal(myId, myOrigIm.im);
	myOrigIm.flip = !myOrigIm.flip;
    }
    if (myOrigIm.rot != myIm.rot)
    {
	int diff = ((!myIm.flip ? (myIm.rot - myOrigIm.rot) : (myOrigIm.rot - myIm.rot)) + 4) % 4;
	rotateImage(myOrigIm.im, (Rotation)diff);
	myOrigIm.rot = myIm.rot;
    }
}

TQImage* KuickImage::getNewTQImage() const
{
    ImlibImage *im = myOrigIm.im;
    int w = im->rgb_width;
    int h = im->rgb_height;

    TQImage *image = new TQImage(w, h, 32);
    uchar *rgb = im->rgb_data;
    TQRgb **destImageData = reinterpret_cast<TQRgb**>(image->jumpTable());

    int byteIndex = 0;
    int destLineIndex = 0;
    int destByteIndex = 0;
    for (int pixel = 0; pixel < (w * h); pixel++)
    {
	if (pixel != 0 && (pixel % w) == 0)
	{
	    destLineIndex++;
	    destByteIndex = 0;
	}

	uchar r = rgb[byteIndex++];
	uchar g = rgb[byteIndex++];
	uchar b = rgb[byteIndex++];
	destImageData[destLineIndex][destByteIndex++] = tqRgb(r, g, b);
    }

    return image;
}

ImlibImage * KuickImage::toImage( ImlibData *id, TQImage& image )
{
    if ( image.isNull() )
	return 0L;

    if ( image.depth() != 32 )
    {
	image.setAlphaBuffer(false);
	image = image.convertDepth(32);

	if ( image.isNull() )
	    return 0L;
    }

    // convert to 24 bpp (discard alpha)
    int numPixels = image.width() * image.height();
    const int NUM_BYTES_NEW  = 3; // 24 bpp
    uchar *newImageData = new uchar[numPixels * NUM_BYTES_NEW];
    uchar *newData = newImageData;

    int w = image.width();
    int h = image.height();

    for (int y = 0; y < h; y++)
    {
	TQRgb *scanLine = reinterpret_cast<TQRgb *>( image.scanLine(y) );
	for (int x = 0; x < w; x++)
	{
	    const TQRgb& pixel = scanLine[x];
	    *(newData++) = tqRed(pixel);
	    *(newData++) = tqGreen(pixel);
	    *(newData++) = tqBlue(pixel);
	}
    }

    ImlibImage *im = Imlib_create_image_from_data( id, newImageData, NULL,
                                                   image.width(), image.height() );

    delete [] newImageData;

    return im;
}

#include "kuickimage.moc"
