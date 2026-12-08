// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2025.2 (64-bit)
// Tool Version Limit: 2025.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef XMATVEC_I8_H
#define XMATVEC_I8_H

#ifdef __cplusplus
extern "C" {
#endif

/***************************** Include Files *********************************/
#ifndef __linux__
#include "xil_types.h"
#include "xil_assert.h"
#include "xstatus.h"
#include "xil_io.h"
#else
#include <stdint.h>
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stddef.h>
#endif
#include "xmatvec_i8_hw.h"

/**************************** Type Definitions ******************************/
#ifdef __linux__
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#else
typedef struct {
#ifdef SDT
    char *Name;
#else
    u16 DeviceId;
#endif
    u64 Control_BaseAddress;
} XMatvec_i8_Config;
#endif

typedef struct {
    u64 Control_BaseAddress;
    u32 IsReady;
} XMatvec_i8;

typedef u32 word_type;

/***************** Macros (Inline Functions) Definitions *********************/
#ifndef __linux__
#define XMatvec_i8_WriteReg(BaseAddress, RegOffset, Data) \
    Xil_Out32((BaseAddress) + (RegOffset), (u32)(Data))
#define XMatvec_i8_ReadReg(BaseAddress, RegOffset) \
    Xil_In32((BaseAddress) + (RegOffset))
#else
#define XMatvec_i8_WriteReg(BaseAddress, RegOffset, Data) \
    *(volatile u32*)((BaseAddress) + (RegOffset)) = (u32)(Data)
#define XMatvec_i8_ReadReg(BaseAddress, RegOffset) \
    *(volatile u32*)((BaseAddress) + (RegOffset))

#define Xil_AssertVoid(expr)    assert(expr)
#define Xil_AssertNonvoid(expr) assert(expr)

#define XST_SUCCESS             0
#define XST_DEVICE_NOT_FOUND    2
#define XST_OPEN_DEVICE_FAILED  3
#define XIL_COMPONENT_IS_READY  1
#endif

/************************** Function Prototypes *****************************/
#ifndef __linux__
#ifdef SDT
int XMatvec_i8_Initialize(XMatvec_i8 *InstancePtr, UINTPTR BaseAddress);
XMatvec_i8_Config* XMatvec_i8_LookupConfig(UINTPTR BaseAddress);
#else
int XMatvec_i8_Initialize(XMatvec_i8 *InstancePtr, u16 DeviceId);
XMatvec_i8_Config* XMatvec_i8_LookupConfig(u16 DeviceId);
#endif
int XMatvec_i8_CfgInitialize(XMatvec_i8 *InstancePtr, XMatvec_i8_Config *ConfigPtr);
#else
int XMatvec_i8_Initialize(XMatvec_i8 *InstancePtr, const char* InstanceName);
int XMatvec_i8_Release(XMatvec_i8 *InstancePtr);
#endif

void XMatvec_i8_Start(XMatvec_i8 *InstancePtr);
u32 XMatvec_i8_IsDone(XMatvec_i8 *InstancePtr);
u32 XMatvec_i8_IsIdle(XMatvec_i8 *InstancePtr);
u32 XMatvec_i8_IsReady(XMatvec_i8 *InstancePtr);
void XMatvec_i8_EnableAutoRestart(XMatvec_i8 *InstancePtr);
void XMatvec_i8_DisableAutoRestart(XMatvec_i8 *InstancePtr);
u32 XMatvec_i8_Get_return(XMatvec_i8 *InstancePtr);

void XMatvec_i8_Set_w(XMatvec_i8 *InstancePtr, u64 Data);
u64 XMatvec_i8_Get_w(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_w_scale(XMatvec_i8 *InstancePtr, u64 Data);
u64 XMatvec_i8_Get_w_scale(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_qx(XMatvec_i8 *InstancePtr, u64 Data);
u64 XMatvec_i8_Get_qx(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_sx(XMatvec_i8 *InstancePtr, u64 Data);
u64 XMatvec_i8_Get_sx(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_y(XMatvec_i8 *InstancePtr, u64 Data);
u64 XMatvec_i8_Get_y(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_d(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_d(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_n(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_n(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_fmt(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_fmt(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_att_hs(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_att_hs(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_att_nh(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_att_nh(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_att_kvm(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_att_kvm(XMatvec_i8 *InstancePtr);
void XMatvec_i8_Set_att_scale(XMatvec_i8 *InstancePtr, u32 Data);
u32 XMatvec_i8_Get_att_scale(XMatvec_i8 *InstancePtr);

void XMatvec_i8_InterruptGlobalEnable(XMatvec_i8 *InstancePtr);
void XMatvec_i8_InterruptGlobalDisable(XMatvec_i8 *InstancePtr);
void XMatvec_i8_InterruptEnable(XMatvec_i8 *InstancePtr, u32 Mask);
void XMatvec_i8_InterruptDisable(XMatvec_i8 *InstancePtr, u32 Mask);
void XMatvec_i8_InterruptClear(XMatvec_i8 *InstancePtr, u32 Mask);
u32 XMatvec_i8_InterruptGetEnabled(XMatvec_i8 *InstancePtr);
u32 XMatvec_i8_InterruptGetStatus(XMatvec_i8 *InstancePtr);

#ifdef __cplusplus
}
#endif

#endif
