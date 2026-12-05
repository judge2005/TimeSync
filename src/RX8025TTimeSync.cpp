/*
 * RX8025TTimeSync.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: mpand
 */

#include <Arduino.h>
#include <RX8025TTimeSync.h>
#include <TimeLib.h>
#include <Wire.h>
#include <stdio.h>

//#define DEBUG(...) { Serial.println(__VA_ARGS__); }
#ifndef DEBUG
#define DEBUG(...) {}
#endif

const byte RX8025TTimeSync::I2C_ADDRESS;
const byte RX8025TTimeSync::REG_SEC;
const byte RX8025TTimeSync::REG_EXT;
const byte RX8025TTimeSync::REG_FLAG;
const byte RX8025TTimeSync::REG_CTRL;
const byte RX8025TTimeSync::FLAG_VLF;
const byte RX8025TTimeSync::CTRL_DEFAULT;

static byte decToBcd(byte val) {
	// Convert normal decimal numbers to binary coded decimal
	return ((val / 10 * 16) + (val % 10));
}

static byte bcdToDec(byte val) {
	// Convert binary coded decimal to normal decimal numbers
	return ((val / 16 * 10) + (val % 16));
}

static byte wdayToBitmask(byte wday) {
	// Convert TimeLib dayOfWeek (1=Sunday..7=Saturday) to RX8025T bitmask (0x01..0x40)
	return (wday >= 1 && wday <= 7) ? (1 << (wday - 1)) : 0x01;
}

static byte bitmaskToWday(byte mask) {
	// Convert RX8025T bitmask (0x01..0x40) to TimeLib dayOfWeek (1=Sunday..7=Saturday)
	for (byte i = 0; i < 7; i++) {
		if (mask & (1 << i)) {
			return i + 1;
		}
	}
	return 1;
}

RX8025TTimeSync::RX8025TTimeSync(int SDApin, int SCLpin)
{
	pTimeSync = this;	// Yeuk

	this->SDApin = SDApin;
	this->SCLpin = SCLpin;
}

RX8025TTimeSync::~RX8025TTimeSync() {
}

void RX8025TTimeSync::setDevice() {
	Wire.beginTransmission(I2C_ADDRESS);
	if (Wire.endTransmission() == 0) {
		// sets time and date data to RX8025T
		time_t _now = now();

		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_SEC); // set next input to start at the seconds register
		Wire.write(decToBcd(second(_now))); // set seconds
		Wire.write(decToBcd(minute(_now))); // set minutes
		Wire.write(decToBcd(hour(_now))); // set hours
		Wire.write(wdayToBitmask(dayOfWeek(_now))); // set day of week (bitmask 0x01=Sun .. 0x40=Sat)
		Wire.write(decToBcd(day(_now))); // set date (1 to 31)
		Wire.write(decToBcd(month(_now))); // set month (1 to 12)
		Wire.write(decToBcd(year(_now) % 100)); // set year (0 to 99)
		Wire.endTransmission();

		// Initialize extension register, clear VLF flag, and set control register
		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_EXT);
		Wire.write(0x00); // Extension register: default
		Wire.write(0x00); // Flag register: clear VLF and other flags
		Wire.write(CTRL_DEFAULT); // Control register: 2.0s temp compensation
		Wire.endTransmission();
	} else {
		stats.failedCount = String(++numFailed);
		stats.lastFailedMessage = "Couldn't find RX8025T";
		DEBUG(stats.lastFailedMessage);
	}
}

void RX8025TTimeSync::setFromDevice() {
	_lastSyncFailed = true;
	Wire.beginTransmission(I2C_ADDRESS);
	if (Wire.endTransmission() == 0) {
		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_FLAG); // set RX8025T register pointer to flag register
		Wire.endTransmission();

		Wire.requestFrom(I2C_ADDRESS, 1);
		byte lostPower = (Wire.read() & FLAG_VLF) ? 1 : 0;
		_lostPower = lostPower;
		if (lostPower) {
			DEBUG("RTC lost power");
		}

		Wire.beginTransmission(I2C_ADDRESS);
		Wire.write(REG_SEC); // set RX8025T register pointer to 00h
		Wire.endTransmission();

		byte readCount = Wire.requestFrom(I2C_ADDRESS, 7);
		if (readCount == 7) {
			// request seven bytes of data from RX8025T starting from register 00h
			byte second = bcdToDec(Wire.read() & 0x7f);
			byte minute = bcdToDec(Wire.read() & 0x7f);
			byte hour = bcdToDec(Wire.read() & 0x3f);
			byte dayOfWeek = bitmaskToWday(Wire.read() & 0x7f);
			byte dayOfMonth = bcdToDec(Wire.read() & 0x3f);
			byte month = bcdToDec(Wire.read() & 0x1f);
			byte year = bcdToDec(Wire.read());

			if (!lostPower) {
				DEBUG("Setting time from RX8025T");
				::setTime(hour, minute, second, dayOfMonth, month, year + 2000);
				timeInitialized = true;
				_lastSyncFailed = false;
			}

			// send it to the serial monitor
			DEBUG(hour, DEC);
			// convert the byte variable to a decimal number when displayed
			DEBUG(":");
			if (minute < 10) {
				DEBUG("0");
			}
			DEBUG(minute, DEC);
			DEBUG(":");
			if (second < 10) {
				DEBUG("0");
			}
			DEBUG(second, DEC);
			DEBUG(" ");
			DEBUG(dayOfMonth, DEC);
			DEBUG("/");
			DEBUG(month, DEC);
			DEBUG("/");
			DEBUG(year, DEC);
			DEBUG(" Day of week: ");
			switch (dayOfWeek) {
			case 1:
				DEBUG("Sunday");
				break;
			case 2:
				DEBUG("Monday");
				break;
			case 3:
				DEBUG("Tuesday");
				break;
			case 4:
				DEBUG("Wednesday");
				break;
			case 5:
				DEBUG("Thursday");
				break;
			case 6:
				DEBUG("Friday");
				break;
			case 7:
				DEBUG("Saturday");
				break;
			}
		} else {
			char _msg[100];

			sprintf(_msg, "Only read %d bytes from RX8025T - should have been 7\n", readCount);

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
