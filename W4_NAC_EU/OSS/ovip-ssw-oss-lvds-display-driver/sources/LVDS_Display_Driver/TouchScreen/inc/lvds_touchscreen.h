/*
 *  LVDS Driver Wave1_5: input core - touch screen driver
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
 *   Date                   Author                           Reason
 *   19.05.2015             Andrei Zanoaga                   Intial Version for MT
 *   26.03.2013             Ovidiu Farauanu                  Initial check-in
 */

#ifndef LVDS_TOUCHSCREEN_H
#define LVDS_TOUCHSCREEN_H

#define COORD_NOT_AVAILABLE         0x320U
#define COORD_INVALID               0xFFFU

#define TOUCH_FINGERS 5

typedef struct _RECTANGLE {
  unsigned short x1;
  unsigned short y1;
  unsigned short x2;
  unsigned short y2;
} RECTANGLE, *PRECTANGLE;

enum {
    /**
     * lvds_touchscreen_init() failed when calling input_allocate_device().
     * See system log.
     */
    LVDS_TCH_ERR_ALLOCATE = (1),

    /**
     * lvds_touchscreen_init() failed when calling input_register_device()
     * See system log.
     */
    LVDS_TCH_ERR_REGISTER = (2),
    LVDS_TCH_ERR_UNKNOWN  = (4)
};

/**
 * Initialize the touchscreen driver module.
 *
 * @return
 *      LVDS_TCH_ERR_ALLOCATE    Failed to allocate device
 *      LVDS_TCH_ERR_REGISTER    Failed to register device
 */
int lvds_touchscreen_init(void);

/**
 * Cleanup resources used by the touchscreen driver module.
 */
void lvds_touchscreen_cleanup(void);

/**
 * Receives an input from LVDS message INFO_TACTILE. The message is decoded by
 * the touchscreen driver.
 *
 * No error is reported if anything goes wrong inside the touchscreen driver.
 *
 * @param[in] buffer
 */
void SendCoordsToKernelInputCore( const unsigned char* buffer, const unsigned char bufferSize );

/**
 * Send raw (x, y) coordinates to input core.
 *
 * @param[in] absX  Raw X coordinate to be sent to input core
 * @param[in] absY  Raw Y coordinate to be sent to input core
 */
void send_move_event( int absX, int absY );

/**
 * Send raw (x, y) coordinates to input core, together with press/release
 * event of the touch (1 finger).
 *
 * @param[in] event  Event: true=Press / false=Release
 * @param[in] absX   Raw X coordinate to be sent to input core
 * @param[in] absY   Raw Y coordinate to be sent to input core
 */
void send_native_event( bool event, int absX, int absY );

#endif /* LVDS_TOUCHSCREEN_H */


