/**
 * \file
 *
 * \brief Process commands dali slave received
 *
 * Copyright (c) 2012 Atmel Corporation. All rights reserved.
 *
 * \asf_license_start
 *
 * \page License
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. The name of Atmel may not be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * 4. This software may only be redistributed and used in connection with an
 *    Atmel microcontroller product.
 *
 * THIS SOFTWARE IS PROVIDED BY ATMEL "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * EXPRESSLY AND SPECIFICALLY DISCLAIMED. IN NO EVENT SHALL ATMEL BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * \asf_license_stop
 *
 */
#include "compiler.h"
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include "dali_hal.h"
#include "dali_cmd.h"
#include "dali_top.h"

/* Time from timer1 with 1MHz/4096 INT frequency */
#define W200MS          (0.2 * DALI_PWM_CLOCK_HZ)
#define W600MS          (0.6 * DALI_PWM_CLOCK_HZ)
#define W15MIN          (15 * 60 * DALI_PWM_CLOCK_HZ)

/* For power level */
#define POWER_OFF   0x00
#define POWER_MASK  0xFF

#define LOGARITHMIC 0x00
#define LINEAR      0x01

/* Values for int_fade_direction */
enum {FADE_IDLE, FADE_STOP, FADE_TIME_UP, FADE_TIME_DOWN, FADE_TIME_DOWN_OFF,
      FADE_RATE_UP, FADE_RATE_DOWN, FADE_DIRECT};

bool write_memory_enabled = false;
/* Memory map of memory bank0 */
#define BANK0                         0x00
#define BANK0_LAST_MEMORY_LOCATION    0x0E
#define CHECKSUM_OF_BANK0             0x08
#define NUMBER_OF_LAST_BANK           0x01
#define GTIN0                         0xFF
#define GTIN1                         0xFF
#define GTIN2                         0xFF
#define GTIN3                         0xFF
#define GTIN4                         0xFF
#define GTIN5                         0xFF
#define FIRMWARE_MAJOR_VER            0x00
#define FIRMWARE_MINOR_VER            0x01
#define SERIAL_BYTE1                  0xFF
#define SERIAL_BYTE2                  0xFF
#define SERIAL_BYTE3                  0xFF
#define SERIAL_BYTE4                  0xFF

/* Persistent memory bank 0 */
uint8_t eeprom_memory_bank0[] EEMEM
	= {BANK0_LAST_MEMORY_LOCATION, CHECKSUM_OF_BANK0,
	   NUMBER_OF_LAST_BANK, GTIN0, GTIN1, GTIN2, GTIN3, GTIN4,
	   GTIN5, FIRMWARE_MAJOR_VER, FIRMWARE_MINOR_VER,
	   SERIAL_BYTE1, SERIAL_BYTE2, SERIAL_BYTE3, SERIAL_BYTE4};

/* Memory map of memory bank1 */
#define BANK1    0x01
#define NOT_LOCK 0x55

#define BANK1_LAST_MEMORY_LOCATION    0x0F
#define CHECKSUM_OF_BANK1             0x0E
#define BANK1_LOCK_BYTE               0xFF
#define OEM_GTIN0                     0xFF
#define OEM_GTIN1                     0xFF
#define OEM_GTIN2                     0xFF
#define OEM_GTIN3                     0xFF
#define OEM_GTIN4                     0xFF
#define OEM_GTIN5                     0xFF
#define OEM_SERIAL_BYTE1              0xFF
#define OEM_SERIAL_BYTE2              0xFF
#define OEM_SERIAL_BYTE3              0xFF
#define OEM_SERIAL_BYTE4              0xFF
#define SUBSYSTEM_DEVICE_NUM          0xFF
#define LAMP_TYPE_NUM                 0xFF
#define LAMP_TPYE_NUM2                0xFF

/* Persistent memory bank 1 */
uint8_t eeprom_memory_bank1[] EEMEM
	= {BANK1_LAST_MEMORY_LOCATION, CHECKSUM_OF_BANK1,
	   BANK1_LOCK_BYTE, OEM_GTIN0, OEM_GTIN1, OEM_GTIN2,
	   OEM_GTIN3, OEM_GTIN4, OEM_GTIN5, OEM_SERIAL_BYTE1,
	   OEM_SERIAL_BYTE2, OEM_SERIAL_BYTE3, OEM_SERIAL_BYTE4,
	   SUBSYSTEM_DEVICE_NUM, LAMP_TYPE_NUM, LAMP_TPYE_NUM2};

/* Used during fade - the step size added to dali.long_level for each INT.
 *  Equal to (flash_inv_fadetime_val) times (change in dali value) */
uint32_t fade_step;

/* Using signed notation on this one, as we are testing for "less than 0". */
uint8_t fade_time;

uint32_t w15min_waiting_time = 0;
/* Used in interrupt */
volatile uint32_t int_fade_step;
volatile uint8_t int_fade_time;
volatile uint32_t int_w15min_waiting_time;

volatile uint8_t fade_direction = FADE_IDLE;
/* Data Transfer Register used by dali configuration commands. */
uint8_t dtr = 0x00;
uint8_t dtr1 = 0x00;
uint8_t dtr2 = 0x00;

bool physical_selection_mode = false;
bool physical_is_selected = false;
volatile uint8_t power_on_time = W600MS;
volatile bool power_on_flag = true;
/* Used by commands 260-261 */
uint8_t withdraw;
uint8_t optional_features;

bool device_enabled = false;
volatile bool dapc_sequence = false;
volatile uint8_t dapc_sequence_time;
volatile bool need_fade = false;
volatile uint8_t status_information = 0x00;
#define STATUS_OF_CONTROL_GEAR   BIT0
#define LAMP_FAILURE             BIT1
#define LAMP_ARC_POWER_ON        BIT2
#define LIMIT_ERROR              BIT3
#define FADE_RUNNING             BIT4
#define RESET_STATE              BIT5
#define MISSING_SHORT_ADDR       BIT6
#define POWER_FAILURE            BIT7

/* dali.level and dali.long_level are the same values, writing to one also
 * updates the other. */
union daliunion {
	/* dali.long_level is used during fade - allows smoother fading between
	 * fixed dali levels. */
	uint32_t long_level;
	struct {
		/* Lower 8 */
		uint8_t byte0;
		uint8_t byte1;
		uint8_t byte2;
		/* Upper 8 bits dali.level is the actual dali level, and gets stored
		 * in EEPROM as well. The remainder is the fractional value. */
		uint8_t level;
	};
}
dali;
/* Used in interrupt */
volatile union int_daliunion {
	volatile uint32_t long_level;
	struct {
		volatile uint8_t byte0;
		volatile uint8_t byte1;
		volatile uint8_t byte2;
		volatile uint8_t level;
	};
}
int_dali;

/* The target light level of the lamp or physically the arc power level. */
uint8_t eeprom_target_level EEMEM         = 0xFE;

/* The light level to use when powering up the slave */
uint8_t eeprom_power_on_level EEMEM       = 0xFE;

/* The light level to use if the communication fails */
uint8_t eeprom_system_failure_level EEMEM = 0xFE;

/* The minimum allowed light level */
uint8_t eeprom_minimum_level EEMEM        = 0x01;

/* The maximum allowed light level */
uint8_t eeprom_maximum_level EEMEM        = 0xFE;

/* The speed to change the light level during a certain time interval */
uint8_t eeprom_fade_rate EEMEM            = 0x07;

/* The time between the change of light levels */
uint8_t eeprom_fade_time EEMEM            = 5; /* 0x00; */

/* The individual address of a unit */
uint8_t eeprom_short_address EEMEM        = 0xFF;

uint8_t eeprom_scene[16] EEMEM
	= {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
	   0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
/* dali commands splits the group in 2 bytes, so it is easier to address these
 * separately. */
uint8_t eeprom_group_0_7 EEMEM              = 0x00;
uint8_t eeprom_group_8_15 EEMEM             = 0x00;

/* The currently implemented dali protocol version number */
uint8_t eeprom_version_number EEMEM         = 0x01;

/* The smallest allowed physical arc power level */
uint8_t eeprom_physical_minimum_level EEMEM = 0x01;

struct uint24 {
	uint8_t low;
	uint8_t mid;
	uint8_t high;
}
eeprom_search_address EEMEM;
struct uint24 eeprom_random_address EEMEM;

/* define additional LED module */
#define DEVICE_TYPE          LED_MODULES
#define EXTENDED_VER_NUM     1
#define MAX_FAST_FADE_TIME   27

uint8_t fast_fade_time;
uint8_t failure_status = 0;
#define SHORT_CIRCUIT                 BIT0
#define OPEN_CIRCUIT                  BIT1
#define LOAD_DECREASE                 BIT2
#define LOAD_INCREASE                 BIT3
#define CURRENT_PROTECTOR_ACTIVE      BIT4
#define THERMAL_SHUT_DOWN             BIT5
#define THREMAL_OVERLOAD              BIT6
#define REFERRENCE_MEASUREMENT_FAILED BIT7

uint8_t operation_mode = 0;
uint8_t eeprom_min_fast_fade_time EEMEM       = 0x01;
uint8_t eeprom_fast_fade_time EEMEM           = 0x00;
uint8_t eeprom_gear_type EEMEM                = 0x00;
uint8_t eeprom_possible_operation_modes EEMEM = 0x00;
uint8_t eeprom_features EEMEM                 = 0xFF;
#define SHORT_CIRCUIT_CAN_BE_QUERIED          BIT0
#define OPEN_CIRCUIT_CAN_BE_QUERIED           BIT1
#define LOAD_DECREASE_CAN_BE_QUERIED          BIT2
#define LOAD_INCREASE_CAN_BE_QUERIED          BIT3
#define CURRENT_PROTECTOR_CAN_BE_QUERIED      BIT4
#define THERMAL_SHUT_DOWN_CAN_BE_QUERIED      BIT5
#define LIGHT_LEVEL_REDUCTION                 BIT6
#define PHYSICAL_SELECTION_SUPPORTED          BIT7

/* Bit7 of failure status and bit4 of operation mode */
uint8_t eeprom_failure_status_operation_mode EEMEM
	= REFERRENCE_MEASUREMENT_FAILED;
#define NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE  BIT4
/* end of LED definition */

uint8_t eeprom_dimming_curve EEMEM            = LOGARITHMIC;

/* 12-bit PWM values calculated according to dali standard. The 4 high bits are
 * stuffed 2 in a byte {#1#0, #3#2,....,#255#254} */
/* store data in EEProm to save flash space. */
uint8_t eeprom_high_pwm_val[] EEMEM
	= {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	   0x00, 0x00, 0x00, 0x00, 0x10, 0x11, 0x11, 0x11,
	   0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
	   0x11, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22,
	   0x32, 0x33, 0x33, 0x33, 0x33, 0x33, 0x44, 0x44,
	   0x44, 0x44, 0x55, 0x55, 0x55, 0x65, 0x66, 0x66,
	   0x77, 0x77, 0x87, 0x88, 0x98, 0x99, 0xA9, 0xAA,
	   0xBA, 0xBB, 0xCC, 0xDC, 0xDD, 0xEE, 0xFF, 0xFF};

uint8_t eeprom_low_pwm_val[] EEMEM
	=  {0x00, 0x04, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05,
		0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06,
	    0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
	    0x08, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09, 0x09,
	    0x0A, 0x0A, 0x0A, 0x0A, 0x0B, 0x0B, 0x0B, 0x0C,
	    0x0C, 0x0C, 0x0D, 0x0D, 0x0D, 0x0E, 0x0E, 0x0E,
	    0x0F, 0x0F, 0x10, 0x10, 0x10, 0x11, 0x11, 0x12,
	    0x12, 0x13, 0x13, 0x14, 0x15, 0x15, 0x16, 0x16,
	    0x17, 0x18, 0x18, 0x19, 0x1A, 0x1A, 0x1B, 0x1C,
	    0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x22,
	    0x23, 0x24, 0x25, 0x26, 0x27, 0x29, 0x2A, 0x2B,
	    0x2C, 0x2D, 0x2F, 0x30, 0x31, 0x32, 0x34, 0x35,
	    0x37, 0x38, 0x3A, 0x3B, 0x3D, 0x3F, 0x41, 0x42,
	    0x44, 0x46, 0x48, 0x4A, 0x4C, 0x4E, 0x50, 0x53,
	    0x55, 0x57, 0x5A, 0x5C, 0x5F, 0x61, 0x64, 0x67,
	    0x6A, 0x6C, 0x6F, 0x73, 0x76, 0x79, 0x7C, 0x80,
	    0x83, 0x87, 0x8B, 0x8E, 0x92, 0x96, 0x9B, 0x9F,
	    0xA3, 0xA8, 0xAC, 0xB1, 0xB6, 0xBB, 0xC0, 0xC6,
	    0xCB, 0xD1, 0xD7, 0xDD, 0xE3, 0xE9, 0xEF, 0xF6,
	    0xFD, 0x04, 0x0B, 0x12, 0x1A, 0x22, 0x2A, 0x32,
	    0x3B, 0x43, 0x4C, 0x55, 0x5F, 0x69, 0x72, 0x7D,
	    0x87, 0x92, 0x9D, 0xA9, 0xB4, 0xC1, 0xCD, 0xDA,
	    0xE7, 0xF4, 0x02, 0x10, 0x1F, 0x2E, 0x3D, 0x4D,
	    0x5E, 0x6E, 0x80, 0x91, 0xA4, 0xB6, 0xC9, 0xDD,
	    0xF1, 0x06, 0x1C, 0x32, 0x48, 0x60, 0x78, 0x90,
	    0xA9, 0xC3, 0xDE, 0xF9, 0x16, 0x33, 0x50, 0x6F,
	    0x8E, 0xAF, 0xD0, 0xF2, 0x15, 0x39, 0x5E, 0x84,
	    0xAB, 0xD3, 0xFC, 0x27, 0x52, 0x7F, 0xAD, 0xDD,
	    0x0D, 0x3F, 0x73, 0xA7, 0xDE, 0x15, 0x4F, 0x89,
	    0xC6, 0x04, 0x44, 0x86, 0xC9, 0x0E, 0x56, 0x9F,
	    0xEA, 0x37, 0x87, 0xD9, 0x2D, 0x83, 0xDB, 0x37,
	    0x94, 0xF4, 0x57, 0xBD, 0x25, 0x91, 0xFF, 0xFF};

/*
 * Note that the first element in both tables is 0, but really should be
 * "infinity", as it means "no fade".
 * When used, this data is loaded into the 32-bit value "dali.long_level",
 * where the upper byte is the actual dali value and the lower 24 the fraction.
 * Fade rate is in other words used as is (after shift), while inverse fade time
 * is a "change per step" and must be multiplied by the number of dali steps in
 * the fade.
 */
/* Fade rate data is shifted 15 bits up in the table, which means it is shifted
 * 9 bits more when loaded into "dali.long_level". */
uint16_t const flash_fade_rate_val[] PROGMEM
	= {0x0000, 0xBB97, 0x84A5, 0x5DCB, 0x4253, 0x2EE6, 0x2129, 0x1773,
	   0x1095, 0x0BB9, 0x084A, 0x05DD, 0x0425, 0x02EE, 0x0213, 0x0177};
	   
/* Inverse fade time data is shifted up 23 bits, which means it is shifted 1 bit
 * more and then multiplied with the change in steps when loaded into the
 * "dali.long_level". */
uint16_t const flash_inv_fadetime_val[] PROGMEM
	= {0x0000, 0xBDD7, 0x8637, 0x5EEB, 0x431B, 0x2F75, 0x218D, 0x17B9,
	   0x10C6, 0x0BDC, 0x0863, 0x05EE, 0x0431, 0x02F7, 0x0218, 0x017B};

bool dali_cmd_check_reset_state(void);
uint16_t dali_cmd_read_pwm_value(uint8_t dali_value);
void dali_cmd_set_pwm_output(uint8_t dali_value);
uint16_t dali_cmd_process_common(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag);
uint16_t dali_cmd_process_extended_application(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag);
static void dali_cmd_fading_interrupt(void);

void dali_cmd_init(void)
{
	if (eeprom_read_byte(&eeprom_short_address) == POWER_MASK) {
		status_information |= MISSING_SHORT_ADDR;
	} else {
		status_information &= ~MISSING_SHORT_ADDR;
	}

	status_information |= POWER_FAILURE;
	optional_features = eeprom_read_byte(&eeprom_features);

	fast_fade_time = eeprom_read_byte(&eeprom_fast_fade_time);
	/* Update bit from persistent memory */
	failure_status
		|= eeprom_read_byte(&eeprom_failure_status_operation_mode)
			& REFERRENCE_MEASUREMENT_FAILED;
	operation_mode
		= eeprom_read_byte(&eeprom_failure_status_operation_mode)
			& NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE;
	dali_hal_fading_interrupt_callback(dali_cmd_fading_interrupt);
}

void dali_cmd_direct_arc_power_control(uint8_t level)
{
	uint8_t level_change, current_fade;
	uint32_t step = 0;

	dali_hal_disable_fading_interrupt();
	dali.long_level = int_dali.long_level;

	device_enabled = false;
	write_memory_enabled = false;
	if (level == POWER_MASK) {
		/* MASK meaning Stop Fading */
		fade_direction = FADE_STOP;
	} else {
		power_on_flag = false;
		status_information &= ~(LIMIT_ERROR + POWER_FAILURE);
		if (level == 0) {
			/* Fade lamp down to minimum level and turn it off. */
			fade_direction = FADE_TIME_DOWN_OFF;
			level_change = (dali.level -
					eeprom_read_byte(&eeprom_minimum_level));
		} else {
			if (level < eeprom_read_byte(&eeprom_minimum_level)) {
				level = eeprom_read_byte(&eeprom_minimum_level);
				status_information |= LIMIT_ERROR;
			} else if (level >
					eeprom_read_byte(&eeprom_maximum_level))
			{
				level = eeprom_read_byte(&eeprom_maximum_level);
				status_information |= LIMIT_ERROR;
			}

			/* testing on the actual level here, not the EEPROM
			 * value */
			if (level > dali.level) {
				if (dali.level < eeprom_read_byte(&eeprom_minimum_level)) {
					dali.level = eeprom_read_byte(&eeprom_minimum_level);
				}

				fade_direction = FADE_TIME_UP;
				level_change = (level - dali.level);
			} else if (level < dali.level) {
				fade_direction = FADE_TIME_DOWN;
				level_change = (dali.level - level);
			} else {
				/* already at right level. */
				fade_direction = FADE_STOP;
				level_change = 0x00;
			}
		}

		if (dapc_sequence == true) {
			/* fade rate 1 as dimming speed */
			current_fade = 1;
			dapc_sequence_time = W200MS;
		} else {
			current_fade = eeprom_read_byte(&eeprom_fade_time);
		}

		/* Set new target dim level */
		eeprom_write_byte(&eeprom_target_level, level);

		if (current_fade == 0) {
			/* Fast fade mode */
			if (fast_fade_time == 0) {
				dali.level = level;
				fade_direction = FADE_DIRECT;
			} else {
				/* Formula 2^23 / (0.025*244*fast_fade_time) */
				step = ((uint32_t)40 <<	23) /
						(fast_fade_time * DALI_PWM_CLOCK_HZ);
				need_fade = true;
				status_information |= FADE_RUNNING;
			}
		} else {
			step = pgm_read_word(
					&flash_inv_fadetime_val[current_fade]);
			need_fade = true;
			status_information |= FADE_RUNNING;
		}

		/* Better watch the math here, so we don't get truncated
		 * intermediate results... */
		fade_step = step;
		fade_step = fade_step * level_change;
		/* The last *2 is due to the shift in the stored values for
		 * flash_inv_fadetime_val */
		fade_step = fade_step << 1;
		status_information |= LAMP_ARC_POWER_ON;
	}

	int_fade_step = fade_step;
	int_dali.long_level = dali.long_level;
	dali_hal_enable_fading_interrupt();
}

uint16_t dali_cmd_process_normal(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag)
{
	if ((slave_info->rec_data >= REFERENCE_SYSTEM_POWER) &&
			(slave_info->rec_data <= QUERY_EXTENDED_VERSION_NUMBER)) {
		return dali_cmd_process_extended_application(slave_info,
				repeat_flag);
	} else {
		return dali_cmd_process_common(slave_info, repeat_flag);
	}
}

uint16_t dali_cmd_process_common(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag)
{
	uint16_t ret;
	uint8_t current_fade;
	uint8_t temp;
	uint8_t i;
	uint8_t low;

	if ((slave_info->rec_data >= RESET) &&
			(slave_info->rec_data <= ENABLE_WRITE_MEMORY)) {
		if (repeat_flag == false) {
			return RECEIVE_FIRST;
		}
	}

	ret = ANSWER_NO;
	write_memory_enabled = false;
	dali_hal_disable_fading_interrupt();
	dali.long_level = int_dali.long_level;

	switch (slave_info->rec_data) {
	/* Extinguish the lamp without fading */
	case OFF:
		eeprom_write_byte(&eeprom_target_level, 0);
		status_information	&= ~(LAMP_ARC_POWER_ON + FADE_RUNNING +
				LIMIT_ERROR + POWER_FAILURE);
		dali.long_level = 0;
		fade_direction = FADE_DIRECT;
		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Dim up 200 ms using the selected fade rate if lamp is on */
	case UP:
		if (status_information & LAMP_ARC_POWER_ON) {
			fade_direction = FADE_RATE_UP;
			fade_time = W200MS;
			current_fade = eeprom_read_byte(&eeprom_fade_rate);
			fade_step = pgm_read_word(
					&flash_fade_rate_val[current_fade]);
			/* Shift 9 bits due to the shift in the stored values
			 * for flash_fade_rate_val */
			fade_step = fade_step << 9;
			need_fade = true;
			status_information |= FADE_RUNNING;
		} else {
			fade_direction = FADE_STOP;
		}

		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Dim down 200 ms using the selected fade rate if lamp is on */
	case DOWN:
		if (status_information & LAMP_ARC_POWER_ON) {
			fade_direction = FADE_RATE_DOWN;
			fade_time = W200MS;
			current_fade = eeprom_read_byte(&eeprom_fade_rate);
			fade_step = pgm_read_word(
					&flash_fade_rate_val[current_fade]);
			/* Shift 9 bits due to the shift in the stored values
			 * for flash_fade_rate_val */
			fade_step = fade_step << 9;
			need_fade = true;
			status_information |= FADE_RUNNING;
		} else {
			fade_direction = FADE_STOP;
		}

		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level one step higher without fading if lamp
	 * is on */
	case STEP_UP:
		if (status_information & LAMP_ARC_POWER_ON) {
			if (eeprom_read_byte(&eeprom_target_level) <
					eeprom_read_byte(&eeprom_maximum_level))
			{
				dali.level = dali.level + 1;
				eeprom_write_byte(&eeprom_target_level,	dali.level);
				status_information &= ~LIMIT_ERROR;
			} else {
				status_information |= LIMIT_ERROR;
			}

			fade_direction = FADE_DIRECT;
		}

		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level one step lower without fading if lamp
	 * is on */
	case STEP_DOWN:
		if (status_information & LAMP_ARC_POWER_ON) {
			if (eeprom_read_byte(&eeprom_target_level) >
					eeprom_read_byte(&eeprom_minimum_level))
			{
				dali.level = dali.level - 1;
				eeprom_write_byte(&eeprom_target_level,	dali.level);
				status_information &= ~LIMIT_ERROR;
			} else {
				status_information |= LIMIT_ERROR;
			}

			fade_direction = FADE_DIRECT;
		}

		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level to the maximum value. Turn on if off */
	case RECALL_MAX_LEVEL:
		status_information |= LAMP_ARC_POWER_ON;
		status_information &= ~(LIMIT_ERROR + POWER_FAILURE);
		dali.level = eeprom_read_byte(&eeprom_maximum_level);
		eeprom_write_byte(&eeprom_target_level, dali.level);
		fade_direction = FADE_DIRECT;
		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level to the minimum value. Turn on if off */
	case RECALL_MIN_LEVEL:
		status_information |= LAMP_ARC_POWER_ON;
		status_information &= ~(LIMIT_ERROR + POWER_FAILURE);
		dali.level = eeprom_read_byte(&eeprom_minimum_level);
		eeprom_write_byte(&eeprom_target_level, dali.level);
		fade_direction = FADE_DIRECT;
		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level one step lower without fading. Turn
	 * off if already at min level */
	case STEP_DOWN_AND_OFF:
		if (dali.level <= eeprom_read_byte(&eeprom_minimum_level)) {
			eeprom_write_byte(&eeprom_target_level, 0);
			dali.long_level = 0;
			status_information &= ~LAMP_ARC_POWER_ON;
		} else {
			dali.level = dali.level - 1;
			eeprom_write_byte(&eeprom_target_level, dali.level);
		}

		status_information &= ~(LIMIT_ERROR + POWER_FAILURE);
		fade_direction = FADE_DIRECT;
		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Set the actual arc power level one step higher without fading. Set to
	 * min level if off */
	case ON_AND_STEP_UP:
		if (dali.level == 0) {
			/* Set to minimum */
			status_information |= LAMP_ARC_POWER_ON;
			dali.level = eeprom_read_byte(&eeprom_minimum_level);
			eeprom_write_byte(&eeprom_target_level, dali.level);
			status_information &= ~LIMIT_ERROR;
		} else if (dali.level <
				eeprom_read_byte(&eeprom_maximum_level)) {
			/* Increase level without fading */
			dali.level = dali.level + 1;
			eeprom_write_byte(&eeprom_target_level, dali.level);
			status_information &= ~LIMIT_ERROR;
		} else {
			status_information |= LIMIT_ERROR;
		}

		status_information &= ~POWER_FAILURE;
		fade_direction = FADE_DIRECT;
		dapc_sequence = false;
		power_on_flag = false;
		break;

	/* Mark the start of a direct arc power control (DAPC) sequence */
	case ENABLE_DAPC_SEQUENCE:
		dapc_sequence = true;
		dapc_sequence_time = W200MS;
		break;

	/* Set the actual arc power level to the value stored for eeprom_scene x
	 * using the actual fade time. */
	case GO_TO_SCENE0:
	case GO_TO_SCENE1:
	case GO_TO_SCENE2:
	case GO_TO_SCENE3:
	case GO_TO_SCENE4:
	case GO_TO_SCENE5:
	case GO_TO_SCENE6:
	case GO_TO_SCENE7:
	case GO_TO_SCENE8:
	case GO_TO_SCENE9:
	case GO_TO_SCENE10:
	case GO_TO_SCENE11:
	case GO_TO_SCENE12:
	case GO_TO_SCENE13:
	case GO_TO_SCENE14:
	case GO_TO_SCENE15:
		temp = eeprom_read_byte(&eeprom_scene[slave_info->
				rec_data &	0x0F]);
		/* In function, arc power level is restricted by min/max level
		 * range */
		dali_cmd_direct_arc_power_control(temp);
		break;

	/* Reset the parameters to default settings */
	case RESET:
		dali.long_level = 0xfe000000;
		eeprom_write_byte(&eeprom_target_level, 0xFE);
		eeprom_write_byte(&eeprom_power_on_level, 0xFE);
		eeprom_write_byte(&eeprom_system_failure_level, 0xFE);
		eeprom_write_byte(&eeprom_minimum_level, 0x01);
		eeprom_write_byte(&eeprom_maximum_level, 0xFE);
		eeprom_write_byte(&eeprom_fade_rate, 0x07);
		eeprom_write_byte(&eeprom_fade_time, 0x00);

		eeprom_write_byte(&eeprom_search_address.high, 0xFF);
		eeprom_write_byte(&eeprom_search_address.mid, 0xFF);
		eeprom_write_byte(&eeprom_search_address.low, 0xFF);

		eeprom_write_byte(&eeprom_random_address.high, 0xFF);
		eeprom_write_byte(&eeprom_random_address.mid, 0xFF);
		eeprom_write_byte(&eeprom_random_address.low, 0xFF);

		eeprom_write_byte(&eeprom_group_0_7, 0x00);
		eeprom_write_byte(&eeprom_group_8_15, 0x00);
		for (i = 0; i < 16; i++) {
			eeprom_write_byte(&eeprom_scene[i], 0xFF);
		}
		fast_fade_time = 0x00;
		eeprom_write_byte(&eeprom_fast_fade_time, 0x00);
		eeprom_write_byte(&eeprom_dimming_curve, LOGARITHMIC);

		status_information &= ~(POWER_FAILURE + FADE_RUNNING +
				LIMIT_ERROR + LAMP_FAILURE);
		status_information |= RESET_STATE + LAMP_ARC_POWER_ON;
		failure_status &= ~CURRENT_PROTECTOR_ACTIVE;

		fade_direction = FADE_DIRECT;
		break;

	/* Store the current light level in the dtr */
	case STORE_ACTUAL_LEVEL_IN_THE_DTR:
		dtr = dali.level;
		break;

	/* Store the value in the dtr as the maximum level */
	case STORE_THE_DTR_AS_MAX_LEVEL:
		if (dtr > eeprom_read_byte(&eeprom_minimum_level)) {
			eeprom_write_byte(&eeprom_maximum_level, dtr);
		} else {
			/* Max can not be set to be below min */
			eeprom_write_byte(&eeprom_maximum_level,
					eeprom_read_byte(&eeprom_minimum_level));
		}

		if (dtr == POWER_MASK) {
			eeprom_write_byte(&eeprom_maximum_level, 254);
		}

		temp = eeprom_read_byte(&eeprom_maximum_level);
		if (dali.level > temp) {
			dali.level = temp;
			eeprom_write_byte(&eeprom_target_level, temp);
			fade_direction = FADE_DIRECT;
		}

		break;

	/* Store the value in the dtr as the minimum level */
	case STORE_THE_DTR_AS_MIN_LEVEL:
		if (dtr < eeprom_read_byte(&eeprom_physical_minimum_level)) {
			dtr = eeprom_read_byte(&eeprom_physical_minimum_level);
		} else if (dtr > eeprom_read_byte(&eeprom_maximum_level)) {
			dtr = eeprom_read_byte(&eeprom_maximum_level);
		}

		eeprom_write_byte(&eeprom_minimum_level, dtr);

		if ((dali.level < dtr) && (dali.level != POWER_OFF)) {
			dali.level = dtr;
			eeprom_write_byte(&eeprom_target_level, dtr);
			fade_direction = FADE_DIRECT;
		}

		break;

	/* Store the value in the dtr as the system failure level */
	case STORE_THE_DTR_AS_SYSTEM_FAILURE_LEVEL:
		eeprom_write_byte(&eeprom_system_failure_level, dtr);
		break;

	/* Store the value in the dtr as the power on level */
	case STORE_THE_DTR_AS_POWER_ON_LEVEL:
		eeprom_write_byte(&eeprom_power_on_level, dtr);
		break;

	/* Store the value in the dtr as the fade time */
	case STORE_THE_DTR_AS_FADE_TIME:
		/* Valid range for eeprom_fade_time is 0-15 */
		if (dtr > 0x0F) {
			dtr = 0x0F;
		}

		eeprom_write_byte(&eeprom_fade_time, (dtr & 0x0F));
		break;

	/* Store the value in the dtr as the fade rate */
	case STORE_THE_DTR_AS_FADE_RATE:
		/* Valid range for eeprom_fade_rate is 1-15, */
		if (dtr > 0x0F) {
			dtr = 0x0F;
		} else if(dtr == 0x00) { // for LED system 1 is OK.
			dtr = 1;
		}

		eeprom_write_byte(&eeprom_fade_rate, dtr);
		break;

	/* The value in the Data Transfer Register shall be stored as a new
	 * level for the eeprom_scene XXXX */
	case STORE_THE_DTR_AS_SCENE0:
	case STORE_THE_DTR_AS_SCENE1:
	case STORE_THE_DTR_AS_SCENE2:
	case STORE_THE_DTR_AS_SCENE3:
	case STORE_THE_DTR_AS_SCENE4:
	case STORE_THE_DTR_AS_SCENE5:
	case STORE_THE_DTR_AS_SCENE6:
	case STORE_THE_DTR_AS_SCENE7:
	case STORE_THE_DTR_AS_SCENE8:
	case STORE_THE_DTR_AS_SCENE9:
	case STORE_THE_DTR_AS_SCENE10:
	case STORE_THE_DTR_AS_SCENE11:
	case STORE_THE_DTR_AS_SCENE12:
	case STORE_THE_DTR_AS_SCENE13:
	case STORE_THE_DTR_AS_SCENE14:
	case STORE_THE_DTR_AS_SCENE15:
		eeprom_write_byte(
				&eeprom_scene[slave_info->rec_data & 0x0F], dtr);
		break;

	/* Removing the control gear from eeprom_scene XXXX means storing 
	 * 0b11111111 ('MASK' or 'DON NOT CHANGE') in eeprom_scene register XXXX */
	case REMOVE_FROM_SCENE0:
	case REMOVE_FROM_SCENE1:
	case REMOVE_FROM_SCENE2:
	case REMOVE_FROM_SCENE3:
	case REMOVE_FROM_SCENE4:
	case REMOVE_FROM_SCENE5:
	case REMOVE_FROM_SCENE6:
	case REMOVE_FROM_SCENE7:
	case REMOVE_FROM_SCENE8:
	case REMOVE_FROM_SCENE9:
	case REMOVE_FROM_SCENE10:
	case REMOVE_FROM_SCENE11:
	case REMOVE_FROM_SCENE12:
	case REMOVE_FROM_SCENE13:
	case REMOVE_FROM_SCENE14:
	case REMOVE_FROM_SCENE15:
		eeprom_write_byte(
				&eeprom_scene[slave_info->rec_data & 0x0F], 0xFF);
		break;

	/* The control gear shall be added to group XXXX */
	case ADD_TO_GROUP0:
	case ADD_TO_GROUP1:
	case ADD_TO_GROUP2:
	case ADD_TO_GROUP3:
	case ADD_TO_GROUP4:
	case ADD_TO_GROUP5:
	case ADD_TO_GROUP6:
	case ADD_TO_GROUP7:
		low = slave_info->rec_data & 0x07;
		temp = eeprom_read_byte(&eeprom_group_0_7);
		temp = temp | (1 << low);
		eeprom_write_byte(&eeprom_group_0_7, temp);
		break;

	case ADD_TO_GROUP8:
	case ADD_TO_GROUP9:
	case ADD_TO_GROUP10:
	case ADD_TO_GROUP11:
	case ADD_TO_GROUP12:
	case ADD_TO_GROUP13:
	case ADD_TO_GROUP14:
	case ADD_TO_GROUP15:
		low = slave_info->rec_data & 0x07;
		temp = eeprom_read_byte(&eeprom_group_8_15);
		temp = temp | (1 << low);
		eeprom_write_byte(&eeprom_group_8_15, temp);
		break;

	/* The control gear shall be removed from group XXXX */
	case REMOVE_FROM_GROUP0:
	case REMOVE_FROM_GROUP1:
	case REMOVE_FROM_GROUP2:
	case REMOVE_FROM_GROUP3:
	case REMOVE_FROM_GROUP4:
	case REMOVE_FROM_GROUP5:
	case REMOVE_FROM_GROUP6:
	case REMOVE_FROM_GROUP7:
		low = slave_info->rec_data & 0x07;
		temp = eeprom_read_byte(&eeprom_group_0_7);
		temp = temp & ~(1 << low);
		eeprom_write_byte(&eeprom_group_0_7, temp);
		break;

	case REMOVE_FROM_GROUP8:
	case REMOVE_FROM_GROUP9:
	case REMOVE_FROM_GROUP10:
	case REMOVE_FROM_GROUP11:
	case REMOVE_FROM_GROUP12:
	case REMOVE_FROM_GROUP13:
	case REMOVE_FROM_GROUP14:
	case REMOVE_FROM_GROUP15:
		low = slave_info->rec_data & 0x07;
		temp = eeprom_read_byte(&eeprom_group_8_15);
		temp = temp & ~(1 << low);
		eeprom_write_byte(&eeprom_group_8_15, temp);
		break;

	/* Save the value in the dtr as new short address */
	case STORE_DTR_AS_SHORT_ADDRESS:
		if (dtr == 0xFF) {
			eeprom_write_byte(&eeprom_short_address, 0xFF);
			status_information |= MISSING_SHORT_ADDR;
		} else if ((dtr & 0x81) == 0x01) {
			/* dtr = 0AAA AAA1, need to shift down a bit to get
			 * 00AAAAAA in eeprom_short_address */
			eeprom_write_byte(&eeprom_short_address, (dtr >> 1));
			status_information &= ~MISSING_SHORT_ADDR;
		}

		break;

	/* Enable subsequent writes to memory */
	case ENABLE_WRITE_MEMORY:
		write_memory_enabled = true;
		break;

	/* Queries related to status information */
	case QUERY_STATUS:
		if (true == dali_cmd_check_reset_state()) {
			status_information |= RESET_STATE;
		} else {
			status_information &= ~RESET_STATE;
		}

		ret = status_information;
		break;

	case QUERY_CONTROL_GEAR:
		/* There is a control gear */
		ret = ANSWER_YES;

		break;

	case QUERY_LAMP_FAILURE:
		/* bit 1	Lamp failure; 0 = OK */
		if ((status_information & LAMP_FAILURE) != 0x00) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_LAMP_POWER_ON:
		/* bit 2	Lamp arc power on; 0 = OFF */
		if ((status_information & LAMP_ARC_POWER_ON) != 0x00) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_LIMIT_ERROR:
		/* bit 3	Query: Limit Error; 0 = Last requested arc power
		 * level is between MIN and MAX LEVEL or OFF */
		if ((status_information & LIMIT_ERROR) != 0x00) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_RESET_STATE:
		if (true == dali_cmd_check_reset_state()) {
			status_information |= RESET_STATE;
			ret = ANSWER_YES;
		} else {
			status_information &= ~RESET_STATE;
		}

		break;

	case QUERY_MISSING_SHORT_ADDRESS:
		if ((status_information & MISSING_SHORT_ADDR) != 0x00) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_VERSION_NUMBER:
		ret = eeprom_read_byte(&eeprom_version_number);
		break;

	case QUERY_CONTENT_DTR:
		ret = dtr;
		break;

	case QUERY_DEVICE_TYPE:
		ret = DEVICE_TYPE;
		break;

	case QUERY_PHYSICAL_MINIMUM_LEVEL:
		ret = eeprom_read_byte(&eeprom_physical_minimum_level);
		break;

	case QUERY_POWER_FAILURE:
		/* bit 7 Query: "POWER FAILURE"? "0" = "No"; "RESET" or an arc
		 * power control command has been received since last power-on. */
		if ((status_information & POWER_FAILURE) != 0x00) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_CONTENT_DTR1:
		ret = dtr1;
		break;

	case QUERY_CONTENT_DTR2:
		ret = dtr2;
		break;

	/* Queries related to arc power parameter settings */
	case QUERY_ACTUAL_LEVEL:
		if ((status_information & LAMP_FAILURE) != 0x00) {
			/* Lamp failure, answer MASK */
			ret = POWER_MASK;
		} else {
			ret = dali.level;
		}

		break;

	case QUERY_MAX_LEVEL:
		ret = eeprom_read_byte(&eeprom_maximum_level);
		break;

	case QUERY_MIN_LEVEL:
		ret = eeprom_read_byte(&eeprom_minimum_level);
		break;

	case QUERY_POWER_ON_LEVEL:
		ret = eeprom_read_byte(&eeprom_power_on_level);
		break;

	case QUERY_SYSTEM_FAILURE_LEVEL:
		ret = eeprom_read_byte(&eeprom_system_failure_level);
		break;

	case QUERY_FADE_TIME_RATE:
		ret = (eeprom_read_byte(&eeprom_fade_time) << 4) |
				eeprom_read_byte(&eeprom_fade_rate);
		break;

	case QUERY_SCENE_LEVEL0:
	case QUERY_SCENE_LEVEL1:
	case QUERY_SCENE_LEVEL2:
	case QUERY_SCENE_LEVEL3:
	case QUERY_SCENE_LEVEL4:
	case QUERY_SCENE_LEVEL5:
	case QUERY_SCENE_LEVEL6:
	case QUERY_SCENE_LEVEL7:
	case QUERY_SCENE_LEVEL8:
	case QUERY_SCENE_LEVEL9:
	case QUERY_SCENE_LEVEL10:
	case QUERY_SCENE_LEVEL11:
	case QUERY_SCENE_LEVEL12:
	case QUERY_SCENE_LEVEL13:
	case QUERY_SCENE_LEVEL14:
	case QUERY_SCENE_LEVEL15:
		ret	= eeprom_read_byte(
				&eeprom_scene[slave_info->rec_data & 0x0F]);
		break;

	case QUERY_GROUPS_0_7:
		ret = eeprom_read_byte(&eeprom_group_0_7);
		break;

	case QUERY_GROUPS_8_15:
		ret = eeprom_read_byte(&eeprom_group_8_15);
		break;

	case QUERY_RANDOM_ADDRESS_H:
		ret = eeprom_read_byte(&eeprom_random_address.high);
		break;

	case QUERY_RANDOM_ADDRESS_M:
		ret = eeprom_read_byte(&eeprom_random_address.mid);
		break;

	case QUERY_RANDOM_ADDRESS_L:
		ret = eeprom_read_byte(&eeprom_random_address.low);
		break;

	case READ_MEMORY_LOCATION:
		/* select bank */
		if (dtr1 == BANK0) {
			if (dtr <= BANK0_LAST_MEMORY_LOCATION) {
				ret	= eeprom_read_byte(
						&eeprom_memory_bank0[dtr++]);
				dtr2 = eeprom_read_byte(
						&eeprom_memory_bank0[dtr]);
			}
		} else if (dtr1 == BANK1) {
			if (dtr <= BANK1_LAST_MEMORY_LOCATION) {
				ret	= eeprom_read_byte(
						&eeprom_memory_bank1[dtr++]);
				dtr2 = eeprom_read_byte(
						&eeprom_memory_bank1[dtr]);
			}
		}

		break;

	default:

		break;
	}
	int_fade_step = fade_step;
	int_dali.long_level = dali.long_level;
	int_fade_time = fade_time;
	dali_hal_enable_fading_interrupt();

	device_enabled = false;
	return ret;
}

uint16_t dali_cmd_process_extended_application(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag)
{
	uint16_t ret;
	uint8_t temp;

	write_memory_enabled = false;
	if ((slave_info->rec_data >= REFERENCE_SYSTEM_POWER) &&
			(slave_info->rec_data <= STORE_DTR_AS_FAST_FADE_TIME)) {
		if (repeat_flag == false) {
			return RECEIVE_FIRST;
		}
	}

	ret = ANSWER_NO;
	if (device_enabled == false) {
		return ret;
	}

	switch (slave_info->rec_data) {
	case REFERENCE_SYSTEM_POWER:
	case ENABLE_CURRENT_PROTECTOR:
	case DISABLE_CURRENT_PROTECTOR:
		break;

	case SELECT_DIMMING_CURVE:
		if (dtr <= LINEAR) {
			eeprom_write_byte(&eeprom_dimming_curve, dtr);
			temp = failure_status & REFERRENCE_MEASUREMENT_FAILED;
			if (dtr == LOGARITHMIC) {
				operation_mode
					&= ~NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE;
				eeprom_write_byte(
						&eeprom_failure_status_operation_mode, temp);
			} else {
				operation_mode
					|= NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE;
				eeprom_write_byte(
						&eeprom_failure_status_operation_mode,
						temp | NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE);
			}
		}

	case STORE_DTR_AS_FAST_FADE_TIME:
		if (dtr == 0) {
			fast_fade_time = 0;
		} else if (dtr < eeprom_read_byte(&eeprom_min_fast_fade_time)) {
			fast_fade_time = eeprom_read_byte(&eeprom_min_fast_fade_time);
		} else if (dtr <= MAX_FAST_FADE_TIME) {
			fast_fade_time = dtr;
		} else {
			fast_fade_time = MAX_FAST_FADE_TIME;
		}

		eeprom_write_byte(&eeprom_fast_fade_time, fast_fade_time);
		break;

	case QUERY_GEAR_TYPE:
		ret = eeprom_read_byte(&eeprom_gear_type);
		break;

	case QUERY_DIMMING_CURVE:
		ret = eeprom_read_byte(&eeprom_dimming_curve);
		break;

	case QUERY_POSSIBLE_OPERATING_MODES:
		ret = eeprom_read_byte(&eeprom_possible_operation_modes);
		break;

	case QUERY_FEATURES:
		ret = optional_features;
		break;

	case QUERY_FAILURE_STATUS:
		ret = failure_status;
		break;

	case QUERY_SHORT_CIRCUIT:
	case QUERY_OPEN_CIRCUIT:
	case QUERY_LOAD_DECREASE:
	case QUERY_LOAD_INCREASE:
	case QUERY_CURRENT_PROTECTOR_ACTIVE:
	case QUERY_THERMAL_SHUT_DOWN:
	case QUERY_THERMAL_OVERLOAD:
	case QUERY_REFERENCE_RUNNING:
	case QUERY_REFERENCE_MEASUREMENT_FAILED:
	case QUERY_CURRENT_PROTECTOR_ENABLED:
		break;

	case QUERY_OPERATING_MODE:
		ret = operation_mode;
		break;

	case QUERY_FAST_FADE_TIME:
		ret = fast_fade_time;
		break;

	case QUERY_MIN_FAST_FADE_TIME:
		ret = eeprom_read_byte(&eeprom_min_fast_fade_time);
		break;

	case QUERY_EXTENDED_VERSION_NUMBER:
		ret = EXTENDED_VER_NUM;
		break;

	default:
		break;
	}

	device_enabled = false;
	return ret;
}

uint16_t dali_cmd_process_special(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag)
{
	uint16_t ret;
	uint8_t temp_short_addr;
	uint8_t temp = 0;
	uint8_t enable_device_cmd = 0;
	uint8_t enable_memory_write = 0;
	uint32_t temp_random_addr, temp_search_addr;

	ret = ANSWER_NO;

	dali_hal_disable_fading_interrupt();
	w15min_waiting_time = int_w15min_waiting_time;

	if ((slave_info->rec_addr >= RANDOMISE) &&
			(slave_info->rec_addr <= PHYSICAL_SELECTION)) {
		if (w15min_waiting_time == 0) {
			return ret;
		}
	}

	temp_random_addr
		= ((uint32_t)eeprom_read_byte(&eeprom_random_address.high) << 16) +
			((uint32_t)eeprom_read_byte(&eeprom_random_address.mid) << 8) +
			(uint32_t)eeprom_read_byte(&eeprom_random_address.low);

	temp_search_addr
		= ((uint32_t)eeprom_read_byte(&eeprom_search_address.high) << 16) +
			((uint32_t)eeprom_read_byte(&eeprom_search_address.mid) << 8) +
			(uint32_t)eeprom_read_byte(&eeprom_search_address.low);
	/* Short address is often transferred in the form 0AAA AAA1, here change
	 * this to  the form 00AA AAAA */
	temp_short_addr = ((slave_info->rec_data & ADDR_SHORT_A) >> 1);

	switch (slave_info->rec_addr) {
	case TERMINATE:
		/* abort the initialise time period */
		w15min_waiting_time = 0;

		physical_is_selected = false;
		physical_selection_mode = false;
		break;

	case DATA_TRANSFER_REGISTER:
		dtr = slave_info->rec_data;
		break;

	case INITIALISE:
		if (repeat_flag == false) {
			return RECEIVE_FIRST;
		}

		if (slave_info->rec_data == 0) {
			temp = 1;
		} else if (slave_info->rec_data == POWER_MASK) {
			if (eeprom_read_byte(&eeprom_short_address) == POWER_MASK) {
				temp = 1;
			}
		} else if ((slave_info->rec_data & 0x81) == 0x01) {
			/* check short address */
			if (temp_short_addr ==
					eeprom_read_byte(&eeprom_short_address))
			{
				temp = 1;
			}
		}

		if (temp) {
			withdraw = 0;
			physical_is_selected = false;
			physical_selection_mode = false;
			w15min_waiting_time = W15MIN;
		}

		break;

	case RANDOMISE:
		if (repeat_flag == false) {
			return RECEIVE_FIRST;
		}

		/* Use the current timer value as seed for the random generator */
		srand(SEED);
		eeprom_write_byte(&eeprom_random_address.high, rand());
		eeprom_write_byte(&eeprom_random_address.mid, rand());
		eeprom_write_byte(&eeprom_random_address.low, rand());
		break;

	case COMPARE:
		if (physical_selection_mode == false) {
			if (withdraw == 0) {
				if (temp_random_addr <= temp_search_addr) {
					ret = ANSWER_YES;
				}
			}
		}

		break;

	case WITHDRAW:
		/* Set withdraw flag */
		if (temp_random_addr == temp_search_addr) {
			withdraw = 1;
		}

		break;

	case SEARCHADDRH:
		eeprom_write_byte(&eeprom_search_address.high,
				slave_info->rec_data);
		break;

	case SEARCHADDRM:
		eeprom_write_byte(&eeprom_search_address.mid,
				slave_info->rec_data);
		break;

	case SEARCHADDRL:
		eeprom_write_byte(&eeprom_search_address.low,
				slave_info->rec_data);
		break;

	case PROGRAM_SHORT_ADDRESS:
		if (slave_info->rec_data == 0xFF) {
			/* Short address 0xFF means short address deleted */
			eeprom_write_byte(&eeprom_short_address, 0xFF);
			status_information |= MISSING_SHORT_ADDR;
		} else if ((temp_random_addr == temp_search_addr) ||
				(physical_is_selected == true)) {
			/* Address selected */
			if ((slave_info->rec_data & 0x01) == 0x01) {
				/* Stored as 00AA AAAA in EEPROM */
				eeprom_write_byte(&eeprom_short_address,
						temp_short_addr);
				status_information &= ~MISSING_SHORT_ADDR;
			}
		}

		break;

	case VERIFY_SHORT_ADDRESS:
		if (eeprom_read_byte(&eeprom_short_address) ==
				temp_short_addr) {
			ret = ANSWER_YES;
		}

		break;

	case QUERY_SHORT_ADDRESS:
		if (physical_selection_mode == true) {
			if (physical_is_selected == true) {
				ret	= (eeprom_read_byte(&
						eeprom_short_address) << 1) | 0x01;
			}
		} else if (temp_random_addr == temp_search_addr) {
			ret	= (eeprom_read_byte(&eeprom_short_address) << 1) | 0x01;
		}

		break;

	case PHYSICAL_SELECTION:
		physical_selection_mode = true;
		break;

	case ENABLE_DEVICE_TYPE:
		if (slave_info->rec_data == DEVICE_TYPE) {
			device_enabled = true;
		}

		enable_device_cmd = 1;
		break;

	case DATA_TRANSFER_REGISTER_1:
		dtr1 = slave_info->rec_data;
		break;

	case DATA_TRANSFER_REGISTER_2:
		dtr2 = slave_info->rec_data;
		break;

	case WRITE_MEMORY_LOCATION:
		if (write_memory_enabled == false) {
			break;
		}

		enable_memory_write = 1;
		temp = 0;
		if (dtr1 == BANK1) {
			if (dtr < 0x02) {
				/* read-only memory */
				temp = 1;
			} else if ((dtr == 0x02) || (dtr == 0x0F)) { 
				/* read/write memory */
				temp = 2;
			} else if ((dtr > 0x02) && (dtr < 0x0F)) {
				/* lockable memory */
				if (eeprom_read_byte(&eeprom_memory_bank1[2]) ==
						NOT_LOCK) {
					temp = 2;
				}
			}

			/* only inside bank1 range update the pointer dtr */
			if (temp > 0) {
				/* write memory */
				if (temp == 2) {
					/* update CS */
					temp = eeprom_read_byte(&eeprom_memory_bank1[1]) +
							eeprom_read_byte(&eeprom_memory_bank1[dtr])
							- slave_info->rec_data;

					eeprom_write_byte(&eeprom_memory_bank1[dtr],
							slave_info->rec_data);
					eeprom_write_byte(
							&eeprom_memory_bank1[1], temp);
					ret = slave_info->rec_data;
				}
				dtr++;
			}
		}
		break;

	default:
		break;
	}

	int_w15min_waiting_time = w15min_waiting_time;
	dali_hal_enable_fading_interrupt();

	if (enable_device_cmd == 0) {
		device_enabled = false;
	}

	if (enable_memory_write == 0) {
		write_memory_enabled = false;
	}

	return ret;
}

/**
 *  \brief check if it is reset state.
 *
 *  \returns true means reset state, false not
 */
bool dali_cmd_check_reset_state(void)
{
	uint8_t i;

	if (dali.level != 0xFE) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_power_on_level) != 0xFE) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_system_failure_level) != 0xFE) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_minimum_level) != 0x01) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_maximum_level) != 0xFE) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_fade_rate) != 0x07) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_fade_time) != 0x00) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_search_address.high) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_search_address.mid) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_search_address.low) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_random_address.high) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_random_address.mid) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_random_address.low) != 0xFF) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_group_0_7) != 0x00) {
		return false;
	}

	if (eeprom_read_byte(&eeprom_group_8_15) != 0x00) {
		return false;
	}

	for (i = 0; i < 16; i++) {
		if (eeprom_read_byte(&eeprom_scene[i]) != 0xFF) {
			return false;
		}
	}
	
	if(operation_mode & NON_LOGARITHMIC_DIMMING_CURVE_ACTIVE) {
		return false;
	}
	
	if (eeprom_read_byte(&eeprom_fast_fade_time) != 0x00) {
		return false;
	}
	return true;
}

/**
 *  \brief Write dali data directly to PWM output, no fading.
 *
 *  \param dali_value is the power level to be set.
 */
void dali_cmd_set_pwm_output(uint8_t dali_value)
{
	uint8_t temp;

	if (eeprom_read_byte(&eeprom_dimming_curve) == LOGARITHMIC) {
		/* Upper 4 of the 12 bits PWM value, stored two 4-bit values per
		 * byte */
		temp = eeprom_read_byte(&eeprom_high_pwm_val[dali_value >> 1]);

		if ((dali_value & 0x01) == 0x00) {
			/* Even number, data is stored as lower 4 bit */
			DALI_PWM_OCRH = temp & 0x0F;
		} else {
			/* Odd number, data is stored as upper 4 bit */
			DALI_PWM_OCRH = (temp & 0xF0) >> 4;
		}

		/* 16-bit register: Write high-low, Read low-high. */
		DALI_PWM_OCRL = eeprom_read_byte(&eeprom_low_pwm_val[dali_value]);
	} else {
		/* Linear curve, n*4095/254 */
		DALI_PWM_OCR = (uint16_t)(dali_value * DALI_PWM_TC_TOP) / 254;
	}
}

/**
 *  \brief Calculate which PWM output corresponds to the given dali value.
 *
 *  \param dali_value is the power level to be set.
 *
 *  \return corresponding PWM value
 */
uint16_t dali_cmd_read_pwm_value(uint8_t dali_value)
{
	uint16_t ret;
	uint8_t temp;

	if (eeprom_read_byte(&eeprom_dimming_curve) == LOGARITHMIC) {
		/* Upper 4 of the 12 bits PWM value, stored two 4-bit values per
		 * byte */
		temp = eeprom_read_byte(&eeprom_high_pwm_val[dali_value >> 1]);
		if ((dali_value & 0x01) == 0x00) {
			/* Even number, data is stored as lower 4 bit */
			ret = (temp & 0x0F) << 8;
		} else {
			/* Odd number, data is stored as upper 4 bit */
			ret = (temp & 0xF0) << 4;
		}

		ret = ret + eeprom_read_byte(&eeprom_low_pwm_val[dali_value]);
	} else {
		/* Linear curve, n*4095/254 */
		ret = (uint16_t)(dali_value * DALI_PWM_TC_TOP) / 254;
	}

	return ret;
}

void dali_process_power_on(void)
{
	if (power_on_flag == true) {
		if (power_on_time == 0) {
			power_on_flag = false;
			if (eeprom_read_byte(&eeprom_power_on_level) ==
					POWER_MASK) {
				dali.level = eeprom_read_byte(
						&eeprom_target_level);
			} else {
				if ((eeprom_read_byte(&eeprom_power_on_level) <
						eeprom_read_byte(&eeprom_minimum_level)) &&
						(eeprom_read_byte(&eeprom_power_on_level) !=
						POWER_OFF)) {
					dali.level = eeprom_read_byte(&eeprom_minimum_level);
				} else if (eeprom_read_byte(&eeprom_power_on_level) >
						eeprom_read_byte(&eeprom_maximum_level)) {
					dali.level = eeprom_read_byte(&eeprom_maximum_level);
				} else {
					dali.level = eeprom_read_byte(&eeprom_power_on_level);
				}
				eeprom_write_byte(&eeprom_target_level,	dali.level);
			}

			if (dali.level == POWER_OFF) {
				status_information &= ~LAMP_ARC_POWER_ON;
			} else {
				status_information |= LAMP_ARC_POWER_ON;
			}

			int_dali.level = dali.level;
			fade_direction = FADE_DIRECT;
			dali_hal_enable_led_driver();
		}
	}
}

void dali_process_interface_failure(void)
{
	uint8_t temp;
	if (service_info.interface_fail_flag) {
		service_info.interface_fail_flag = 0;
		temp = eeprom_read_byte(&eeprom_system_failure_level);
		if (temp != POWER_MASK) {
			if ((temp < eeprom_read_byte(&eeprom_minimum_level)) &&
					(temp != POWER_OFF)) {
				temp = eeprom_read_byte(&eeprom_minimum_level);
			} else if (temp > eeprom_read_byte(&eeprom_maximum_level)) {
				temp = eeprom_read_byte(&eeprom_maximum_level);
			}

			dali.level = temp;
			int_dali.level = temp;
			eeprom_write_byte(&eeprom_target_level, dali.level);
			fade_direction = FADE_DIRECT;
		}
	}
}

/**
 *  \brief Mainly realize the power fading function here
 */
static void dali_cmd_fading_interrupt(void)
{
	uint8_t temp_level, temp0, temp1;
	uint16_t temp_val0, temp_val1;
	uint32_t temp_fade_step;
	uint32_t temp_long_level;

	/* Using this a lot here, to save code use local parameter */
	temp_fade_step = int_fade_step;
	temp_level = int_dali.level;
	temp_long_level = int_dali.long_level;

	if (power_on_flag == true) {
		if (power_on_time > 0) {
			power_on_time--;
		}
	}

	if (int_fade_time > 0) {
		int_fade_time--;
	}

	if (int_w15min_waiting_time > 0) {
		int_w15min_waiting_time--;
	}

	if (dapc_sequence == true) {
		if (dapc_sequence_time > 0) {
			dapc_sequence_time--;
		} else {
			dapc_sequence = false;
			eeprom_write_byte(&eeprom_target_level, temp_level);
			fade_direction = FADE_STOP;
		}
	}

	switch (fade_direction) {
	case FADE_IDLE:
		break;

	case FADE_STOP:
		need_fade = false;
		status_information &= ~FADE_RUNNING;
		fade_direction = FADE_IDLE;
		break;

	/* Fade using int_fadetime. Actually running this as a fade rate
	 * (inv_int_fadetime_val), not directly timed. */
	case FADE_TIME_UP:
		/* Rounding errors may then cause slight changes in fade time,
		 * but the target level will still be the correct one. */
		if (temp_level < eeprom_read_byte(&eeprom_target_level)) {
			/* Increase level */
			temp_long_level = temp_long_level + temp_fade_step;
		} else {
			/* Turn off fading when done. */
			fade_direction = FADE_STOP;
		}

		break;

	/* Fade using int_fadetime.This fades down, but does not turn off the
	 * lamp. It will stop at minimum level. */
	case FADE_TIME_DOWN:
		if (temp_level > eeprom_read_byte(&eeprom_target_level)) {
			/* decrease level */
			if (temp_long_level <= temp_fade_step) {
				temp_long_level = 0;
			} else {
				temp_long_level = temp_long_level - temp_fade_step;
			}
		} else {
			/* Turn off fading when done. */
			fade_direction = FADE_STOP;
		}

		break;

	/* Fade using int_fadetime.This fades down, and will turn off the lamp
	 * if the level gets that low. */
	case FADE_TIME_DOWN_OFF:
		if (temp_level >= eeprom_read_byte(&eeprom_minimum_level)) {
			/* decrease level */
			if (temp_long_level <= temp_fade_step) {
				temp_long_level = 0;
			} else {
				temp_long_level = temp_long_level - temp_fade_step;
			}
		} else {
			/* Once we have reached minimum level, turn off the lamp */
			status_information &= ~LAMP_ARC_POWER_ON;
			temp_long_level = 0;
			fade_direction = FADE_STOP;
		}

		break;

	/* Fade using eeprom_fade_rate (flash_fade_rate_val). */
	case FADE_RATE_UP:
		if (temp_level >= eeprom_read_byte(&eeprom_maximum_level)) {
			temp_level = eeprom_read_byte(&eeprom_maximum_level);
			temp_long_level = (uint32_t)temp_level << 24;
			eeprom_write_byte(&eeprom_target_level, temp_level);
			status_information |= LIMIT_ERROR;
			/* Turn off fading when done. */
			fade_direction = FADE_STOP;
		} else {
			if (int_fade_time > 0) {
				/* Still fading up */
				temp_long_level = temp_long_level + temp_fade_step;	
			} else {
				/* Done fading */
				status_information &= ~LIMIT_ERROR;
				eeprom_write_byte(&eeprom_target_level, temp_level);
				/* Turn off fading when done. */
				fade_direction = FADE_STOP;
			}
		}

		break;

	/* Fade using eeprom_fade_rate (flash_fade_rate_val). Does not turn off
	 * the lamp. */
	case FADE_RATE_DOWN:
		if (temp_level < eeprom_read_byte(&eeprom_minimum_level)) {
			temp_level = eeprom_read_byte(&eeprom_minimum_level);
			temp_long_level = (uint32_t)temp_level << 24;
			eeprom_write_byte(&eeprom_target_level, temp_level);
			status_information |= LIMIT_ERROR;
			/* Turn off fading when done. */
			fade_direction = FADE_STOP;
		} else {
			if (int_fade_time > 0) {
				/* Still fading down */
				temp_long_level = temp_long_level - temp_fade_step;	
			} else {
				/* Done fading */
				status_information &= ~LIMIT_ERROR;
				eeprom_write_byte(&eeprom_target_level, temp_level);
				/* Turn off fading when done. */
				fade_direction = FADE_STOP;
			}
		}

		break;

	/* Output directly */
	case FADE_DIRECT:
		dali_cmd_set_pwm_output(temp_level);
		temp_long_level = (uint32_t)temp_level << 24;
		status_information &= ~FADE_RUNNING;
		fade_direction = FADE_IDLE;
		break;

	default:
		break;
	}

	if (need_fade == true) {
		/* Current dali level */
		temp0 = temp_long_level >> 24;
		/* First 8 bit of the dali level fraction */
		temp1 = temp_long_level >> 16;
		temp_val0 = dali_cmd_read_pwm_value(temp0);
		/* Linear interpolation between two dali steps. Difference
		 * between two steps is maximum 110 in PWM output. */
		temp_val1 = ((dali_cmd_read_pwm_value(temp0 + 1) -
				dali_cmd_read_pwm_value(temp0)) * temp1) >> 8;

		DALI_PWM_OCR = temp_val0 + temp_val1;
	}

	int_dali.long_level = temp_long_level;
}
