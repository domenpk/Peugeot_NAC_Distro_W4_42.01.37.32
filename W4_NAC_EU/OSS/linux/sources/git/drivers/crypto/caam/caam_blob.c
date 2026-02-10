#include "compat.h"
#include "intern.h"
#include "desc.h"
#include "error.h"
#include "desc_constr.h"
#include "jr.h"
#include "sm.h"
#include "linux/of.h"

#define KEY_LEN_BITS 256
#define KEY_LEN  ((KEY_LEN_BITS+7)/8)

#define BLOB_KEY_LEN (KEY_LEN+BLOB_OVERHEAD)

/* Fixed known pattern for a key modifier */
static u8 skeymod[] = {
	0x0f, 0x0e, 0x0d, 0x0c, 0x0b, 0x0a, 0x09, 0x08,
	0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00
};

// static u8  DataEncryptionKeyBlob[(BLOB_KEY_LEN)];
// module_param_array(DataEncryptionKeyBlob,charp,NULL,0444);

static u16  DataEncryptionKeyBlob[(BLOB_KEY_LEN)/sizeof(u16)];
module_param_array(DataEncryptionKeyBlob,ushort,NULL,0444);
MODULE_PARM_DESC(DataEncryptionKeyBlob,"New AES-256 Bit encryption key");

int caam_mk_blobkey(struct platform_device *pdev)
{
	struct device *ctrldev, *ksdev;
	struct caam_drv_private *ctrlpriv;
	u32 unit, units;
	int stat, rtnval = 0;
	u32 keyslot_aes256 = 0;
	static u8 clear_key_aes256[KEY_LEN]={0,0,0,0,0,0,0,0,0,0,0};
	u8 *blob = NULL;

	/* We can lose this cruft once we can get a pdev by name */
	ctrldev = &pdev->dev;
	ctrlpriv = dev_get_drvdata(ctrldev);
	if (ctrlpriv == NULL)
		return -ENODEV;
	ksdev = ctrlpriv->smdev;

	/* Now that we have the dev for the single SM instance, connect */
#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob_init() running\n");
#endif
	/* Probe to see what keystores are available to us */
	units = sm_detect_keystore_units(ksdev);
	/*
	 * MX6 bootloader stores some stuff in unit 0, so let's
	 * use 1 or above
	 */
	if (units < 2) {
		dev_err(ksdev, "caam_blob: insufficient keystore (%d) units\n",units);
		return -ENODEV;
	}
	unit = 1; /* FSL hard coded this since we always use job-ring 1 */

#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob: %d keystore units available\n", units);
#endif

	/* Initialize/Establish Keystore */
	sm_establish_keystore(ksdev, unit);	/* Initalize store in #1 */

	/* Allocate storage for blob mem */
	blob= kzalloc(BLOB_KEY_LEN, GFP_KERNEL | GFP_DMA);
	if (blob == NULL) {
		rtnval = -ENOMEM;
		dev_err(ksdev, "caam_blob: can't get blob buffers\n");
		goto freemem;
	}

#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob: all buffers allocated\n");
#endif

	/* 256 bit AES key */
	stat = sm_keystore_slot_alloc(ksdev, unit, BLOB_KEY_LEN, &keyslot_aes256);
	if (stat) {
		goto freemem;
	}
#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob: %d  byte key slot in %d\n",
		 (BLOB_KEY_LEN),keyslot_aes256);
#endif
	// Get job-ring 0 device
	// If we use a fixed input <<key>>, then
	// during a powercycle/reset the blob- should always be the same
	// ( OTP xor KEK -> (0..31)
	// ( clear_key
	stat = sm_keystore_slot_load(ksdev, unit, keyslot_aes256, clear_key_aes256, sizeof(clear_key_aes256));

	if (stat) {
#ifdef DEBUG_BLOBGEN
		dev_info(ksdev, "caam_blob: can't load 32 byte key in %d\n",
			 keyslot_aes256);
#endif
		sm_keystore_slot_dealloc(ksdev, unit, keyslot_aes256);
		goto freemem;
	}
	/* Encapsulate all keys as SM blobs */
        if (sm_keystore_slot_export(ksdev, unit, keyslot_aes256, BLACK_KEY,
                                    KEY_COVER_ECB, blob, KEY_LEN, skeymod)) {
                dev_info(ksdev, "caam_blob: can't encapsulate 256-bit key\n");
		goto freekeys;
        }
	memcpy(DataEncryptionKeyBlob,blob,BLOB_KEY_LEN);
#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob: all black keys extracted\n");
#endif

	/* Remove 8/16/32 byte keys from keystore */
freekeys:
	stat = sm_keystore_slot_dealloc(ksdev, unit, keyslot_aes256);
	if (stat)
		dev_info(ksdev, "caam_blob: can't release slot %d\n",
			 keyslot_aes256);


	/* Free resources */
freemem:
#ifdef DEBUG_BLOBGEN
	dev_info(ksdev, "caam_blob: cleaning up\n");
#endif
	kfree(blob);

	/* Disconnect from keystore and leave */
	sm_release_keystore(ksdev, unit);

	return rtnval;
}

// Module setup functions
static void __exit caam_genblob_exit(void)
{
	/* no cleanup needed */
}

static int __init caam_genblob_init(void)
{
	struct caam_drv_private *priv;
	struct platform_device *pdev;
	struct device_node *dev_node;
	struct device *ctrldev;

	/*
	 * Do of_find_compatible_node() then of_find_device_by_node()
	 * once a functional device tree is available
	 */
	dev_node = of_find_compatible_node(NULL, NULL, "fsl,sec-v4.0");
	if (!dev_node) {
		dev_node = of_find_compatible_node(NULL, NULL, "fsl,sec4.0");
		if (!dev_node)
			return -ENODEV;
	}

	pdev = of_find_device_by_node(dev_node);
	if (!pdev)
		return -ENODEV;

	ctrldev = &pdev->dev;
	priv = dev_get_drvdata(ctrldev);
	of_node_put(dev_node);

#ifdef DEBUG_BLOBGEN
	dev_info(priv->jrdev[0], "registering blob-caam\n");
#endif /* DEBUG_BLOBGEN */

	caam_mk_blobkey(pdev);

	return 0;
}

module_init(caam_genblob_init);
module_exit(caam_genblob_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("FSL CAAM Secure Memory / Keystore");
MODULE_AUTHOR("Continental Corporation");

