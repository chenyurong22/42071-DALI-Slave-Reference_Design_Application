/**
 * \file
 *
 * \brief functions in service layer that used in main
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
#ifndef DALI_TOP_H
#define DALI_TOP_H

/**
 *  \brief Set/get data with dali slave service.
 */
void dali_slave_set_addr_to_service(uint8_t address);
void dali_slave_set_data_to_service(uint8_t data);
void dali_slave_frame_time_inc(void);
void dali_slave_set_fail_flag_to_service(uint8_t flag);
void dali_slave_set_frame_flag_to_service(bool flag);
void dali_slave_set_send_status_to_service(uint8_t status);
uint8_t dali_slave_get_send_status_from_service(void);
uint8_t dali_slave_get_send_data_from_service(void);
/**
 *  \brief Initialize dali frame state.
 */
void dali_frame_init(void);

/**
 *  \brief Process the dali frame transmission
 */
void dali_frame_process_state(void);

/**
 *  \brief Process state after power on.
 */
void dali_process_power_on(void);

/**
 *  \brief Process the interface failure state.
 */
void dali_process_interface_failure(void);

#endif /* DALI_TOP_H */
