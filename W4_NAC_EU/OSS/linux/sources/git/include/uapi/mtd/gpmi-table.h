#ifndef GPMI_TABLE_H
#define GPMI_TABLE_H

typedef char TCHAR;
#define NAND_MAX_AMOUNT_CHARS 16
#define NAND_MAX_MARK_NUM 128

#define NAND_FEATURE_CACHEDREAD              (1<<0)
#define NAND_FEATURE_SCANLASTPAGE            (1<<1)
#define NAND_FEATURE_FASTSCAN                (1<<2)
#define NAND_FEATURE_ONFI                    (1<<3)
#define NAND_FEATURE_SHALLOW_ERASE	     (1<<4)

/**
  * @brief  SSW specific NAND info structure containing all required NAND chip parameters
  *
  * @note  
  */
typedef struct
{
	TCHAR       chManName[NAND_MAX_AMOUNT_CHARS];   // NAND manufacturer name
	TCHAR       chDevName[NAND_MAX_AMOUNT_CHARS];   // NAND device name
	uint8_t     bAmountDevIdBytes;              // Amount of device ID bytes
	uint8_t     bNandId[8];                     // NAND device ID (typically 5 bytes, but can be up to 8 bytes)
	uint16_t    wPageMainSize;                  // NAND main area page size
	uint16_t    wPageSpareSize;                 // NAND spare area page size
	uint16_t    wPageRawSize;                   // NAND raw page size (main + spare area)
	uint16_t    wPagesPerBlock;                 // NAND amount pages per block
	uint16_t    wBlocksPerDevice;               // NAND amount blocks per device
	uint16_t    wLCBBMOffset;                   // NAND Lifecycle bad block marker offset (physical - always last bytes in spare area)
	uint16_t    wFBBMOffset;                    // NAND Factory bad block marker offset (physical - normally first byte in spare area)
	uint8_t     bAmountLCBBMBytes;              // NAND amount of lifecycle bad block marker bytes
	uint8_t     bAmountFBBMPages;               // NAND amount of pages that need to be checked for the factory bad block marker (max entries = NAND_MAX_MARK_NUM)
	uint8_t     bFBBMPages[NAND_MAX_MARK_NUM];  // NAND pages that need to be checked for the factory bad block marker (max entries = NAND_MAX_MARK_NUM)
	uint8_t     bFBBMDetectionMethod;           // NAND manufacturer / chip specific bad block detection method
	//uint8_t     bBitWidth;                      // Chip data width in bits -> Just a preparation: Currently driver is only designed to support 8 bits!
	uint8_t     bEccCapability;                 // Amount of correctable ECC errors per 512B sub-page + ECC data (+ Metadata for first sub-page)
	int8_t     bMaxBitFlipsForEmptyPage;        // Amount of allowed flipped bits in an empty sub-page which will be considered as still empty (see ERASE_THRESHOLD in BCH_MODE)
	int8_t     bMaxBitFlipsForUsedPage;         // Amount of allowed flipped bits in a used page which will be considered ok
	uint32_t    dwPageReadTimeout;              // Timeout in ms for page read operation (minimum is 1 ms)
	uint32_t    dwPageProgramTimeout;           // Timeout in ms for page program operation (minimum is 1 ms)
	uint32_t    dwBlockEraseTimeout;            // Timeout in ms for page program operation (minimum is 1 ms)
	uint32_t    dwFeatures;                     // Available features which maybe needed for performance optimisations or other purposes later
	uint32_t    dwNumPlanes;                    // Number of planes
	
	/* custom timing */
	int32_t data_setup_in_ns;                  // data setup time in ns (-1 = use default)
	int32_t data_hold_in_ns;                   // data hold time in ns  (-1 = use default)
	int32_t address_setup_in_ns;               // address setup time in (-1 = use default)
	int32_t enfc_clk_rate;                     // nfc clock rate in Hz (-1 = use default)
} FLASHINFO_SSW, *PFLASHINFOEXT_SSW;

extern FLASHINFO_SSW NFI[];
extern uint32_t NFI_size;

#endif
