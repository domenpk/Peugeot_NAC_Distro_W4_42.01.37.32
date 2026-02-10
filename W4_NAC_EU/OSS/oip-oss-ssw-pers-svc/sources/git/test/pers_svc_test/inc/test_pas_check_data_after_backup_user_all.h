#ifndef SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_USER_ALL_H
#define SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_USER_ALL_H

#ifdef __cplusplus
extern "C"
{
#endif  /* #ifdef __cplusplus */

#include "persComTypes.h"
#include "test_PAS.h"

extern expected_key_data_localDB_s expectedKeyData_shared_public_localDB_AfterBackupUserAll[80] ;
extern expected_file_data_s expectedFileData_shared_public_AfterBackupUserAll[50] ;

bool_t Test_DataAfterBackupCreateUserAll(int ceva, void* pAltceva) ;

#ifdef __cplusplus
}
#endif /* extern "C" { */

#endif /*SSW_TEST_PAS_CHECK_DATA_AFTER_BACKUP_USER_ALL_H*/
