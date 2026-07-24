/**
 * \file
 *
 * \brief Decode and encode dali transmission bits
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
#include "dali_bit.h"
#include "dali_top.h"
#include "pcint.h"

#define BIT_START            0xFF
#define BIT_0                0x01
#define BIT_1                0x02
#define BIT_2                0x03
#define BIT_3                0x04
#define BIT_4                0x05
#define BIT_5                0x06
#define BIT_6                0x07
#define BIT_7                0x08
#define BIT_8                0x09
#define BIT_9                0x0A
#define BIT_10               0x0B
#define BIT_11               0x0C
#define BIT_12               0x0D
#define BIT_13               0x0E
#define BIT_14               0x0F
#define BIT_15               0x10
#define BIT_STOP1            0x11
#define BIT_STOP2            0x12

#define MIN_TE_CNT           (NOR_TE_CNT - 5)
#define MAX_TE_CNT           (NOR_TE_CNT + 5)

#define MIN_2TE_CNT          (2 * MIN_TE_CNT)
#define MAX_2TE_CNT          (2 * MAX_TE_CNT)
#define STOP_CNT             (4 * NOR_TE_CNT)
   /* 500ms */
#define FAIL_TIME            (1200 * NOR_TE_CNT)

/* dali output */
#define DALI_OUTPORT         PORTB
#define DALI_TOGGLE_OUTPORT  PINB
#define DALI_OUTPUT          PORTB1

/* PWM output pin */
#define PWM_OUTPUT           PORTB2

/* dali input */
#define DALI_INPORT          PINC
#define DALI_INPUT           PC2

#define LOW  0

volatile uint8_t level_time;
volatile uint8_t status_receive;
volatile uint8_t pin_level;
volatile uint16_t interface_fail_time = 0;
volatile uint8_t dali_rec_addr, dali_rec_data;
volatile uint8_t send_status, interface_fail_flag = 0;
volatile uint8_t dali_send_data;

void dali_bit_pcint_interrupt(void);

void dali_bit_init(void)
{
	/* I/O port initialization */
	DDRB = (1 << DALI_OUTPUT) | (1 << PWM_OUTPUT);
	/* Set idle line high voltage */
	DALI_OUTPORT |= (1 << DALI_OUTPUT);
	pin_level = DALI_INPORT & (1 << DALI_INPUT);

	/* PCINT10 is dali input pin */
	pcint_set_pin_change(PCINT_PIN_14_8, PCINT10, PCINT_ENABLE);
	pcint_set_interrupt(PCINT_PCIE_PIN_14_8, PCINT_ENABLE);
	pcint_interrupt_callback(PCINT_PCIE_PIN_14_8, dali_bit_pcint_interrupt);
}

/**
 * \brief External pin interrupt handler
 *
 * This is the handler for external pin interrupt
 */
void dali_bit_pcint_interrupt(void)
{
	static uint8_t bit_index;
	uint8_t bit_index_temp;
	uint8_t dali_bit_rx;

	bit_index_temp = bit_index;
	pin_level = DALI_INPORT & (1 << DALI_INPUT);
    
	if (status_receive == 0) {
		if (pin_level == LOW) {
			/* dali bus falling edge indicates start bit */
			bit_index_temp = 0;
			status_receive = BIT_START;
			dali_rec_addr = 0;
			dali_rec_data = 0;
		}
	} else if (status_receive == BIT_START) {
		/* dali pin must be high after the second INT0 edge */
		if ((level_time > MIN_TE_CNT) && (level_time < MAX_TE_CNT)) {
			/* get the start bit and get ready for 16 bit data. */
			status_receive = BIT_0;
			bit_index_temp += 1;
		} else {
			/* Start bit error */
			status_receive = 0;
		}
	} else if (status_receive < BIT_STOP1) {
		if (level_time > MIN_2TE_CNT) {
			/* Long level (2xTe) is detected */
			bit_index_temp += 2;
		} else if ((level_time > MIN_TE_CNT) &&
				(level_time < MAX_TE_CNT)) {
			/* Short level (1xTe) is detected */
			bit_index_temp += 1;
		} else {
			status_receive = 0;
		}

		if (bit_index_temp >= 34) {
			/* If the last Te is low (dali bit 0), a rising edge is
			 * detected before stop bit */
			status_receive = BIT_STOP1;
		}

		/* Decode dali bit at every second Te bit */
		if (bit_index_temp & 0x01) {
			/* shift out the lowest bit to get dali bit */
			dali_bit_rx = bit_index_temp >> 1;
			if (dali_bit_rx <= BIT_7) {
				/* get the address byte */
				dali_rec_addr <<= 1;
				if (pin_level) {
					dali_rec_addr |= 0x01;
				}
			} else {
				/* get the data byte */
				dali_rec_data <<= 1;
				if (pin_level) {
					dali_rec_data |= 0x01;
					if (dali_bit_rx == BIT_15) {
						/* if the last Te is high (dali bit 1), a Te 
						 * high period is added before stop bit */
						status_receive = BIT_STOP2;
					}
				}
			}
		}
	} else {
		status_receive = 0;
	}
	
	dali_slave_set_addr_to_service(dali_rec_addr);
	dali_slave_set_data_to_service(dali_rec_data);
	bit_index = bit_index_temp;
	TCNT0 = 0;
	level_time = 0;
}

void dali_bit_timer_interrupt(void)
{
	static uint8_t dali_bit_index;
	static uint8_t bit_length;
	uint8_t dali_bit_tx;
	uint8_t bit_length_temp;
	dali_slave_frame_time_inc();
	send_status = dali_slave_get_send_status_from_service();
	dali_send_data = dali_slave_get_send_data_from_service();
	if (pin_level == LOW) {
		if (interface_fail_time == FAIL_TIME) {
			dali_slave_set_fail_flag_to_service(1);
			interface_fail_time++;
		} else if (interface_fail_time < FAIL_TIME) {
			interface_fail_time++;
		}
	} else {
		interface_fail_time = 0;
	}

	if (status_receive) {
		level_time++;
		if (status_receive == BIT_STOP2) {
			if (DALI_INPORT & (1 << DALI_INPUT)) {
				if (level_time > (STOP_CNT + NOR_TE_CNT)) {
					/* Stop bit */
					status_receive = 0;
					/* Receive complete */
					dali_slave_set_frame_flag_to_service(true);
				}
			} else {
				/* Stop bit error if dali pin low */
				status_receive = 0;
			}
		} else if (status_receive == BIT_STOP1) {
			if (DALI_INPORT & (1 << DALI_INPUT)) {
				if (level_time > STOP_CNT) {
					/* Stop bit */
					status_receive = 0;
					/* Receive complete */
					dali_slave_set_frame_flag_to_service(true);
				}
			} else {
				/* Stop bit error if dali pin low */
				status_receive = 0;
			}
		} else {
			if (level_time > MAX_2TE_CNT) {
				/* Error */
				status_receive = 0;
			}
		}
	} else if (send_status) {
		/* send dali backward frame */
		dali_bit_tx = dali_bit_index;
		bit_length_temp = bit_length;
		bit_length_temp++;
		if (send_status != BIT_STOP1) {
			/* Backward data byte */
			if (dali_bit_tx == 0) {
				/* Start bit */
				if (bit_length_temp == 1) {
					DALI_OUTPORT &= ~(1 << DALI_OUTPUT);
				} else if (bit_length_temp == (NOR_TE_CNT + 1)) {
					DALI_TOGGLE_OUTPORT |= (1 << DALI_OUTPUT);
				}
			} else if (dali_send_data & (1 << (BIT_7 - dali_bit_tx))) {
				/* dali bit 1 */
				if (bit_length_temp == 1) {
					DALI_OUTPORT &= ~(1 << DALI_OUTPUT);
				} else if (bit_length_temp == (NOR_TE_CNT + 1)) {
					DALI_TOGGLE_OUTPORT |= (1 << DALI_OUTPUT);
				}
			} else {
				/* dali bit 0 */
				if (bit_length_temp == 1) {
					DALI_OUTPORT |= (1 << DALI_OUTPUT);
				} else if (bit_length_temp == (NOR_TE_CNT + 1)) {
					DALI_TOGGLE_OUTPORT |= (1 << DALI_OUTPUT);
				}
			}

			if (bit_length_temp == (2 * NOR_TE_CNT)) {
				dali_bit_tx++;
				if (dali_bit_tx > BIT_7) {
					send_status = BIT_STOP1;
					dali_bit_tx = 0;
				}

				bit_length_temp = 0;
			}
		} else {
			/* Stop bit */
			if (bit_length_temp < (4 * NOR_TE_CNT)) {
				DALI_OUTPORT |= (1 << DALI_OUTPUT);
			} else {
				/* Send complete */
				send_status = 0;
				bit_length_temp = 0;
			}
		}
		dali_slave_set_send_status_to_service(send_status);
		bit_length = bit_length_temp;
		dali_bit_index = dali_bit_tx;
	}
}
