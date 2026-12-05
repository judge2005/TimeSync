/*
 * RX8025TTimeSync.h
 *
 *  Created on: Dec 5, 2026
 *      Author: mpand
 */

#ifndef LIBRARIES_TIMESYNC_RX8025TTIMESYNC_H_
#define LIBRARIES_TIMESYNC_RX8025TTIMESYNC_H_

#include <DeviceTimeSync.h>
#ifdef ESP32
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

class RX8025TTimeSync: public DeviceTimeSync {
public:
	RX8025TTimeSync(int SDApin, int SCLpin);
	virtual ~RX8025TTimeSync();

	virtual void init();
	virtual void enabled(bool flag);
	virtual void sync();
	virtual bool initialized();

	virtual struct tm* getTimeWithTz(String tz, struct tm *pTm, suseconds_t *uSec);
	virtual struct tm* getLocalTime(struct tm *pTm, suseconds_t *uSec);
	virtual void setTz(String tz);

	virtual void setTime(String s);
	virtual void setTime(int hr, int min, int sec, int dy, int mnth, int yr);

	virtual void setFromDevice();
	virtual void setDevice();

	virtual TimeSync::SyncStats& getStats();

protected:
	bool timeInitialized = false;
	bool _enabled = true;

	int numFailed = 0;
	SyncStats stats;
#ifdef ESP32
	TaskHandle_t syncTimeTask;
#endif

	static const int I2C_ADDRESS = 0x32;
	static const byte REG_SEC = 0x00;
	static const byte REG_EXT = 0x0D;
	static const byte REG_FLAG = 0x0E;
	static const byte REG_CTRL = 0x0F;
	static const byte FLAG_VLF = 0x02;
	static const byte CTRL_DEFAULT = 0x40;

	static const int RTC_READ = 1;
	static const int RTC_WRITE = 2;
	static const int RTC_ENABLE = 4;
	static const int RTC_DISABLE = 8;

private:
	int SDApin;
	int SCLpin;

	struct tm cache;

	static RX8025TTimeSync *pTimeSync;

#ifdef ESP32
	static void syncTimeTaskFn(void *pArg);

	void taskFn(void *pArg);
#endif
};

#endif /* LIBRARIES_TIMESYNC_RX8025TTIMESYNC_H_ */
