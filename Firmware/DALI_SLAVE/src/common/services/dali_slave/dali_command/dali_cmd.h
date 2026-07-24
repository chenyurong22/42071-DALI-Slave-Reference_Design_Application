/**
 * \file
 *
 * \brief Process dali slave commands process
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

#ifndef COMMANDS_H
#define COMMANDS_H
#include "dali_frame.h"

#define BIT0     (1 << 0)
#define BIT1     (1 << 1)
#define BIT2     (1 << 2)
#define BIT3     (1 << 3)
#define BIT4     (1 << 4)
#define BIT5     (1 << 5)
#define BIT6     (1 << 6)
#define BIT7     (1 << 7)

#define LED_MODULES          6

/* indirect ARC power control */
#define OFF                                   0
#define UP                                    1
#define DOWN                                  2
#define STEP_UP                               3
#define STEP_DOWN                             4
#define RECALL_MAX_LEVEL                      5
#define RECALL_MIN_LEVEL                      6
#define STEP_DOWN_AND_OFF                     7
#define ON_AND_STEP_UP                        8
#define ENABLE_DAPC_SEQUENCE                  9
/* 10-15 reserved */
#define GO_TO_SCENE0                          16
#define GO_TO_SCENE1                          17
#define GO_TO_SCENE2                          18
#define GO_TO_SCENE3                          19
#define GO_TO_SCENE4                          20
#define GO_TO_SCENE5                          21
#define GO_TO_SCENE6                          22
#define GO_TO_SCENE7                          23
#define GO_TO_SCENE8                          24
#define GO_TO_SCENE9                          25
#define GO_TO_SCENE10                         26
#define GO_TO_SCENE11                         27
#define GO_TO_SCENE12                         28
#define GO_TO_SCENE13                         29
#define GO_TO_SCENE14                         30
#define GO_TO_SCENE15                         31

/* Configuration commands */
#define RESET                                 32
#define STORE_ACTUAL_LEVEL_IN_THE_DTR         33
/* 34-41 reserved */
#define STORE_THE_DTR_AS_MAX_LEVEL            42
#define STORE_THE_DTR_AS_MIN_LEVEL            43
#define STORE_THE_DTR_AS_SYSTEM_FAILURE_LEVEL 44
#define STORE_THE_DTR_AS_POWER_ON_LEVEL       45
#define STORE_THE_DTR_AS_FADE_TIME            46
#define STORE_THE_DTR_AS_FADE_RATE            47
/* 48-63 reserved */
#define STORE_THE_DTR_AS_SCENE0               64
#define STORE_THE_DTR_AS_SCENE1               65
#define STORE_THE_DTR_AS_SCENE2               66
#define STORE_THE_DTR_AS_SCENE3               67
#define STORE_THE_DTR_AS_SCENE4               68
#define STORE_THE_DTR_AS_SCENE5               69
#define STORE_THE_DTR_AS_SCENE6               70
#define STORE_THE_DTR_AS_SCENE7               71
#define STORE_THE_DTR_AS_SCENE8               72
#define STORE_THE_DTR_AS_SCENE9               73
#define STORE_THE_DTR_AS_SCENE10              74
#define STORE_THE_DTR_AS_SCENE11              75
#define STORE_THE_DTR_AS_SCENE12              76
#define STORE_THE_DTR_AS_SCENE13              77
#define STORE_THE_DTR_AS_SCENE14              78
#define STORE_THE_DTR_AS_SCENE15              79

#define REMOVE_FROM_SCENE0                    80
#define REMOVE_FROM_SCENE1                    81
#define REMOVE_FROM_SCENE2                    82
#define REMOVE_FROM_SCENE3                    83
#define REMOVE_FROM_SCENE4                    84
#define REMOVE_FROM_SCENE5                    85
#define REMOVE_FROM_SCENE6                    86
#define REMOVE_FROM_SCENE7                    87
#define REMOVE_FROM_SCENE8                    88
#define REMOVE_FROM_SCENE9                    89
#define REMOVE_FROM_SCENE10                   90
#define REMOVE_FROM_SCENE11                   91
#define REMOVE_FROM_SCENE12                   92
#define REMOVE_FROM_SCENE13                   93
#define REMOVE_FROM_SCENE14                   94
#define REMOVE_FROM_SCENE15                   95

#define ADD_TO_GROUP0                         96
#define ADD_TO_GROUP1                         97
#define ADD_TO_GROUP2                         98
#define ADD_TO_GROUP3                         99
#define ADD_TO_GROUP4                         100
#define ADD_TO_GROUP5                         101
#define ADD_TO_GROUP6                         102
#define ADD_TO_GROUP7                         103
#define ADD_TO_GROUP8                         104
#define ADD_TO_GROUP9                         105
#define ADD_TO_GROUP10                        106
#define ADD_TO_GROUP11                        107
#define ADD_TO_GROUP12                        108
#define ADD_TO_GROUP13                        109
#define ADD_TO_GROUP14                        110
#define ADD_TO_GROUP15                        111

#define REMOVE_FROM_GROUP0                    112
#define REMOVE_FROM_GROUP1                    113
#define REMOVE_FROM_GROUP2                    114
#define REMOVE_FROM_GROUP3                    115
#define REMOVE_FROM_GROUP4                    116
#define REMOVE_FROM_GROUP5                    117
#define REMOVE_FROM_GROUP6                    118
#define REMOVE_FROM_GROUP7                    119
#define REMOVE_FROM_GROUP8                    120
#define REMOVE_FROM_GROUP9                    121
#define REMOVE_FROM_GROUP10                   122
#define REMOVE_FROM_GROUP11                   123
#define REMOVE_FROM_GROUP12                   124
#define REMOVE_FROM_GROUP13                   125
#define REMOVE_FROM_GROUP14                   126
#define REMOVE_FROM_GROUP15                   127

#define STORE_DTR_AS_SHORT_ADDRESS            128
#define ENABLE_WRITE_MEMORY                   129
/* 130-143 reserved */

/* Query commands */
#define QUERY_STATUS                          144
#define QUERY_CONTROL_GEAR                    145
#define QUERY_LAMP_FAILURE                    146
#define QUERY_LAMP_POWER_ON                   147
#define QUERY_LIMIT_ERROR                     148
#define QUERY_RESET_STATE                     149
#define QUERY_MISSING_SHORT_ADDRESS           150
#define QUERY_VERSION_NUMBER                  151
#define QUERY_CONTENT_DTR                     152
#define QUERY_DEVICE_TYPE                     153
#define QUERY_PHYSICAL_MINIMUM_LEVEL          154
#define QUERY_POWER_FAILURE                   155
#define QUERY_CONTENT_DTR1                    156
#define QUERY_CONTENT_DTR2                    157
/* 158-159 reserved */
/* Queries related to arc power parameter settings */
#define QUERY_ACTUAL_LEVEL                    160
#define QUERY_MAX_LEVEL                       161
#define QUERY_MIN_LEVEL                       162
#define QUERY_POWER_ON_LEVEL                  163
#define QUERY_SYSTEM_FAILURE_LEVEL            164
#define QUERY_FADE_TIME_RATE                  165
/* 166-175 reserved */
/* Queries related to system parameter settings */
#define QUERY_SCENE_LEVEL0                    176
#define QUERY_SCENE_LEVEL1                    177
#define QUERY_SCENE_LEVEL2                    178
#define QUERY_SCENE_LEVEL3                    179
#define QUERY_SCENE_LEVEL4                    180
#define QUERY_SCENE_LEVEL5                    181
#define QUERY_SCENE_LEVEL6                    182
#define QUERY_SCENE_LEVEL7                    183
#define QUERY_SCENE_LEVEL8                    184
#define QUERY_SCENE_LEVEL9                    185
#define QUERY_SCENE_LEVEL10                   186
#define QUERY_SCENE_LEVEL11                   187
#define QUERY_SCENE_LEVEL12                   188
#define QUERY_SCENE_LEVEL13                   189
#define QUERY_SCENE_LEVEL14                   190
#define QUERY_SCENE_LEVEL15                   191

#define QUERY_GROUPS_0_7                      192
#define QUERY_GROUPS_8_15                     193
#define QUERY_RANDOM_ADDRESS_H                194
#define QUERY_RANDOM_ADDRESS_M                195
#define QUERY_RANDOM_ADDRESS_L                196
#define READ_MEMORY_LOCATION                  197
/* 198-223 reserved */
/************ application extended commands ************/
#define REFERENCE_SYSTEM_POWER                224
#define ENABLE_CURRENT_PROTECTOR              225
#define DISABLE_CURRENT_PROTECTOR             226
#define SELECT_DIMMING_CURVE                  227
#define STORE_DTR_AS_FAST_FADE_TIME           228
/* 229-236 reserved */
#define QUERY_GEAR_TYPE                       237
#define QUERY_DIMMING_CURVE                   238
#define QUERY_POSSIBLE_OPERATING_MODES        239
#define QUERY_FEATURES                        240
#define QUERY_FAILURE_STATUS                  241
#define QUERY_SHORT_CIRCUIT                   242
#define QUERY_OPEN_CIRCUIT                    243
#define QUERY_LOAD_DECREASE                   244
#define QUERY_LOAD_INCREASE                   245
#define QUERY_CURRENT_PROTECTOR_ACTIVE        246
#define QUERY_THERMAL_SHUT_DOWN               247
#define QUERY_THERMAL_OVERLOAD                248
#define QUERY_REFERENCE_RUNNING               249
#define QUERY_REFERENCE_MEASUREMENT_FAILED    250
#define QUERY_CURRENT_PROTECTOR_ENABLED       251
#define QUERY_OPERATING_MODE                  252
#define QUERY_FAST_FADE_TIME                  253
#define QUERY_MIN_FAST_FADE_TIME              254
#define QUERY_EXTENDED_VERSION_NUMBER         255
/*******************************************************/

/****************** Special Commands *******************/
#define TERMINATE                     0xA1
#define DATA_TRANSFER_REGISTER        0xA3
#define INITIALISE                    0xA5
#define RANDOMISE                     0xA7
#define COMPARE                       0xA9
#define WITHDRAW                      0xAB
#define SEARCHADDRH                   0xB1
#define SEARCHADDRM                   0xB3
#define SEARCHADDRL                   0xB5
#define PROGRAM_SHORT_ADDRESS         0xB7
#define VERIFY_SHORT_ADDRESS          0xB9
#define QUERY_SHORT_ADDRESS           0xBB
#define PHYSICAL_SELECTION            0xBD
#define ENABLE_DEVICE_TYPE            0xC1
#define DATA_TRANSFER_REGISTER_1      0xC3
#define DATA_TRANSFER_REGISTER_2      0xC5
#define WRITE_MEMORY_LOCATION         0xC7
/*******************************************************/
extern uint8_t eeprom_short_address;
extern uint8_t eeprom_group_0_7;
extern uint8_t eeprom_group_8_15;

/**
 *  \brief Initialize the variables used.
 */
void dali_cmd_init(void);

/**
 *  \brief Process direct arc power control command.
 *
 *  \param level The target power level to set.
 */
void dali_cmd_direct_arc_power_control(uint8_t level);

/**
 *  \brief Process the dali common commands 1-255.
 *
 *  \param slave_info pointer to the struct of dali slave information.
 *  \param repeat_flag indicate repetition of configuration command.
 *         0: first received, 1: second received.
 *
 *  \retval RECEIVE_FIRST: first received the configuration command
 *          ANSWER_NO: not need to answer
 *          others: queried data or need to answer YES
 *
 *  \note Divide into two functions can save program space and be meaningful
 */
uint16_t dali_cmd_process_normal(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag);

/**
 *  \brief Process the dali special commands 256-349.
 *
 *  \param slave_info pointer to the struct of dali slave information.
 *  \param repeat_flag indicate repetition of configuration command.
 *         0: first received, 1: second received.
 *
 *  \retval RECEIVE_FIRST: first received the configuration command
 *          ANSWER_NO: not need to answer
 *          others: queried data or need to answer YES
 */
uint16_t dali_cmd_process_special(dali_slave_service_info_t *slave_info,
		uint8_t repeat_flag);

#endif /* COMMANDS_H */
