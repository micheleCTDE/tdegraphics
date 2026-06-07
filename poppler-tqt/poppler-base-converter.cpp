/* poppler-base-converter.cpp: TQt interface to poppler
 * Copyright (C) 2007, 2009, 2025, Albert Astals Cid <aacid@kde.org>
 * Copyright (C) 2008, Pino Toscano <pino@kde.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street - Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include "poppler-converter-private.h"

#include <tqfile.h>

namespace Poppler {

BaseConverterPrivate::BaseConverterPrivate() = default;

BaseConverterPrivate::~BaseConverterPrivate() = default;

TQIODevice *BaseConverterPrivate::openDevice()
{
    if (!iodev) {
        Q_ASSERT(!outputFileName.isEmpty());
        auto *f = new TQFile(outputFileName);
        iodev = f;
        ownIodev = true;
    }
    Q_ASSERT(iodev);
    if (!iodev->isOpen()) {
        if (!iodev->open(IO_WriteOnly)) {
            if (ownIodev) {
                delete iodev;
                iodev = nullptr;
            } else {
                return nullptr;
            }
        }
    }
    return iodev;
}

void BaseConverterPrivate::closeDevice()
{
    if (ownIodev) {
        iodev->close();
        delete iodev;
        iodev = nullptr;
    }
}

BaseConverter::BaseConverter(BaseConverterPrivate &dd) : d_ptr(&dd) { }

BaseConverter::~BaseConverter()
{
    delete d_ptr;
}

#ifndef TQ_D
#define TQ_D(Class) Class##Private *d = static_cast<Class##Private*>(d_ptr)
#endif

void BaseConverter::setOutputFileName(const TQString &outputFileName)
{
    TQ_D(BaseConverter);
    d->outputFileName = outputFileName;
}

void BaseConverter::setOutputDevice(TQIODevice *device)
{
    TQ_D(BaseConverter);
    d->iodev = device;
    d->ownIodev = false;
}

BaseConverter::Error BaseConverter::lastError() const
{
    TQ_D(const BaseConverter);
    return d->lastError;
}

}
