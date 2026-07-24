/**
 * \file
 *
 * \brief Process dali slave transmission frame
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
#include <avr/eeprom.h>
#include "dali_hal.h"
#include "dali_frame.h"
#include "dali_cmd.h"
#include "dali_top.h"

#define SPECIAL_CMD_LOW      TERMINATE
#define SPECIAL_CMD_HIGH     WRITE_MEMORY_LOCATION

/* Address type */
#define NOT_ME               0x00
#define GROUP_ADDR           0x01
#define BROADCAST            0x02
#define SHORT_ADDR           0x03
#define SPECIAL_CMD          0x04

/* Time used in frame */
#define BEFORE_FORWARD_FRAMES_TIME (22 * DALI_FRAME_DECODE_TICK)
#define BEFORE_BACKWARD_FRAME_TIME (12 * DALI_FRAME_DECODE_TICK)
#define REPETITION_110MS           (264 * DALI_FRAME_DECODE_TICK)

/* Frame transmission state */
enum {IDLE, FORWARD_FRAME, FORWARD_BACKWARD_DELAY, FORWARD_IDLE_DELAY,
      FORWARD_REPEAT_FRAME, FORWARD_REPEAT_DELAY,
      BACKWARD_FRAME_ANSWER, BACKWARD_IDLE_DELAY};

uint8_t data_backup;
uint8_t frame_state;

uint8_t dali_frame_check_addr(dali_slave_service_info_t *slave_info);
uint8_t dali_frame_process_data(dali_slave_service_info_t *slave_info,
		uint8_t addr_type, bool repeat_flag);

void dali_frame_init(void)
{
	dali_cmd_init();
	frame_state = IDLE;
}

void dali_frame_process_state(void)
{
	uint8_t addr_type;
	switch (frame_state) {
	case IDLE:
		frame_state = FORWARD_FRAME;
		service_info.get_new_frame = false;
		break;

	case FORWARD_FRAME:
		if (service_info.get_new_frame == true) {
			service_info.frame_time = 0;
			service_info.get_new_frame = false;
			addr_type = dali_frame_check_addr(&service_info);
			if (addr_type != NOT_ME) {
				frame_state = dali_frame_process_data(
						&service_info, addr_type, false);
			}					
		}

		break;

	case FORWARD_REPEAT_FRAME:
		if ((service_info.frame_time < REPETITION_110MS) &&
				(service_info.frame_time >= BEFORE_FORWARD_FRAMES_TIME)) {
			if (service_info.get_new_frame == true) {
				service_info.get_new_frame = false;
				addr_type = dali_frame_check_addr(&service_info);
				if (addr_type != NOT_ME) {
					if (data_backup ==	service_info.rec_data) {
						dali_frame_process_data(&service_info, addr_type, true);
						frame_state = IDLE;
					} else {
						/* if send command in-between, */
						frame_state	= FORWARD_REPEAT_DELAY;
					}
				}
			}
		} else if (service_info.frame_time >= REPETITION_110MS) {
			frame_state = IDLE;
		}

		break;

	case FORWARD_REPEAT_DELAY:
		if (service_info.frame_time >= REPETITION_110MS) {
			frame_state = IDLE;
		}

		break;

	case FORWARD_BACKWARD_DELAY:
		if (service_info.frame_time >= BEFORE_BACKWARD_FRAME_TIME) {
			/* start backward frame */
			dali_hal_forward_decode_disable();
			service_info.send_status = true;
			frame_state = BACKWARD_FRAME_ANSWER;
		}

		break;

	case BACKWARD_FRAME_ANSWER:
		if (service_info.send_status == 0) {
			dali_hal_forward_decode_enable();
			service_info.frame_time = 0;
			frame_state = BACKWARD_IDLE_DELAY;
		}

		break;

	case FORWARD_IDLE_DELAY:
	case BACKWARD_IDLE_DELAY:
		if (service_info.frame_time >= BEFORE_FORWARD_FRAMES_TIME) {
			frame_state = IDLE;
		}

		break;

	default:
		break;
	}
}

/**
 *  \brief Check the dali address type.
 *
 *  \param slave_info pointer to the struct of dali slave information.
 *
 *  \returns the address type
 *
 */
uint8_t dali_frame_check_addr(dali_slave_service_info_t *slave_info)
{
	uint8_t temp;
	/* group or broadcast address */
	if (slave_info->rec_addr & ADDR_Y) {
		if ((slave_info->rec_addr & ADDR_NON_SHORT) == 0) {
			/* group address, 0-15 */
			temp = (slave_info->rec_addr & ADDR_GROUP_A) >> 1;
			if (temp < 8) {
				if(eeprom_read_byte(&eeprom_group_0_7) & (1 << temp)) {
					return GROUP_ADDR;
				}
			} else {
				if(eeprom_read_byte(&eeprom_group_8_15) & (1 << (temp - 8))) {
					return GROUP_ADDR;
				}
			}
		} else if ((slave_info->rec_addr & ADDR_BROADCAST) ==
				ADDR_BROADCAST) {
			return BROADCAST;
		} else if ((slave_info->rec_addr >= SPECIAL_CMD_LOW) &&
				(slave_info->rec_addr <= SPECIAL_CMD_HIGH)) {
			return SPECIAL_CMD;
		}
	} else if ((slave_info->rec_addr & ADDR_SHORT_A) ==
			(eeprom_read_byte(&eeprom_short_address) << 1)) {
		return SHORT_ADDR;
	}
	return NOT_ME;
}

/**
 *  \brief Process the dali address and command. Frame_state should be changed
 *   according to the command.
 *
 *  \param slave_info pointer to the struct of dali slave information.
 *  \param addr_type indicate the address type.
 *  \param repeat_flag indicate repetition of configuration command.
 *   false: first received, true: second received.
 *
 *  \returns the frame state
 *
 */
uint8_t dali_frame_process_data(dali_slave_service_info_t *slave_info,
		uint8_t addr_type, bool repeat_flag)
{
	uint8_t ret = FORWARD_IDLE_DELAY;
	uint16_t response;

	if (slave_info->rec_addr & ADDR_S) {
		if (addr_type == SPECIAL_CMD) {
			response = dali_cmd_process_special(slave_info, repeat_flag);
		} else {
			response = dali_cmd_process_normal(slave_info, repeat_flag);
		}

		if (response == RECEIVE_FIRST) {
			data_backup = slave_info->rec_data;
			ret = FORWARD_REPEAT_FRAME;
		} else if (response != ANSWER_NO) {
			slave_info->send_data = (uint8_t)response;
			ret = FORWARD_BACKWARD_DELAY;
		}
		
	} else if (addr_type != SPECIAL_CMD) {
		dali_cmd_direct_arc_power_control(slave_info->rec_data);
	}
	return ret;
}

void dali_slave_set_addr_to_service(uint8_t address)
{
	service_info.rec_addr = address;
}

void dali_slave_set_data_to_service(uint8_t data)
{
	service_info.rec_data = data;
}

uint8_t dali_slave_get_send_status_from_service(void)
{
	return service_info.send_status;
}

void dali_slave_set_send_status_to_service(uint8_t status)
{
	service_info.send_status = status;
}

void dali_slave_frame_time_inc(void)
{
	service_info.frame_time++;
}

void dali_slave_set_fail_flag_to_service(uint8_t flag)
{
	service_info.interface_fail_flag = flag;
}

void dali_slave_set_frame_flag_to_service(bool flag)
{
	service_info.get_new_frame = flag;
}

uint8_t dali_slave_get_send_data_from_service(void)
{
	return service_info.send_data;
}