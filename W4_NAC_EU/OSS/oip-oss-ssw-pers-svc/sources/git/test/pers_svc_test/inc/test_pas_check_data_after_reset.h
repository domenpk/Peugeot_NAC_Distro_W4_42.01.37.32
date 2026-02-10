#ifndef SSW_TEST_PAS_CHECK_DATA_AFTER_RESET_H
#define SSW_TEST_PAS_CHECK_DATA_AFTER_RESET_H


#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

#include "persComTypes.h"
#include "test_PAS.h"

//extern const testcase_s const* pTC_testDataAfterReset;
extern expected_key_data_RCT_s expectedKeyData_shared_public_RCT_AfterReset[13] ;
extern expected_key_data_localDB_s expectedKeyData_shared_public_localDB_AfterReset[18] ;
extern expected_file_data_s expectedFileData_shared_public_AfterReset[11] ;

bool_t Test_DataAfterReset(int ceva, void* pAltceva) ;

#ifdef __cplusplus
}
#endif /* extern "C" { */

#endif /*SSW_TEST_PAS_CHECK_DATA_AFTER_RESET_H */