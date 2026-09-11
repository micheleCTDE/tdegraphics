/*  This file is part of the KDE project
    Copyright (C) 2002-2003 Matthias Kretz <kretz@kde.org>

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License version 2
    as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

*/

#include "kviewconfmodules.h"

#include <tqlayout.h>
#include <tqvbuttongroup.h>
#include <tqradiobutton.h>
#include <tqcheckbox.h>

#include <tdelocale.h>
#include <kdialog.h>
#include <tdeglobal.h>
#include <tdeconfig.h>
#include <kgenericfactory.h>
#include <tqwhatsthis.h>

typedef KGenericFactory<KViewGeneralConfig, TQWidget> KViewGeneralConfigFactory;
K_EXPORT_COMPONENT_FACTORY( kcm_kviewgeneralconfig, KViewGeneralConfigFactory( "kcm_kviewgeneralconfig" ) )

KViewGeneralConfig::KViewGeneralConfig( TQWidget * parent, const char * /*name*/, const TQStringList & args )
	: TDECModule( KViewGeneralConfigFactory::instance(), parent, args )
{
	TQBoxLayout * layout = new TQVBoxLayout( this, KDialog::marginHint(), KDialog::spacingHint() );

	m_pResizeGroup = new TQVButtonGroup( i18n( "Resizing" ), this );
	m_pResizeGroup->setSizePolicy( TQSizePolicy( TQSizePolicy::Minimum, TQSizePolicy::Fixed ) );
	connect( m_pResizeGroup, TQ_SIGNAL( clicked( int ) ), this, TQ_SLOT( resizeChanged( int ) ) );
	layout->addWidget( m_pResizeGroup );

	( void )new TQRadioButton( i18n( "Only resize window" ), m_pResizeGroup );
	( void )new TQRadioButton( i18n( "Resize image to fit window" ), m_pResizeGroup );
	( void )new TQRadioButton( i18n( "Don't resize anything" ), m_pResizeGroup );
	TQWhatsThis::add( new TQRadioButton( i18n( "Best fit" ), m_pResizeGroup ),
			i18n( "<p>KView will resize the window to fit the image. The image will never be scaled up but if it is too large for the screen the image will be scaled down.</p>" ) );

	m_pInitialFit = new TQCheckBox( i18n( "Fit oversized images on opening" ), this );
	connect( m_pInitialFit, TQ_SIGNAL( toggled( bool ) ), this, TQ_SLOT( initialFitChanged( bool ) ) );
	layout->addWidget( m_pInitialFit );

	load();
}

KViewGeneralConfig::~KViewGeneralConfig()
{
}

void KViewGeneralConfig::save()
{
	TDEConfigGroup cfgGroup( TDEGlobal::config(), "KView General" );
	m_savedPosition = m_pResizeGroup->id( m_pResizeGroup->selected() );
	cfgGroup.writeEntry( "Resize Mode", m_savedPosition );
	m_savedInitialFit = m_pInitialFit->isChecked();
	cfgGroup.writeEntry( "Initial Fit", m_savedInitialFit );
	emit changed( false );
	TDEGlobal::config()->sync();
}

void KViewGeneralConfig::load()
{
	TDEConfigGroup cfgGroup( TDEGlobal::config(), "KView General" );
	m_savedPosition = cfgGroup.readNumEntry( "Resize Mode", 2 );
	if( m_savedPosition < 0 || m_savedPosition > 3 )
		m_savedPosition = 2;
	m_pResizeGroup->setButton( m_savedPosition );
	m_savedInitialFit = cfgGroup.readBoolEntry( "Initial Fit", false );
	m_pInitialFit->setChecked( m_savedInitialFit );
	m_pInitialFit->setEnabled( m_savedPosition == 2 );
	emit changed( false );
}

void KViewGeneralConfig::defaults()
{
	m_pResizeGroup->setButton( 2 );
	m_pInitialFit->setChecked( false );
	m_pInitialFit->setEnabled( true );
	emit changed( ( 2 != m_savedPosition ) || m_savedInitialFit );
}

void KViewGeneralConfig::resizeChanged( int pos )
{
	m_pInitialFit->setEnabled( pos == 2 );
	emit changed( ( pos != m_savedPosition ) || ( m_pInitialFit->isChecked() != m_savedInitialFit ) );
}

void KViewGeneralConfig::initialFitChanged( bool checked )
{
	emit changed( ( m_pResizeGroup->id( m_pResizeGroup->selected() ) != m_savedPosition )
			|| ( checked != m_savedInitialFit ) );
}
#include "kviewconfmodules.moc"
