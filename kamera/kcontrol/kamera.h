/*

    Copyright (C) 2001 The Kompany
		  2002-2003	Ilya Konstantinov <kde-devel@future.shiny.co.il>
		  2002-2003	Marcus Meissner <marcus@jet.franken.de>
		  2003		Nadeem Hasan <nhasan@nadmm.com>

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.

*/
#ifndef __kamera_h__
#define __kamera_h__

#include <tdecmodule.h>
#include <gphoto2.h>

class TQWidget;
class TQRadioButton;
class TQPushButton;
class TQComboBox;
class TQVButtonGroup;
class TQLineEdit;
class TQWidgetStack;
class TQCheckBox;
class TQIconViewItem;

class KCamera;
class KameraDeviceSelectDialog;
class TDESimpleConfig;
class TDEIconView;
class TDEActionCollection;
class TDEToolBar;
class TDEPopupMenu;

class KKameraConfig : public TDECModule
{
	TQ_OBJECT
  
	friend class KameraDeviceSelectDialog;

public:
	KKameraConfig(TQWidget *parent, const char *name, const TQStringList &);
	virtual ~KKameraConfig();

	// TDECModule interface methods
	void load();
	void load(bool useDefaults);
	void save();
	void defaults();
	int buttons();
	TQString quickHelp() const;

protected:
	TQString suggestName(const TQString &name);

protected slots:
	void slot_deviceMenu(TQIconViewItem *item, const TQPoint &point);
	void slot_deviceSelected(TQIconViewItem *item);
	void slot_addCamera();
	void slot_removeCamera();
	void slot_configureCamera();
	void slot_cameraSummary();
	void slot_testCamera();
	void slot_cancelOperation();
	void slot_error(const TQString &message);
	void slot_error(const TQString &message, const TQString &details);

private:
	void displayGPFailureDialogue(void);
	void displayGPSuccessDialogue(void);
	void displayCameraAbilities(const CameraAbilities &abilities);
	void populateDeviceListView(void);
	void beforeCameraOperation(void);
	void afterCameraOperation(void);
	
	// gphoto callbacks
	static void cbGPIdle(GPContext *context, void *data);
	static GPContextFeedback cbGPCancel(GPContext *context, void *data);

private:
	typedef TQMap<TQString, KCamera *> CameraDevicesMap;
	
	TDESimpleConfig *m_config;
	CameraDevicesMap m_devices;
	bool m_cancelPending;

	// gphoto members
	GPContext *m_context;

	// widgets for the cameras listview
	TDEIconView *m_deviceSel;
	TDEActionCollection *m_actions;
	TQPushButton *m_addCamera, *m_removeCamera, *m_testCamera, *m_configureCamera;
	TDEToolBar *m_toolbar;
	TDEPopupMenu *m_devicePopup;

	// true if libgphoto2 was initialised successfully in
	// the constructor
	bool m_gpInitialised;

	static KKameraConfig *m_instance;
};

#endif
