/*
 * EspRX8025TTimeSync.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: mpand
 */

#include <EspRX8025TTimeSync.h>
#if !defined(ARDUINO_ESP8266_RELEASE_2_3_0) || defined(ESP32)
#include <Arduino.h>
#include "time.h"
#include "sys/time.h"
#include <Wire.h>
#include <sntp_pt.h>
#include <stdio.h>

//#define DEBUG(...) { Serial.println(__VA_ARGS__); }
#ifndef DEBUG
#define DEBUG(...) {}
#endif

EspRX8025TTimeSync::~EspRX8025TTimeSync() {
}

static uint8_t decToBcd(uint8_t val) {
	// Convert normal decimal numbers to binary coded decimal
	return ((val / 10 * 16) + (val % 10));
}

static uint8_t bcdToDec(uint8_t val) {
	// Convert binary coded decimal to normal decimal numbers
	return ((val / 16 * 10) + (val % 16));
}

static uint8_t wdayToBitmask(uint8_t wday) {
	// Convert struct tm tm_wday (0=Sunday..6=Saturday) to RX8025T bitmask (0x01..0x40)
	return (wday < 7) ? (1 << wday) : 0x01;
}

void EspRX8025TTimeSync::setDevice() {
	Wire.beginTransmission(I2C_ADDRESS);
	if (Wire.endTransmission() == 0) {
		// sets time and date data to RX8025T
		struct timeval _time;
		::gettimeofday(&_time, NULL);
		struct tm _now;
		::gmtime_r(&_time.tv_sec, &_now);

		DEBUG("Checking year");
		DEBUG(_now.tm_year);
		if (_now.tm_year >= 100) {
			DEBUG("Setting RTC");
			Wire.beginTransmission(I2C_ADDRESS);
			Wire.write(REG_SEC); // set next input to start at the seconds register
			Wire.write(decToBcd(_now.tm_sec)); // set seconds
			Wire.write(decToBcd(_now.tm_min)); // set minutes
			Wire.write(decToBcd(_now.tm_hour)); // set hours
			Wire.write(wdayToBitmask(_now.tm_wday)); // set day of week (bitmask 0x01=Sun .. 0x40=Sat)
			Wire.write(decToBcd(_now.tm_mday)); // set date (1 to 31)
			Wire.write(decToBcd(_now.tm_mon + 1)); // set month (1 to 12)
			Wire.write(decToBcd(_now.tm_year % 100)); // set year (0 to 99)
			Wire.endTransmission();

			// Initialize extension register, clear VLF flag, and set control register
			Wire.beginTransmission(I2C_ADDRESS);
			Wire.write(REG_EXT);
			Wire.write(0x00); // Extension register: default
			Wire.write(0x00); // Flag register: clear VLF and other flags
			Wire.write(CTRL_DEFAULT); // Control register: 2.0s temp compensation
			Wire.endTransmission();
		}
	} else {
		stats.failedCount = String(++numFailed);
		stats.lastFailedMessage = "Couldn't find RX8025T";
		DEBUG(stats.lastFailedMessage);
	}
}

void EspRX8025TTimeSync::setFromDevice() {
	_lastSyncFailed = true;
	Wire.beginTransmission(I2C_ADDRESS);
	if (Wire.endTransmission() == 0) {
		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_FLAG); // set RX8025T register pointer to flag register
		Wire.endTransmission();

		Wire.requestFrom(I2C_ADDRESS, 1);
		uint8_t lostPower = (Wire.read() & FLAG_VLF) ? 1 : 0;
		_lostPower = lostPower;
		if (lostPower) {
			DEBUG("RTC lost power");
		}

		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_SEC); // set RX8025T register pointer to 00h
		Wire.endTransmission();

		uint8_t readCount = Wire.requestFrom(I2C_ADDRESS, 7);
		if (readCount == 7) {
			// request seven uint8_ts of data from RX8025T starting from register 00h
			uint8_t second = bcdToDec(Wire.read() & 0x7f);
			uint8_t minute = bcdToDec(Wire.read() & 0x7f);
			uint8_t hour = bcdToDec(Wire.read() & 0x3f);
			Wire.read(); // skip weekday bitmask register (0x03)
			uint8_t dayOfMonth = bcdToDec(Wire.read() & 0x3f);
			uint8_t month = bcdToDec(Wire.read() & 0x1f);
			uint8_t year = bcdToDec(Wire.read());

			if (!lostPower) {
				DEBUG("Setting time from RX8025T");
				struct tm now;
				now.tm_hour = hour;
				now.tm_min = minute;
				now.tm_sec = second;
				now.tm_mday = dayOfMonth;
				now.tm_mon = month - 1;
				now.tm_year = year + 100;
				now.tm_isdst = -1;

				DEBUG(now.tm_year);
				struct timeval timeVal;
				// Yeuk. Not nice and not thread safe and not fast
				char *tzBuf = getenv("TZ");
				String ctz;

				if (tzBuf == NULL) {
					// Allocate a big buffer to TZ
					setenv("TZ", "012345678901234567890123456789012345678901234567890123456789", 1);
					tzBuf = getenv("TZ");
				} else {
					ctz = tzBuf;	// Save current TZ
				}
				strcpy(tzBuf, "UTC-0"); // See https://github.com
				tzset();
				timeVal.tv_usec = 0;
				timeVal.tv_sec = ::mktime(&now);

				if (ctz.length() > 0) {
					// Restore previous timezone
					strcpy(tzBuf, ctz.c_str()); // See https://github.com
					tzset();
				}

				::settimeofday(&timeVal, NULL);
				timeInitialized = true;
				_lastSyncFailed = false;
			}
		} else {
			char _msg[100];

			::sprintf(_msg, "Only read %d bytes from RX8025T - should have been 7\n", readCount);

			stats.failedCount = String(++numFailed);
			stats.lastFailedMessage = _msg;
			DEBUG(stats.lastFailedMessage);
		}
	} else {
		stats.failedCount = String(++numFailed);
		stats.lastFailedMessage = "Couldn't find RX8025T";
		DEBUG(stats.lastFailedMessage);
	}
}

void EspRX8025TTimeSync::setTime(int hr, int min, int sec, int dy, int mnth, int yr) {
	struct tm now;
	now.tm_hour = hr;
	now.tm_min = min;
	now.tm_sec = sec;
	now.tm_mday = dy;
	now.tm_mon = mnth - 1;
	now.tm_year = yr - 1900;
	now.tm_isdst = -1;

	struct timeval timeVal;
	timeVal.tv_usec = 0;
	timeVal.tv_sec = ::mktime(&now);
	::settimeofday(&timeVal, NULL);

	_lastSyncFailed = false;
#ifdef ESP32
	xTaskNotify(syncTimeTask, RTC_WRITE, eSetBits);
#endif
	timeInitialized = true;
}

#endif /* !ARDUINO_ESP8266_RELEASE_2_3_0 */
