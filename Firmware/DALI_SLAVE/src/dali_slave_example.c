/**
 * \file
 *
 * \brief DALI Slave Demo Application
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

/**
 * \mainpage
 *
 * \section intro Introduction
 *
 * This application demonstrates the DALI slave function. The slave communicates with 
 * DALI master and executes the commands. The commands including power control, configuration,
 * query and special commands. For details please refer to IEC62386 standards. 
 *
 * Note: highest BOD level should be set to avoid eeprom crash
 *
 * \section contactinfo Contact Information
 * For further information, visit
 * <A href="http://www.atmel.com/">Atmel</A>.\n
 */

#include "compiler.h"
#include "dali_top.h"
#include "dali_tc.h"
#include "dali_bit.h"

void system_init(void);
void param_init(void);

/*! \brief Code of main loop.
 *
 *  This function deals with dali slave protocol.
 *
 */
int main(void)
{
	cli();
	system_init();
	param_init();
	sei();
	while (1) {
		dali_process_power_on();
		dali_frame_process_state();
		dali_process_interface_failure();
	}
}

/**
 * \brief Initialize the system
 *
 * This function will initialize the clock, IO, timer0,1 and interrupt, etc
 */
void system_init(void)
{
	/* Main clock as 8MHz */
	CLKPR = 1 << CLKPCE;
	CLKPR = 0;
	/* Idle sleep */
	SMCR = (1 << SE);
	/* Power reduction */
	/* PRSPI can't be set with debugWire mode! */
	/* PRR = (1 << PRTWI) | (1 << PRTIM2) | (1 << PRSPI) | (1 << PRUSART0); */
	PRR = (1 << PRTWI) | (1 << PRTIM2) | (1 << PRUSART0);

	dali_bit_init();
	dali_tc_init();
}

/**
 * \brief Initialize the system parameters
 *
 * This function will initialize the parameters and variables
 */
void param_init(void)
{
	dali_frame_init();
}
