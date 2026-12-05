/*
 * EspRX8025TTimeSync.h
 *
 *  Created on: Dec 5, 2026
 *      Author: mpand
 */

#ifndef LIBRARIES_TIMESYNC_ESPRX8025TTIMESYNC_H_
#define LIBRARIES_TIMESYNC_ESPRX8025TTIMESYNC_H_

#include <RX8025TTimeSync.h>

class EspRX8025TTimeSync: public RX8025TTimeSync {
public:
	EspRX8025TTimeSync(int SDApin, int SCLpin) : RX8025TTimeSync(SDApin, SCLpin) {}
	virtual ~EspRX8025TTimeSync();

	virtual void setTime(int hr, int min, int sec, int dy, int mnth, int yr);

protected:
	virtual void setFromDevice();
	virtual void setDevice();
};

#endif /* LIBRARIES_TIMESYNC_ESPRX8025TTIMESYNC_H_ */
