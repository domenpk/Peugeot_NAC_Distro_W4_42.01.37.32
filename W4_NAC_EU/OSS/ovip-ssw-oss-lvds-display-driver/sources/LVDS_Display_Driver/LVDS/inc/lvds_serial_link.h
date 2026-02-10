/*
 *  LVDS Driver Wave1_5: Serial Link.  Contains the configuration for LVDS serializer deserializer  and the associated GPIOs . interface
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *   Changes History:
 *   Date            Author                  Reason
 *  17.11.2015       Lavinia Dumitru         MRNEVSgp#8627: BWS Change for 2nd Display done inside lvds_ts driver
 *  20.11.2014       Andrei Zanoaga          EMI Calibration
 *  31.10.2014       Alexandru OANA          Bring PRBS on SOP2
 *  16.10.2014       Radu Ioan               PRBS_Test
 *  15.07.2013       Andrei Zanoaga          added vlow support
 *  25.03.2013       Ionut Frunza            Small bug fixes
 *  13.03.2013       Ionut Frunza            First version
 */

#ifndef LVDS_SERIAL_LINK_H
#define LVDS_SERIAL_LINK_H

#include <linux/of.h>
#include <linux/of_platform.h>

/* EMI calibration */

#define SPREAD_SPECTRUM_MASK        0b11100000
#define SPREAD_SPECTRUM_DSRL_MASK   0b11000000
#define PREEMPHASIS_MASK            0x0F
#define EQUALIZER_MASK              0x0F

#define SPREAD_SPECTRUM_AVAILABLE        0b0001
#define PREEMPHASIS_AVAILABLE            0b0010
#define EQUALIZER_AVAILABLE              0b0100
#define SPREAD_SPECTRUM_DSRL_AVAILABLE   0b1000

#define INCOMING_CALIB_SPECTRUM         (1<<7)
#define INCOMING_CALIB_PREEMP           (1<<6)
#define INCOMING_CALIB_EQUAL            (1<<5)
#define INCOMING_CALIB_SPECTRUM_DSRL    (1<<4)
#define INCOMING_CALIB                  (INCOMING_CALIB_SPECTRUM_DSRL-1)
#define INCOMING_CLR                    0b00001111

#define MAX_CABLE_EQUALIZER         0b1011
#define MAX_SPREAD_SPECTRUM         0b111
#define MAX_SPREAD_SPECTRUM_DSRL    0b11


struct LVDS_EMI_CALIB
{
unsigned char Preemphasis;
unsigned char Spread_Spectrum;
unsigned char Spread_Spectrum_Deserializer;
unsigned char Cable_Equalizer;
unsigned char DataValid;
};


/* LFLT supervision */

#define LFLT_SUPERVISION_TIME                2000   /* 2000 ms timeout */
#define LFLT_SUPERVISION_PERIOD              100    /* time[ms] between 2 consecutive LFLT samples */
#define LFLT_MAX_COUNT                       (LFLT_SUPERVISION_TIME / LFLT_SUPERVISION_PERIOD)
#define LFLT_MIN_COUNT                       0
#define SENS_MAX_COUNT                       LFLT_MAX_COUNT
#define SENS_MIN_COUNT                       LFLT_MIN_COUNT

#define SER_LINK_CONFIG_LVDS1_LFLT_PAD       (-9)      /* lvds link problems */
#define PWDN_ACTIVE                          0
#define PWDN_INACTIVE                        1
#define INTERNAL_POWER_SUPPLY                1
#define EXTERNAL_POWER_SUPPLY                0
#define ERROR                               -1
#define OK                                   0


/**
 * @par Function Description:
 * configure the serializer and deserializer devices located on the LVDS serial link
 * @param  none
 * @return 0 if the configuration succeeds and -1 otherwise
 *
 * @note: the function sleeps
 *
 */
int serial_link_config(void);


/**
 * @par Function Description:
 * initialize all the GPIOs used by the LVDS display driver
 *
 * @param  lvds_bws value
 * @return none
 *
 * @note:
 *
*/
int init_lvds_gpios(int lvds_bws);


/**
 * @par Function Description:
 * stop the supervision of the line fault LVDS
 *
 * @param  none
 * @return the counter of consecutive LFLT samples indicating LFLT in state active
 *
 * @note:
 *
*/
int lvds_lflt_stop_supervision(void);

/**
 * @par Function Description:
 * start the supervision of the line fault LVDS
 *
 * @return 0 in case of success, error code otherwise
 *
 * @note:
 *
*/
int lvds_lflt_start_supervision(void);

/**
 * @par Function Description:
 * blocking call that waits for line fault error changes(present ot absent)
 *
 * @param  none
 * @return 1 if LFLT error changed from absent to present,
 *         0 if LFLT error changed from present to absent
 *
 * @note: the function blocks the calling thread until LFLT change or until timeout
 *
*/
int lvds_wait_for_lflt_change(void);

/**
 * @par Function Description:
 * returns the line fault counter:
 * @param  none
 * @return line fault counter
 *
 * @note:
 *
*/
int get_lvds_first_lflt_counter(void);
int get_lvds_second_lflt_counter(void);


/**
 * @par Function Description:
 * set the line fault counter with pedefined value
 *
 * @param  count  in : line fault counter to be set
 * @return none
 *
 * @note:
 *
*/
void set_lvds_first_lflt_counter(int count);
void set_lvds_second_lflt_counter(int count);


/**
 * @par Function Description:
 * resets serializer & deserializer need of configuration
 *
 * @param  bool bCompleteReset do a complete reset (ser/deser) or a partial reset (deser)
 * @return none
 *
 * @note:
 *
*/


void lvds_ResetSerialLink(bool bCompleteReset);

/**
 * @brief Configure corresponding Serializer/Deseriliazer registers to start/stop PRBS test
 * @param state - START or GETRESULT or STOP command
 * @param[out] value - Number of errors after PRBS test
 * @return - OK(0) in case of success, ERROR(-1) in case of failure
 */
int PRBSActions(PRBS_TEST_STATE prbsState, uint8_t* prbsErrCount);
/**
 * @brief Configure corresponding Serializer/Deseriliazer registers to configure EMI calibration
 * @return - OK(0) in case of success, ERROR(-1) in case of failure
 */
int configureEMI_Calib(void);
int incomingEMI_calib(void);

int serial_link_printregisters(void);

/**
 * @brief lvds_cable_is_ok
 * @return - true if no LFLT error is present ( signal or power )
 */
bool lvds_cable_ok(void);


/**
 * @brief SetBWS2State:
 * set BWS for second display
 * @param in : bws2Value
 * @return - none
 */
void SetBWS2State(const unsigned int bws2Value);

/**
 * @brief lvds_get_of_property:
 * gets cofiguration data from dtb
 * @param in : struct platform_device *pdev
 * @return - 0 if succes error other wise.
 */
int lvds_get_of_property(struct platform_device *pdev);

#endif

