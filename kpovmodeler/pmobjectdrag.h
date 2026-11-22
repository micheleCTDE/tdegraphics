/*
**************************************************************************
                                 description
                             --------------------
    copyright            : (C) 2000-2003 by Andreas Zehender
    email                : zehender@kde.org
**************************************************************************

**************************************************************************
*                                                                        *
*  This program is free software; you can redistribute it and/or modify  *
*  it under the terms of the GNU General Public License as published by  *
*  the Free Software Foundation; either version 2 of the License, or     *
*  (at your option) any later version.                                   *
*                                                                        *
**************************************************************************/


#ifndef PMOBJECTDRAG_H
#define PMOBJECTDRAG_H

#include <tqdragobject.h>
#include <tqstringlist.h>

#include "pmobject.h"
class PMParser;
class PMPart;

/**
 * Supports drag/drop and copy/paste of kpovmodeler objects
 */

class PMObjectDrag : public TQDragObject
{
public:
   /**
    * Creates a drag object for one object
    *
    * The object drag will contain all formats that are supported
    * by the part.
    * @see PMIOManager
    */
   PMObjectDrag( PMPart* part, PMObject* object, TQWidget* dragSource = nullptr,
                 const char* name = nullptr );
   /**
    * Creates a drag object for all objects in objList
    */
   PMObjectDrag( PMPart* part, const PMObjectList& objList, TQWidget* dragSource = nullptr,
                 const char* name = nullptr );
   /**
    * Deletes the drag object
    */
   ~PMObjectDrag( );
   /**
    * Returns the encoded payload of this object, in the
    * specified MIME format.
    */
   virtual TQByteArray encodedData( const char* ) const;
   /**
    * Returns the ith format, or nullptr.
    */
   virtual const char* format( int i = 0 ) const;
   /**
    * Returns true if the information in e can be decoded
    */
   static bool canDecode( const TQMimeSource* e, PMPart* part );
   /**
    * Returns a pointer to a parser for this drag object or 0, if the data
    * can't be decoded.
    *
    * The caller is responsible to delete the parser.
    */
   static PMParser* newParser( const TQMimeSource* e, PMPart* part );

private:
   TQValueList<TQByteArray> m_data;
   TQStringList m_mimeTypes;
};

#endif
