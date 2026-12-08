// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2025.2 (64-bit)
// Tool Version Limit: 2025.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
#ifndef __linux__

#include "xstatus.h"
#ifdef SDT
#include "xparameters.h"
#endif
#include "xmatvec_i8.h"

extern XMatvec_i8_Config XMatvec_i8_ConfigTable[];

#ifdef SDT
XMatvec_i8_Config *XMatvec_i8_LookupConfig(UINTPTR BaseAddress) {
	XMatvec_i8_Config *ConfigPtr = NULL;

	int Index;

	for (Index = (u32)0x0; XMatvec_i8_ConfigTable[Index].Name != NULL; Index++) {
		if (!BaseAddress || XMatvec_i8_ConfigTable[Index].Control_BaseAddress == BaseAddress) {
			ConfigPtr = &XMatvec_i8_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XMatvec_i8_Initialize(XMatvec_i8 *InstancePtr, UINTPTR BaseAddress) {
	XMatvec_i8_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XMatvec_i8_LookupConfig(BaseAddress);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XMatvec_i8_CfgInitialize(InstancePtr, ConfigPtr);
}
#else
XMatvec_i8_Config *XMatvec_i8_LookupConfig(u16 DeviceId) {
	XMatvec_i8_Config *ConfigPtr = NULL;

	int Index;

	for (Index = 0; Index < XPAR_XMATVEC_I8_NUM_INSTANCES; Index++) {
		if (XMatvec_i8_ConfigTable[Index].DeviceId == DeviceId) {
			ConfigPtr = &XMatvec_i8_ConfigTable[Index];
			break;
		}
	}

	return ConfigPtr;
}

int XMatvec_i8_Initialize(XMatvec_i8 *InstancePtr, u16 DeviceId) {
	XMatvec_i8_Config *ConfigPtr;

	Xil_AssertNonvoid(InstancePtr != NULL);

	ConfigPtr = XMatvec_i8_LookupConfig(DeviceId);
	if (ConfigPtr == NULL) {
		InstancePtr->IsReady = 0;
		return (XST_DEVICE_NOT_FOUND);
	}

	return XMatvec_i8_CfgInitialize(InstancePtr, ConfigPtr);
}
#endif

#endif

