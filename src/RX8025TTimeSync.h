/*
 * RX8025TTimeSync.h
 *
 *  Created on: Jul 23, 2020
 *      Author: mpand
 */

#ifndef LIBRARIES_TIMESYNC_RTCTIMESYNC_H_
#define LIBRARIES_TIMESYNC_RTCTIMESYNC_H_

#include <TimeSync.h>
#ifdef ESP32
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

class RX8025TTimeSync: public TimeSync {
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
	virtual void setTime(int hr,int min,int sec,int dy, int mnth, int yr);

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

	static const uint8_t I2C_ADDRESS = 0x32;
	static const uint8_t REG_SEC     = 0x00;
	static const uint8_t REG_EXT     = 0x0D;
	static const uint8_t REG_FLAG    = 0x0E;
	static const uint8_t REG_CTRL    = 0x0F;
	static const uint8_t FLAG_VLF    = 0x02;

private:
	int SDApin;
	int SCLpin;

	struct tm cache;

	static RX8025TTimeSync *pTimeSync;
	
	static uint8_t wday2bin(uint8_t wday);
	static uint8_t bin2wday(uint8_t bin);

#ifdef ESP32
	static void syncTimeTaskFn(void *pArg);

	void taskFn(void *pArg);
#endif
};

#endif /* LIBRARIES_TIMESYNC_RTCTIMESYNC_H_ */
