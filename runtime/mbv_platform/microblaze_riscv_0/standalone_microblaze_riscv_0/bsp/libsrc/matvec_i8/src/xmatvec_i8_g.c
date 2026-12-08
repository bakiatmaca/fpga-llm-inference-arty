#include "xmatvec_i8.h"

XMatvec_i8_Config XMatvec_i8_ConfigTable[] __attribute__ ((section (".drvcfg_sec"))) = {

	{
		"xlnx,matvec-i8-1.0", /* compatible */
		0x44a10000 /* reg */
	},
	 {
		 NULL
	}
};