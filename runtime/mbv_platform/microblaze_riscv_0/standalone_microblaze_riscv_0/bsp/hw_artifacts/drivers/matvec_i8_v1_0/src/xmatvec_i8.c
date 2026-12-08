// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2025.2 (64-bit)
// Tool Version Limit: 2025.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
/***************************** Include Files *********************************/
#include "xmatvec_i8.h"

/************************** Function Implementation *************************/
#ifndef __linux__
int XMatvec_i8_CfgInitialize(XMatvec_i8 *InstancePtr, XMatvec_i8_Config *ConfigPtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(ConfigPtr != NULL);

    InstancePtr->Control_BaseAddress = ConfigPtr->Control_BaseAddress;
    InstancePtr->IsReady = XIL_COMPONENT_IS_READY;

    return XST_SUCCESS;
}
#endif

void XMatvec_i8_Start(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL) & 0x80;
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL, Data | 0x01);
}

u32 XMatvec_i8_IsDone(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL);
    return (Data >> 1) & 0x1;
}

u32 XMatvec_i8_IsIdle(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL);
    return (Data >> 2) & 0x1;
}

u32 XMatvec_i8_IsReady(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL);
    // check ap_start to see if the pcore is ready for next input
    return !(Data & 0x1);
}

void XMatvec_i8_EnableAutoRestart(XMatvec_i8 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL, 0x80);
}

void XMatvec_i8_DisableAutoRestart(XMatvec_i8 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_CTRL, 0);
}

u32 XMatvec_i8_Get_return(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_AP_RETURN);
    return Data;
}
void XMatvec_i8_Set_w(XMatvec_i8 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_DATA, (u32)(Data));
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_DATA + 4, (u32)(Data >> 32));
}

u64 XMatvec_i8_Get_w(XMatvec_i8 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_DATA);
    Data += (u64)XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_DATA + 4) << 32;
    return Data;
}

void XMatvec_i8_Set_w_scale(XMatvec_i8 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA, (u32)(Data));
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA + 4, (u32)(Data >> 32));
}

u64 XMatvec_i8_Get_w_scale(XMatvec_i8 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA);
    Data += (u64)XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA + 4) << 32;
    return Data;
}

void XMatvec_i8_Set_qx(XMatvec_i8 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_QX_DATA, (u32)(Data));
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_QX_DATA + 4, (u32)(Data >> 32));
}

u64 XMatvec_i8_Get_qx(XMatvec_i8 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_QX_DATA);
    Data += (u64)XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_QX_DATA + 4) << 32;
    return Data;
}

void XMatvec_i8_Set_sx(XMatvec_i8 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_SX_DATA, (u32)(Data));
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_SX_DATA + 4, (u32)(Data >> 32));
}

u64 XMatvec_i8_Get_sx(XMatvec_i8 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_SX_DATA);
    Data += (u64)XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_SX_DATA + 4) << 32;
    return Data;
}

void XMatvec_i8_Set_y(XMatvec_i8 *InstancePtr, u64 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_Y_DATA, (u32)(Data));
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_Y_DATA + 4, (u32)(Data >> 32));
}

u64 XMatvec_i8_Get_y(XMatvec_i8 *InstancePtr) {
    u64 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_Y_DATA);
    Data += (u64)XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_Y_DATA + 4) << 32;
    return Data;
}

void XMatvec_i8_Set_d(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_D_DATA, Data);
}

u32 XMatvec_i8_Get_d(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_D_DATA);
    return Data;
}

void XMatvec_i8_Set_n(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_N_DATA, Data);
}

u32 XMatvec_i8_Get_n(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_N_DATA);
    return Data;
}

void XMatvec_i8_Set_fmt(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_FMT_DATA, Data);
}

u32 XMatvec_i8_Get_fmt(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_FMT_DATA);
    return Data;
}

void XMatvec_i8_Set_att_hs(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_HS_DATA, Data);
}

u32 XMatvec_i8_Get_att_hs(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_HS_DATA);
    return Data;
}

void XMatvec_i8_Set_att_nh(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_NH_DATA, Data);
}

u32 XMatvec_i8_Get_att_nh(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_NH_DATA);
    return Data;
}

void XMatvec_i8_Set_att_kvm(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_KVM_DATA, Data);
}

u32 XMatvec_i8_Get_att_kvm(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_KVM_DATA);
    return Data;
}

void XMatvec_i8_Set_att_scale(XMatvec_i8 *InstancePtr, u32 Data) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_SCALE_DATA, Data);
}

u32 XMatvec_i8_Get_att_scale(XMatvec_i8 *InstancePtr) {
    u32 Data;

    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Data = XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ATT_SCALE_DATA);
    return Data;
}

void XMatvec_i8_InterruptGlobalEnable(XMatvec_i8 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_GIE, 1);
}

void XMatvec_i8_InterruptGlobalDisable(XMatvec_i8 *InstancePtr) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_GIE, 0);
}

void XMatvec_i8_InterruptEnable(XMatvec_i8 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_IER);
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_IER, Register | Mask);
}

void XMatvec_i8_InterruptDisable(XMatvec_i8 *InstancePtr, u32 Mask) {
    u32 Register;

    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    Register =  XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_IER);
    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_IER, Register & (~Mask));
}

void XMatvec_i8_InterruptClear(XMatvec_i8 *InstancePtr, u32 Mask) {
    Xil_AssertVoid(InstancePtr != NULL);
    Xil_AssertVoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    XMatvec_i8_WriteReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ISR, Mask);
}

u32 XMatvec_i8_InterruptGetEnabled(XMatvec_i8 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_IER);
}

u32 XMatvec_i8_InterruptGetStatus(XMatvec_i8 *InstancePtr) {
    Xil_AssertNonvoid(InstancePtr != NULL);
    Xil_AssertNonvoid(InstancePtr->IsReady == XIL_COMPONENT_IS_READY);

    return XMatvec_i8_ReadReg(InstancePtr->Control_BaseAddress, XMATVEC_I8_CONTROL_ADDR_ISR);
}

