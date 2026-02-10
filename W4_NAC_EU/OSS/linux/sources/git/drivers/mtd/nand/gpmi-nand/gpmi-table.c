
#include <linux/kernel.h>

#include <uapi/mtd/gpmi-table.h>

 /* fixme */
#define NAND_MANUFACTURER_ID_MICRON 0x2c
#define NAND_MANUFACTURER_ID_SAMSUNG 0xec
#define NAND_FBB_DETECTION_NOT_FF 0x01

/**
  * @brief  Nand Flash Info structure containing parameters for all supported flash devices
  *
  * @note  
  */
FLASHINFO_SSW NFI[] =
{
	// Micron MT29F4G08ABADA
	{
		{"Micron"},                                            // NAND manufacturer name
		{"MT29F4G08ABADA"},                                    // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_MICRON,0xDC,0x90,0x95,0x56},      // NAND device ID (5 byte)
		2048,                                                   // NAND main area page size
		64,                                                     // NAND spare area page size
		2112,                                                   // NAND raw page size (main + spare area)
		64,                                                     // NAND amount pages per block
		4096,                                                   // NAND amount blocks per device
		2110,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		2048,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		8,                                                      // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		4,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		4,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		0,														// Available features which maybe needed for performance optimisations or other purposes later
		1,                                                      // Number of planes
		-1, // use default data setup timing
		-1, // use default data hold timing
		-1, // use default address setup timing
		-1, // use default nfc clock rate
	},

	// Micron MT29F4G08ABACA
	{
		{"Micron"},                                             // NAND manufacturer name
		{"MT29F8G08ABACA"},                                     // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_MICRON,0xd3,0x90,0xa6,0x64},      // NAND device ID (5 byte)
		4096,                                                   // NAND main area page size
		224,                                                    // NAND spare area page size
		4320,                                                   // NAND raw page size (main + spare area)
		64,                                                     // NAND amount pages per block
		4096,                                                   // NAND amount blocks per device
		4305,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		4096,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		16,                                                     // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		8,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		8,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		NAND_FEATURE_CACHEDREAD|
		NAND_FEATURE_FASTSCAN,                                  // Features
		1,                                                      // Number of planes
		-1, // use default data setup timing
		-1, // use default data hold timing
		-1, // use default address setup timing
		100000000, // use custom nfc clock rate
	},
	// MT29F16G08ABACAWP
	{
		{"Micron"},                                             // NAND manufacturer name
		{"MT29F16G08ABACA"},                                    // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_MICRON,0x48,0x00,0x26,0xa9},      // NAND device ID (5 byte)
		4096,                                                   // NAND main area page size
		224,                                                    // NAND spare area page size
		4320,                                                   // NAND raw page size (main + spare area)
		128,                                                    // NAND amount pages per block
		4096,                                                   // NAND amount blocks per device
		4305,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		4096,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		16,                                                     // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		8,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		8,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		NAND_FEATURE_CACHEDREAD|
		NAND_FEATURE_FASTSCAN|
		NAND_FEATURE_ONFI,                                      // Features
		1,                                                      // Number of planes
		-1, // use default data setup timing
		-1, // use default data hold timing
		-1, // use default address setup timing
		100000000, // use custom nfc clock rate
	},
	// MT29F16G08ABABAWP
	{
		{"Micron"},                                             // NAND manufacturer name
		{"MT29F16G08ABABA"},                                    // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_MICRON,0x48,0x00,0x26,0x89},      // NAND device ID (5 byte)
		4096,                                                   // NAND main area page size
		224,                                                    // NAND spare area page size
		4320,                                                   // NAND raw page size (main + spare area)
		128,                                                    // NAND amount pages per block
		4096,                                                   // NAND amount blocks per device
		4305,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		4096,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		16,                                                     // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		8,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		8,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		NAND_FEATURE_CACHEDREAD|
		NAND_FEATURE_FASTSCAN,                                  // Features
		1,                                                      // Number of planes
		-1, // use default data setup timing
		-1, // use default data hold timing
		-1, // use default address setup timing
		100000000, // use custom nfc clock rate
	},

	// Samsung K9K8G08U0D-SCB0
	{
		{"SAMSUNG"},                                            // NAND manufacturer name
		{"K9K8G08U0D-SCB0"},                                    // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_SAMSUNG,0xdc, 0x10, 0x95, 0x54},  // NAND device ID (5 byte)
		2048,                                                   // NAND main area page size
		64,                                                     // NAND spare area page size
		2112,                                                   // NAND raw page size (main + spare area)
		64,                                                     // NAND amount pages per block
		8192,                                                   // NAND amount blocks per device
		2110,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		2048,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		8,                                                      // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		4,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		4,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		0,                                                      // Available features which maybe needed for performance optimisations or other purposes later
		1,                                                      // Number of planes
		12, // data setup time in ns
		12, // data hold time in ns
		12, // address setup time in
		80000000, // nfc clock rate is 80 MHz
	},

	// Samsung K9K8G08U0D-SIB0
	{
		{"SAMSUNG"},                                            // NAND manufacturer name
		{"K9K8G08U0D-SIB0"},                                    // NAND device name
		5,                                                      // Amount of device ID bytes
		{NAND_MANUFACTURER_ID_SAMSUNG,0xd3, 0x51, 0x95, 0x58},  // NAND device ID (5 byte)
		2048,                                                   // NAND main area page size
		64,                                                     // NAND spare area page size
		2112,                                                   // NAND raw page size (main + spare area)
		64,                                                     // NAND amount pages per block
		8192,                                                   // NAND amount blocks per device
		2110,                                                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
		2048,                                                   // NAND Factory bad block marker offset (physical - normally first byte in spare area)
		2,                                                      // NAND amount of lifecycle bad block marker bytes
		2,                                                      // NAND amount of pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		{0,1},                                                  // NAND pages that need to be checked for the bad block marker (max entries = NAND_MAX_MARK_NUM)
		NAND_FBB_DETECTION_NOT_FF,                              // NAND manufacturer / chip specific bad block detection method
		8,                                                      // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
// TODO: check if bMaxBitFlipsForEmptyPage is referring to sub-page or complete page and set comment accordingly
		4,                                                      // Amount of allowed flipped bits in an empty page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
		4,                                                      // Amount of allowed flipped bits in a used page which will be considered ok
		1+1,                                                    // Timeout in ms for page read operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		1+1,                                                    // Timeout in ms for page program operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		10+1,                                                   // Timeout in ms for page erase operation (minimum is 1 ms + 1 ms due to unknown time of overflow)
		0,                                                      // Available features which maybe needed for performance optimisations or other purposes later
		1,                                                      // Number of planes
		12, // data setup time in ns
		12, // data hold time in ns
		12, // address setup time in
		80000000, // nfc clock rate is 80 MHz
	},
};

uint32_t NFI_size = sizeof(NFI)/sizeof(NFI[0]);
