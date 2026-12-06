#ifndef CATALYST_INTERNAL_HPP
#define CATALYST_INTERNAL_HPP

#include "catalyst.hpp"
#include "catmmlib.h"

typedef CATALYST_BYTE SYSTEM_ID_FIELD;
#define SYSTEM_ID_FIELD_NAME         0x01
#define SYSTEM_ID_FIELD_VERSION      0x02
#define SYSTEM_ID_FIELD_DISTRIBUTION 0x03

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
CATALYST_RESULT system_id_prepare_output(SYSTEM_ID_FIELD field, CATALYST_NUINT length, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
CATALYST_RESULT system_id_copy(SYSTEM_ID_FIELD field, CATALYST_UTF8 value, CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
CATALYST_RESULT system_id_release(CATMMLIB_POINTERW memory, CATALYST_RESULT result, CATALYST_OPERATION_CODE operation, CATALYST_NUINT* required);

#endif
