
#ifndef _UAPI_LINUX_I2C_API_DEVICE_ENUM_H_
#define _UAPI_LINUX_I2C_API_DEVICE_ENUM_H_

#define    DIRANA_W  		 0	/*!< DIRANA Write */
#define    DIRANA_R		 1	/*!< DIRANA Read  */
#define    DICE_W		 2	/*!< Audio Tuner Write */
#define    DICE_R 		 3	/*!< Audio Tuner Write */
#define    DICEDATA_W		 4	/*!< Data Tuner Write */
#define    DICEDATA_R		 5	/*!< Data Tuner Read */
#define    PANELKEY_W		 6	/*!< Front Panel Key Write */
#define    PANELKEY_R	 	 7	/*!< Front Panel Key Read */
#define    PANELLED_W		 8	/*!< Front Panel Led Write */
#define    PANELLED_R		 9	/*!< Front Panel Led Read */
#define    PANELMOT_W		10	/*!< Front Panel MOT Write */
#define    PANELMOT_R		11	/*!< Front Panel MOT Read */
#define    TMCTUNER_W		12	/*!< TMC Tuner Write */
#define    TMCTUNER_R		13	/*!< TMC Tuner Read */
#define    RDSDEC_W		14	/*!< RDS Decoder Write */
#define    RDSDEC_R		15	/*!< RDS Decoder Read */
#define    CDMM6_W		16	/*!< CD Drive Write */
#define    CDMM6_R		17	/*!< CD Drive Read */
#define    POWERAMP_W		18	/*!< PowerAmp Write */
#define    POWERAMP_R		19	/*!< PowerAmp Read */
#define    VIDEOIN_W		20	/*!< Video In Write */
#define    VIDEOIN_R		21	/*!< Video In Read */
#define    MOSTINIC_W		22	/*!< MOST Inic Write */
#define    MOSTINIC_R		23	/*!< MOST Inic Read */
#define    BBPROCESSOR_W	24	/*!< Baseband Processor Write */
#define    BBPROCESSOR_R	25	/*!< Baseband Processor Read */
#define    AUDIOCODEC_W		26	/*!< AudioCodec is write-only */
#define    IPODAUTH_W		27	/*!< DRM Chip Write */
#define    IPODAUTH_R		28	/*!< DRM Chip Read */
#define    ADCMAX_W		29	/*!< ADC MAX Write */
#define    ADCMAX_R		30	/*!< ADC MAX Read */
#define    PMIC_W		31	/*!< PMIC Write */
#define    PMIC_R		32	/*!< PMIC Read */
#define    RTC_W		33	/*!< Real Time Clock / Write, since V1.9.0.0 */
#define    RTC_R		34	/*!< Real Time Clock / Read, since V1.9.0.0 */
#define    IRCTL_W		35	/*!< IR control / Write, since V1.9.0.0 */
#define    IRCTL_R		36	/*!< IR control / Read, since V1.9.0.0 */
#define    TANASHIN_W		37	/*!< Tanashin drive control / Write, since V1.11.0.0 */
#define    TANASHIN_R		38	/*!< Tanashin drive control / Read, since V1.11.0.0 */
#define    HERO_W		39	/*!< HERO Write, since V1.12.0.0 */
#define    HERO_R		40	/*!< HERO Read, since V1.12.0.0  */
#define    GYRO_W		41	/*!< Gyro Write, since V1.13.0.0 */
#define    GYRO_R		42	/*!< Gyro Read, since V1.13.0.0  */
#define    NXPEVALRESET_W	43	/*!< NxP evaluation board IO expander (for reset) */
#define    NXPEVALRESET_R	44	/*!< NxP evaluation board IO expander (for reset) */
#define    MK45SCREEN_W		45      /*!< MK4.5 Screen */
#define    MK45SCREEN_R		46   	/*!< MK4.5 Screen */
#define    ACCSENSOR_W		47	/*!< Accelerometer */
#define    ACCSENSOR_R          48      /*!< Accelerometer */
#define    USBHUB_W             49      /*!< USB HUB */
#define    USBHUB_R             50      /*!< USB HUB */
#define    VIDEOIN2_W           51      /*!< Second Video In Write */
#define    VIDEOIN2_R           52      /*!< Second Video In Read */
#define    STA710_1_W		53	/*!< First STA710 */
#define    STA710_1_R           54      /*!< First STA710 */
#define    STA710_2_W           55      /*!< Second STA710 */
#define    STA710_2_R           56      /*!< Second STA710 */
#define    DABMODULE_W          57      /*!< DAB Modul write */
#define    DABMODULE_R          58      /*!< DAB Modul read */
#define    I2C_LAST_ELEMENT	59
#define    I2C_UNUSED_ELEMENT	255

#endif /* _UAPI_LINUX_I2C_API_DEVICE_ENUM_H_ */

