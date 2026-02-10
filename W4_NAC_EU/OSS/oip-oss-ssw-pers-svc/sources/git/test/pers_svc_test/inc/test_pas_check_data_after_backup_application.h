#ifndef SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_APPLICATION_H
#define SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_APPLICATION_H

#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

#include "persComTypes.h"
#include "test_PAS.h"

extern expected_key_data_localDB_s expectedKeyData_shared_public_localDB_AfterBackupApplication[16] ;
extern expected_file_data_s expectedFileData_shared_public_AfterBackupApplication[10] ;

bool_t Test_DataAfterBackupCreateApplication(int ceva, void* pAltceva) ;

#ifdef __cplusplus
}
#endif /* extern "C" { */

#endif /*SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_APPLICATION_H*/
