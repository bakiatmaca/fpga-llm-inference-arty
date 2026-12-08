// ==============================================================
// Vitis HLS - High-Level Synthesis from C, C++ and OpenCL v2025.2 (64-bit)
// Tool Version Limit: 2025.11
// Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
// Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
// 
// ==============================================================
// control
// 0x00 : Control signals
//        bit 0  - ap_start (Read/Write/COH)
//        bit 1  - ap_done (Read/COR)
//        bit 2  - ap_idle (Read)
//        bit 3  - ap_ready (Read/COR)
//        bit 7  - auto_restart (Read/Write)
//        bit 9  - interrupt (Read)
//        others - reserved
// 0x04 : Global Interrupt Enable Register
//        bit 0  - Global Interrupt Enable (Read/Write)
//        others - reserved
// 0x08 : IP Interrupt Enable Register (Read/Write)
//        bit 0 - enable ap_done interrupt (Read/Write)
//        bit 1 - enable ap_ready interrupt (Read/Write)
//        others - reserved
// 0x0c : IP Interrupt Status Register (Read/TOW)
//        bit 0 - ap_done (Read/TOW)
//        bit 1 - ap_ready (Read/TOW)
//        others - reserved
// 0x10 : Data signal of ap_return
//        bit 31~0 - ap_return[31:0] (Read)
// 0x18 : Data signal of w
//        bit 31~0 - w[31:0] (Read/Write)
// 0x1c : Data signal of w
//        bit 31~0 - w[63:32] (Read/Write)
// 0x20 : reserved
// 0x24 : Data signal of w_scale
//        bit 31~0 - w_scale[31:0] (Read/Write)
// 0x28 : Data signal of w_scale
//        bit 31~0 - w_scale[63:32] (Read/Write)
// 0x2c : reserved
// 0x30 : Data signal of qx
//        bit 31~0 - qx[31:0] (Read/Write)
// 0x34 : Data signal of qx
//        bit 31~0 - qx[63:32] (Read/Write)
// 0x38 : reserved
// 0x3c : Data signal of sx
//        bit 31~0 - sx[31:0] (Read/Write)
// 0x40 : Data signal of sx
//        bit 31~0 - sx[63:32] (Read/Write)
// 0x44 : reserved
// 0x48 : Data signal of y
//        bit 31~0 - y[31:0] (Read/Write)
// 0x4c : Data signal of y
//        bit 31~0 - y[63:32] (Read/Write)
// 0x50 : reserved
// 0x54 : Data signal of d
//        bit 31~0 - d[31:0] (Read/Write)
// 0x58 : reserved
// 0x5c : Data signal of n
//        bit 31~0 - n[31:0] (Read/Write)
// 0x60 : reserved
// 0x64 : Data signal of fmt
//        bit 31~0 - fmt[31:0] (Read/Write)
// 0x68 : reserved
// 0x6c : Data signal of att_hs
//        bit 31~0 - att_hs[31:0] (Read/Write)
// 0x70 : reserved
// 0x74 : Data signal of att_nh
//        bit 31~0 - att_nh[31:0] (Read/Write)
// 0x78 : reserved
// 0x7c : Data signal of att_kvm
//        bit 31~0 - att_kvm[31:0] (Read/Write)
// 0x80 : reserved
// 0x84 : Data signal of att_scale
//        bit 31~0 - att_scale[31:0] (Read/Write)
// 0x88 : reserved
// (SC = Self Clear, COR = Clear on Read, TOW = Toggle on Write, COH = Clear on Handshake)

#define XMATVEC_I8_CONTROL_ADDR_AP_CTRL        0x00
#define XMATVEC_I8_CONTROL_ADDR_GIE            0x04
#define XMATVEC_I8_CONTROL_ADDR_IER            0x08
#define XMATVEC_I8_CONTROL_ADDR_ISR            0x0c
#define XMATVEC_I8_CONTROL_ADDR_AP_RETURN      0x10
#define XMATVEC_I8_CONTROL_BITS_AP_RETURN      32
#define XMATVEC_I8_CONTROL_ADDR_W_DATA         0x18
#define XMATVEC_I8_CONTROL_BITS_W_DATA         64
#define XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA   0x24
#define XMATVEC_I8_CONTROL_BITS_W_SCALE_DATA   64
#define XMATVEC_I8_CONTROL_ADDR_QX_DATA        0x30
#define XMATVEC_I8_CONTROL_BITS_QX_DATA        64
#define XMATVEC_I8_CONTROL_ADDR_SX_DATA        0x3c
#define XMATVEC_I8_CONTROL_BITS_SX_DATA        64
#define XMATVEC_I8_CONTROL_ADDR_Y_DATA         0x48
#define XMATVEC_I8_CONTROL_BITS_Y_DATA         64
#define XMATVEC_I8_CONTROL_ADDR_D_DATA         0x54
#define XMATVEC_I8_CONTROL_BITS_D_DATA         32
#define XMATVEC_I8_CONTROL_ADDR_N_DATA         0x5c
#define XMATVEC_I8_CONTROL_BITS_N_DATA         32
#define XMATVEC_I8_CONTROL_ADDR_FMT_DATA       0x64
#define XMATVEC_I8_CONTROL_BITS_FMT_DATA       32
#define XMATVEC_I8_CONTROL_ADDR_ATT_HS_DATA    0x6c
#define XMATVEC_I8_CONTROL_BITS_ATT_HS_DATA    32
#define XMATVEC_I8_CONTROL_ADDR_ATT_NH_DATA    0x74
#define XMATVEC_I8_CONTROL_BITS_ATT_NH_DATA    32
#define XMATVEC_I8_CONTROL_ADDR_ATT_KVM_DATA   0x7c
#define XMATVEC_I8_CONTROL_BITS_ATT_KVM_DATA   32
#define XMATVEC_I8_CONTROL_ADDR_ATT_SCALE_DATA 0x84
#define XMATVEC_I8_CONTROL_BITS_ATT_SCALE_DATA 32

