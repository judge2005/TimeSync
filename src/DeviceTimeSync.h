/*
 * DeviceTimeSync.h
 *
 *  Created on: Apr 7, 2024
 *      Author: mpand
 */

#ifndef LIBRARIES_TIMESYNC_DeviceTIMESYNC_H_
#define LIBRARIES_TIMESYNC_DeviceTIMESYNC_H_

#include <TimeSync.h>

class DeviceTimeSync: public TimeSync {
public:
	DeviceTimeSync() {};
	virtual ~DeviceTimeSync() {};

	virtual void setFromDevice() = 0;
	virtual void setDevice() = 0;
};

#endif /* LIBRARIES_TIMESYNC_DeviceTIMESYNC_H_ */
