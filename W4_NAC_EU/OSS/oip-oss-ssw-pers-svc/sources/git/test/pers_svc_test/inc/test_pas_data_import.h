#include "persComTypes.h"
#include "test_PAS.h"

bool_t ResetImportData(PersASSelectionType_e type);
bool_t Test_import_all_app(sint_t type, void* pv);
bool_t Test_import_all_all(sint_t type, void* pv);
bool_t Test_import_all_user(sint_t type, void* pv);

extern expected_key_data_localDB_s expected_key_data_after_import_app_all[22];
extern expected_file_data_s expected_file_data_after_import_app_all[12];

extern expected_key_data_localDB_s expected_key_data_after_import_all_all[57];
extern expected_file_data_s expected_file_data_after_import_all_all[30];

extern expected_key_data_localDB_s expected_key_data_after_import_all_user[57];
extern expected_file_data_s expected_file_data_after_import_all_user[30];
