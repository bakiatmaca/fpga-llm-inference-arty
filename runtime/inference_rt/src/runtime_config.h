#ifndef SLM_RUNTIME_CONFIG_H
#define SLM_RUNTIME_CONFIG_H

/* uncomment the variant definition for the model you want to use */

/* variant defination */
//#define VARIANT_ACCL_STORIES15M_LQF_QUANT

#define VARIANT_ACCL_SMOLLM2_135M_INSTRUCT_LQF_QUANT

/*
// #define VARIANT_STORIES15M_BIN
// #define VARIANT_STORIES15M_LQF
// #define VARIANT_STORIES15M_LQF_QUANT
*/

/* variant defination */

#define VERBODE_LOG 1


//------------------------------------------------------------------------

/* Variants config */
#if defined(VARIANT_STORIES15M_BIN) // stories15M.bin

#include "config/stories15m_bin.h"

#define LQF_SUPPORTED_VERSION -1 // unsupported

#elif defined(VARIANT_STORIES15M_LQF) // stories15M_v1.lqf
#include "config/stories15m_lqf.h"

#define LQF_SUPPORTED_VERSION 1

#elif defined(VARIANT_STORIES15M_LQF_QUANT) // stories15M_v2.lqf
#include "config/stories15m_lqf.h"
#define QUOTATION_SUPPORT

#define MODEL_CHAT_NO_TEMPLATE
#define LQF_SUPPORTED_VERSION 2

#elif defined(VARIANT_ACCL_STORIES15M_LQF_QUANT) // stories15M_v2.lqf
#include "config/stories15m_lqf.h"
#define QUOTATION_SUPPORT
#define HARDWARE_ACCELERATION

#define MODEL_CHAT_NO_TEMPLATE
#define LQF_SUPPORTED_VERSION 2

#else //VARIANT_ACCL_SMOLLM2_135M_INSTRUCT_LQF_QUANT // smol_e8_l8_full_v2.lqf or smol_e8_l8_latin_v2.lqf
#include "config/smollm2_135m_ins_lqf.h"
#define QUOTATION_SUPPORT 
#define HARDWARE_ACCELERATION

#define MODEL_CHATML_TEMPLATE
#define LQF_SUPPORTED_VERSION 2

#endif
/* Variant config */


#endif // SLM_RUNTIME_CONFIG_H