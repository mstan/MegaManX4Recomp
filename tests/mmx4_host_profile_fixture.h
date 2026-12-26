/* Stands in for the generated execution contract; production uses the build's. */
#include "mmx4_coop_host_profile.h"
#define PSX_EXECUTION_ENHANCED 1
#define PSX_EXECUTION_NAME "ENHANCED"
#ifdef EXPECT_EXECUTION_MISMATCH
#define PSX_EXECUTION_ID "0000000000000000000000000000000000000000000000000000000000000001"
#else
#define PSX_EXECUTION_ID MMX4_HOST_EXECUTION
#endif
