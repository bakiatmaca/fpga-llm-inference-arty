//Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
//Copyright 2022-2025 Advanced Micro Devices, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2025.2 (lin64) Build 6299465 Fri Nov 14 12:34:56 MST 2025
//Date        : Thu Dec  3 12:41:12 2026
//Host        : toolbx running 64-bit unknown
//Command     : generate_target system.bd
//Design      : system
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module microblaze_riscv_0_local_memory_imp_XAY26L
   (DLMB_abus,
    DLMB_addrstrobe,
    DLMB_be,
    DLMB_ce,
    DLMB_readdbus,
    DLMB_readstrobe,
    DLMB_ready,
    DLMB_ue,
    DLMB_wait,
    DLMB_writedbus,
    DLMB_writestrobe,
    ILMB_abus,
    ILMB_addrstrobe,
    ILMB_ce,
    ILMB_readdbus,
    ILMB_readstrobe,
    ILMB_ready,
    ILMB_ue,
    ILMB_wait,
    LMB_Clk,
    SYS_Rst);
  input [0:31]DLMB_abus;
  input DLMB_addrstrobe;
  input [0:3]DLMB_be;
  output DLMB_ce;
  output [0:31]DLMB_readdbus;
  input DLMB_readstrobe;
  output DLMB_ready;
  output DLMB_ue;
  output DLMB_wait;
  input [0:31]DLMB_writedbus;
  input DLMB_writestrobe;
  input [0:31]ILMB_abus;
  input ILMB_addrstrobe;
  output ILMB_ce;
  output [0:31]ILMB_readdbus;
  input ILMB_readstrobe;
  output ILMB_ready;
  output ILMB_ue;
  output ILMB_wait;
  input LMB_Clk;
  input SYS_Rst;

  wire [0:31]DLMB_abus;
  wire DLMB_addrstrobe;
  wire [0:3]DLMB_be;
  wire DLMB_ce;
  wire [0:31]DLMB_readdbus;
  wire DLMB_readstrobe;
  wire DLMB_ready;
  wire DLMB_ue;
  wire DLMB_wait;
  wire [0:31]DLMB_writedbus;
  wire DLMB_writestrobe;
  wire [0:31]ILMB_abus;
  wire ILMB_addrstrobe;
  wire ILMB_ce;
  wire [0:31]ILMB_readdbus;
  wire ILMB_readstrobe;
  wire ILMB_ready;
  wire ILMB_ue;
  wire ILMB_wait;
  wire LMB_Clk;
  wire SYS_Rst;
  wire [0:31]microblaze_riscv_0_dlmb_bus_ABUS;
  wire microblaze_riscv_0_dlmb_bus_ADDRSTROBE;
  wire [0:3]microblaze_riscv_0_dlmb_bus_BE;
  wire microblaze_riscv_0_dlmb_bus_CE;
  wire [0:31]microblaze_riscv_0_dlmb_bus_READDBUS;
  wire microblaze_riscv_0_dlmb_bus_READSTROBE;
  wire microblaze_riscv_0_dlmb_bus_READY;
  wire microblaze_riscv_0_dlmb_bus_UE;
  wire microblaze_riscv_0_dlmb_bus_WAIT;
  wire [0:31]microblaze_riscv_0_dlmb_bus_WRITEDBUS;
  wire microblaze_riscv_0_dlmb_bus_WRITESTROBE;
  wire [0:31]microblaze_riscv_0_dlmb_cntlr_ADDR;
  wire microblaze_riscv_0_dlmb_cntlr_CLK;
  wire [0:31]microblaze_riscv_0_dlmb_cntlr_DIN;
  wire [31:0]microblaze_riscv_0_dlmb_cntlr_DOUT;
  wire microblaze_riscv_0_dlmb_cntlr_EN;
  wire microblaze_riscv_0_dlmb_cntlr_RST;
  wire [0:3]microblaze_riscv_0_dlmb_cntlr_WE;
  wire [0:31]microblaze_riscv_0_ilmb_bus_ABUS;
  wire microblaze_riscv_0_ilmb_bus_ADDRSTROBE;
  wire [0:3]microblaze_riscv_0_ilmb_bus_BE;
  wire microblaze_riscv_0_ilmb_bus_CE;
  wire [0:31]microblaze_riscv_0_ilmb_bus_READDBUS;
  wire microblaze_riscv_0_ilmb_bus_READSTROBE;
  wire microblaze_riscv_0_ilmb_bus_READY;
  wire microblaze_riscv_0_ilmb_bus_UE;
  wire microblaze_riscv_0_ilmb_bus_WAIT;
  wire [0:31]microblaze_riscv_0_ilmb_bus_WRITEDBUS;
  wire microblaze_riscv_0_ilmb_bus_WRITESTROBE;
  wire [0:31]microblaze_riscv_0_ilmb_cntlr_ADDR;
  wire microblaze_riscv_0_ilmb_cntlr_CLK;
  wire [0:31]microblaze_riscv_0_ilmb_cntlr_DIN;
  wire [31:0]microblaze_riscv_0_ilmb_cntlr_DOUT;
  wire microblaze_riscv_0_ilmb_cntlr_EN;
  wire microblaze_riscv_0_ilmb_cntlr_RST;
  wire [0:3]microblaze_riscv_0_ilmb_cntlr_WE;

  (* BMM_INFO_ADDRESS_SPACE = "byte  0x00000000 32 > system microblaze_riscv_0_local_memory/lmb_bram" *) 
  (* KEEP_HIERARCHY = "YES" *) 
  system_dlmb_bram_if_cntlr_1 dlmb_bram_if_cntlr
       (.BRAM_Addr_A(microblaze_riscv_0_dlmb_cntlr_ADDR),
        .BRAM_Clk_A(microblaze_riscv_0_dlmb_cntlr_CLK),
        .BRAM_Din_A({microblaze_riscv_0_dlmb_cntlr_DOUT[31],microblaze_riscv_0_dlmb_cntlr_DOUT[30],microblaze_riscv_0_dlmb_cntlr_DOUT[29],microblaze_riscv_0_dlmb_cntlr_DOUT[28],microblaze_riscv_0_dlmb_cntlr_DOUT[27],microblaze_riscv_0_dlmb_cntlr_DOUT[26],microblaze_riscv_0_dlmb_cntlr_DOUT[25],microblaze_riscv_0_dlmb_cntlr_DOUT[24],microblaze_riscv_0_dlmb_cntlr_DOUT[23],microblaze_riscv_0_dlmb_cntlr_DOUT[22],microblaze_riscv_0_dlmb_cntlr_DOUT[21],microblaze_riscv_0_dlmb_cntlr_DOUT[20],microblaze_riscv_0_dlmb_cntlr_DOUT[19],microblaze_riscv_0_dlmb_cntlr_DOUT[18],microblaze_riscv_0_dlmb_cntlr_DOUT[17],microblaze_riscv_0_dlmb_cntlr_DOUT[16],microblaze_riscv_0_dlmb_cntlr_DOUT[15],microblaze_riscv_0_dlmb_cntlr_DOUT[14],microblaze_riscv_0_dlmb_cntlr_DOUT[13],microblaze_riscv_0_dlmb_cntlr_DOUT[12],microblaze_riscv_0_dlmb_cntlr_DOUT[11],microblaze_riscv_0_dlmb_cntlr_DOUT[10],microblaze_riscv_0_dlmb_cntlr_DOUT[9],microblaze_riscv_0_dlmb_cntlr_DOUT[8],microblaze_riscv_0_dlmb_cntlr_DOUT[7],microblaze_riscv_0_dlmb_cntlr_DOUT[6],microblaze_riscv_0_dlmb_cntlr_DOUT[5],microblaze_riscv_0_dlmb_cntlr_DOUT[4],microblaze_riscv_0_dlmb_cntlr_DOUT[3],microblaze_riscv_0_dlmb_cntlr_DOUT[2],microblaze_riscv_0_dlmb_cntlr_DOUT[1],microblaze_riscv_0_dlmb_cntlr_DOUT[0]}),
        .BRAM_Dout_A(microblaze_riscv_0_dlmb_cntlr_DIN),
        .BRAM_EN_A(microblaze_riscv_0_dlmb_cntlr_EN),
        .BRAM_Rst_A(microblaze_riscv_0_dlmb_cntlr_RST),
        .BRAM_WEN_A(microblaze_riscv_0_dlmb_cntlr_WE),
        .LMB_ABus(microblaze_riscv_0_dlmb_bus_ABUS),
        .LMB_AddrStrobe(microblaze_riscv_0_dlmb_bus_ADDRSTROBE),
        .LMB_BE(microblaze_riscv_0_dlmb_bus_BE),
        .LMB_Clk(LMB_Clk),
        .LMB_ReadStrobe(microblaze_riscv_0_dlmb_bus_READSTROBE),
        .LMB_Rst(SYS_Rst),
        .LMB_WriteDBus(microblaze_riscv_0_dlmb_bus_WRITEDBUS),
        .LMB_WriteStrobe(microblaze_riscv_0_dlmb_bus_WRITESTROBE),
        .Sl_CE(microblaze_riscv_0_dlmb_bus_CE),
        .Sl_DBus(microblaze_riscv_0_dlmb_bus_READDBUS),
        .Sl_Ready(microblaze_riscv_0_dlmb_bus_READY),
        .Sl_UE(microblaze_riscv_0_dlmb_bus_UE),
        .Sl_Wait(microblaze_riscv_0_dlmb_bus_WAIT));
  system_dlmb_v10_1 dlmb_v10
       (.LMB_ABus(microblaze_riscv_0_dlmb_bus_ABUS),
        .LMB_AddrStrobe(microblaze_riscv_0_dlmb_bus_ADDRSTROBE),
        .LMB_BE(microblaze_riscv_0_dlmb_bus_BE),
        .LMB_CE(DLMB_ce),
        .LMB_Clk(LMB_Clk),
        .LMB_ReadDBus(DLMB_readdbus),
        .LMB_ReadStrobe(microblaze_riscv_0_dlmb_bus_READSTROBE),
        .LMB_Ready(DLMB_ready),
        .LMB_UE(DLMB_ue),
        .LMB_Wait(DLMB_wait),
        .LMB_WriteDBus(microblaze_riscv_0_dlmb_bus_WRITEDBUS),
        .LMB_WriteStrobe(microblaze_riscv_0_dlmb_bus_WRITESTROBE),
        .M_ABus(DLMB_abus),
        .M_AddrStrobe(DLMB_addrstrobe),
        .M_BE(DLMB_be),
        .M_DBus(DLMB_writedbus),
        .M_ReadStrobe(DLMB_readstrobe),
        .M_WriteStrobe(DLMB_writestrobe),
        .SYS_Rst(SYS_Rst),
        .Sl_CE(microblaze_riscv_0_dlmb_bus_CE),
        .Sl_DBus(microblaze_riscv_0_dlmb_bus_READDBUS),
        .Sl_Ready(microblaze_riscv_0_dlmb_bus_READY),
        .Sl_UE(microblaze_riscv_0_dlmb_bus_UE),
        .Sl_Wait(microblaze_riscv_0_dlmb_bus_WAIT));
  system_ilmb_bram_if_cntlr_1 ilmb_bram_if_cntlr
       (.BRAM_Addr_A(microblaze_riscv_0_ilmb_cntlr_ADDR),
        .BRAM_Clk_A(microblaze_riscv_0_ilmb_cntlr_CLK),
        .BRAM_Din_A({microblaze_riscv_0_ilmb_cntlr_DOUT[31],microblaze_riscv_0_ilmb_cntlr_DOUT[30],microblaze_riscv_0_ilmb_cntlr_DOUT[29],microblaze_riscv_0_ilmb_cntlr_DOUT[28],microblaze_riscv_0_ilmb_cntlr_DOUT[27],microblaze_riscv_0_ilmb_cntlr_DOUT[26],microblaze_riscv_0_ilmb_cntlr_DOUT[25],microblaze_riscv_0_ilmb_cntlr_DOUT[24],microblaze_riscv_0_ilmb_cntlr_DOUT[23],microblaze_riscv_0_ilmb_cntlr_DOUT[22],microblaze_riscv_0_ilmb_cntlr_DOUT[21],microblaze_riscv_0_ilmb_cntlr_DOUT[20],microblaze_riscv_0_ilmb_cntlr_DOUT[19],microblaze_riscv_0_ilmb_cntlr_DOUT[18],microblaze_riscv_0_ilmb_cntlr_DOUT[17],microblaze_riscv_0_ilmb_cntlr_DOUT[16],microblaze_riscv_0_ilmb_cntlr_DOUT[15],microblaze_riscv_0_ilmb_cntlr_DOUT[14],microblaze_riscv_0_ilmb_cntlr_DOUT[13],microblaze_riscv_0_ilmb_cntlr_DOUT[12],microblaze_riscv_0_ilmb_cntlr_DOUT[11],microblaze_riscv_0_ilmb_cntlr_DOUT[10],microblaze_riscv_0_ilmb_cntlr_DOUT[9],microblaze_riscv_0_ilmb_cntlr_DOUT[8],microblaze_riscv_0_ilmb_cntlr_DOUT[7],microblaze_riscv_0_ilmb_cntlr_DOUT[6],microblaze_riscv_0_ilmb_cntlr_DOUT[5],microblaze_riscv_0_ilmb_cntlr_DOUT[4],microblaze_riscv_0_ilmb_cntlr_DOUT[3],microblaze_riscv_0_ilmb_cntlr_DOUT[2],microblaze_riscv_0_ilmb_cntlr_DOUT[1],microblaze_riscv_0_ilmb_cntlr_DOUT[0]}),
        .BRAM_Dout_A(microblaze_riscv_0_ilmb_cntlr_DIN),
        .BRAM_EN_A(microblaze_riscv_0_ilmb_cntlr_EN),
        .BRAM_Rst_A(microblaze_riscv_0_ilmb_cntlr_RST),
        .BRAM_WEN_A(microblaze_riscv_0_ilmb_cntlr_WE),
        .LMB_ABus(microblaze_riscv_0_ilmb_bus_ABUS),
        .LMB_AddrStrobe(microblaze_riscv_0_ilmb_bus_ADDRSTROBE),
        .LMB_BE(microblaze_riscv_0_ilmb_bus_BE),
        .LMB_Clk(LMB_Clk),
        .LMB_ReadStrobe(microblaze_riscv_0_ilmb_bus_READSTROBE),
        .LMB_Rst(SYS_Rst),
        .LMB_WriteDBus(microblaze_riscv_0_ilmb_bus_WRITEDBUS),
        .LMB_WriteStrobe(microblaze_riscv_0_ilmb_bus_WRITESTROBE),
        .Sl_CE(microblaze_riscv_0_ilmb_bus_CE),
        .Sl_DBus(microblaze_riscv_0_ilmb_bus_READDBUS),
        .Sl_Ready(microblaze_riscv_0_ilmb_bus_READY),
        .Sl_UE(microblaze_riscv_0_ilmb_bus_UE),
        .Sl_Wait(microblaze_riscv_0_ilmb_bus_WAIT));
  system_ilmb_v10_1 ilmb_v10
       (.LMB_ABus(microblaze_riscv_0_ilmb_bus_ABUS),
        .LMB_AddrStrobe(microblaze_riscv_0_ilmb_bus_ADDRSTROBE),
        .LMB_BE(microblaze_riscv_0_ilmb_bus_BE),
        .LMB_CE(ILMB_ce),
        .LMB_Clk(LMB_Clk),
        .LMB_ReadDBus(ILMB_readdbus),
        .LMB_ReadStrobe(microblaze_riscv_0_ilmb_bus_READSTROBE),
        .LMB_Ready(ILMB_ready),
        .LMB_UE(ILMB_ue),
        .LMB_Wait(ILMB_wait),
        .LMB_WriteDBus(microblaze_riscv_0_ilmb_bus_WRITEDBUS),
        .LMB_WriteStrobe(microblaze_riscv_0_ilmb_bus_WRITESTROBE),
        .M_ABus(ILMB_abus),
        .M_AddrStrobe(ILMB_addrstrobe),
        .M_BE({1'b0,1'b0,1'b0,1'b0}),
        .M_DBus({1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0}),
        .M_ReadStrobe(ILMB_readstrobe),
        .M_WriteStrobe(1'b0),
        .SYS_Rst(SYS_Rst),
        .Sl_CE(microblaze_riscv_0_ilmb_bus_CE),
        .Sl_DBus(microblaze_riscv_0_ilmb_bus_READDBUS),
        .Sl_Ready(microblaze_riscv_0_ilmb_bus_READY),
        .Sl_UE(microblaze_riscv_0_ilmb_bus_UE),
        .Sl_Wait(microblaze_riscv_0_ilmb_bus_WAIT));
  system_lmb_bram_1 lmb_bram
       (.addra({microblaze_riscv_0_dlmb_cntlr_ADDR[0],microblaze_riscv_0_dlmb_cntlr_ADDR[1],microblaze_riscv_0_dlmb_cntlr_ADDR[2],microblaze_riscv_0_dlmb_cntlr_ADDR[3],microblaze_riscv_0_dlmb_cntlr_ADDR[4],microblaze_riscv_0_dlmb_cntlr_ADDR[5],microblaze_riscv_0_dlmb_cntlr_ADDR[6],microblaze_riscv_0_dlmb_cntlr_ADDR[7],microblaze_riscv_0_dlmb_cntlr_ADDR[8],microblaze_riscv_0_dlmb_cntlr_ADDR[9],microblaze_riscv_0_dlmb_cntlr_ADDR[10],microblaze_riscv_0_dlmb_cntlr_ADDR[11],microblaze_riscv_0_dlmb_cntlr_ADDR[12],microblaze_riscv_0_dlmb_cntlr_ADDR[13],microblaze_riscv_0_dlmb_cntlr_ADDR[14],microblaze_riscv_0_dlmb_cntlr_ADDR[15],microblaze_riscv_0_dlmb_cntlr_ADDR[16],microblaze_riscv_0_dlmb_cntlr_ADDR[17],microblaze_riscv_0_dlmb_cntlr_ADDR[18],microblaze_riscv_0_dlmb_cntlr_ADDR[19],microblaze_riscv_0_dlmb_cntlr_ADDR[20],microblaze_riscv_0_dlmb_cntlr_ADDR[21],microblaze_riscv_0_dlmb_cntlr_ADDR[22],microblaze_riscv_0_dlmb_cntlr_ADDR[23],microblaze_riscv_0_dlmb_cntlr_ADDR[24],microblaze_riscv_0_dlmb_cntlr_ADDR[25],microblaze_riscv_0_dlmb_cntlr_ADDR[26],microblaze_riscv_0_dlmb_cntlr_ADDR[27],microblaze_riscv_0_dlmb_cntlr_ADDR[28],microblaze_riscv_0_dlmb_cntlr_ADDR[29],microblaze_riscv_0_dlmb_cntlr_ADDR[30],microblaze_riscv_0_dlmb_cntlr_ADDR[31]}),
        .addrb({microblaze_riscv_0_ilmb_cntlr_ADDR[0],microblaze_riscv_0_ilmb_cntlr_ADDR[1],microblaze_riscv_0_ilmb_cntlr_ADDR[2],microblaze_riscv_0_ilmb_cntlr_ADDR[3],microblaze_riscv_0_ilmb_cntlr_ADDR[4],microblaze_riscv_0_ilmb_cntlr_ADDR[5],microblaze_riscv_0_ilmb_cntlr_ADDR[6],microblaze_riscv_0_ilmb_cntlr_ADDR[7],microblaze_riscv_0_ilmb_cntlr_ADDR[8],microblaze_riscv_0_ilmb_cntlr_ADDR[9],microblaze_riscv_0_ilmb_cntlr_ADDR[10],microblaze_riscv_0_ilmb_cntlr_ADDR[11],microblaze_riscv_0_ilmb_cntlr_ADDR[12],microblaze_riscv_0_ilmb_cntlr_ADDR[13],microblaze_riscv_0_ilmb_cntlr_ADDR[14],microblaze_riscv_0_ilmb_cntlr_ADDR[15],microblaze_riscv_0_ilmb_cntlr_ADDR[16],microblaze_riscv_0_ilmb_cntlr_ADDR[17],microblaze_riscv_0_ilmb_cntlr_ADDR[18],microblaze_riscv_0_ilmb_cntlr_ADDR[19],microblaze_riscv_0_ilmb_cntlr_ADDR[20],microblaze_riscv_0_ilmb_cntlr_ADDR[21],microblaze_riscv_0_ilmb_cntlr_ADDR[22],microblaze_riscv_0_ilmb_cntlr_ADDR[23],microblaze_riscv_0_ilmb_cntlr_ADDR[24],microblaze_riscv_0_ilmb_cntlr_ADDR[25],microblaze_riscv_0_ilmb_cntlr_ADDR[26],microblaze_riscv_0_ilmb_cntlr_ADDR[27],microblaze_riscv_0_ilmb_cntlr_ADDR[28],microblaze_riscv_0_ilmb_cntlr_ADDR[29],microblaze_riscv_0_ilmb_cntlr_ADDR[30],microblaze_riscv_0_ilmb_cntlr_ADDR[31]}),
        .clka(microblaze_riscv_0_dlmb_cntlr_CLK),
        .clkb(microblaze_riscv_0_ilmb_cntlr_CLK),
        .dina({microblaze_riscv_0_dlmb_cntlr_DIN[0],microblaze_riscv_0_dlmb_cntlr_DIN[1],microblaze_riscv_0_dlmb_cntlr_DIN[2],microblaze_riscv_0_dlmb_cntlr_DIN[3],microblaze_riscv_0_dlmb_cntlr_DIN[4],microblaze_riscv_0_dlmb_cntlr_DIN[5],microblaze_riscv_0_dlmb_cntlr_DIN[6],microblaze_riscv_0_dlmb_cntlr_DIN[7],microblaze_riscv_0_dlmb_cntlr_DIN[8],microblaze_riscv_0_dlmb_cntlr_DIN[9],microblaze_riscv_0_dlmb_cntlr_DIN[10],microblaze_riscv_0_dlmb_cntlr_DIN[11],microblaze_riscv_0_dlmb_cntlr_DIN[12],microblaze_riscv_0_dlmb_cntlr_DIN[13],microblaze_riscv_0_dlmb_cntlr_DIN[14],microblaze_riscv_0_dlmb_cntlr_DIN[15],microblaze_riscv_0_dlmb_cntlr_DIN[16],microblaze_riscv_0_dlmb_cntlr_DIN[17],microblaze_riscv_0_dlmb_cntlr_DIN[18],microblaze_riscv_0_dlmb_cntlr_DIN[19],microblaze_riscv_0_dlmb_cntlr_DIN[20],microblaze_riscv_0_dlmb_cntlr_DIN[21],microblaze_riscv_0_dlmb_cntlr_DIN[22],microblaze_riscv_0_dlmb_cntlr_DIN[23],microblaze_riscv_0_dlmb_cntlr_DIN[24],microblaze_riscv_0_dlmb_cntlr_DIN[25],microblaze_riscv_0_dlmb_cntlr_DIN[26],microblaze_riscv_0_dlmb_cntlr_DIN[27],microblaze_riscv_0_dlmb_cntlr_DIN[28],microblaze_riscv_0_dlmb_cntlr_DIN[29],microblaze_riscv_0_dlmb_cntlr_DIN[30],microblaze_riscv_0_dlmb_cntlr_DIN[31]}),
        .dinb({microblaze_riscv_0_ilmb_cntlr_DIN[0],microblaze_riscv_0_ilmb_cntlr_DIN[1],microblaze_riscv_0_ilmb_cntlr_DIN[2],microblaze_riscv_0_ilmb_cntlr_DIN[3],microblaze_riscv_0_ilmb_cntlr_DIN[4],microblaze_riscv_0_ilmb_cntlr_DIN[5],microblaze_riscv_0_ilmb_cntlr_DIN[6],microblaze_riscv_0_ilmb_cntlr_DIN[7],microblaze_riscv_0_ilmb_cntlr_DIN[8],microblaze_riscv_0_ilmb_cntlr_DIN[9],microblaze_riscv_0_ilmb_cntlr_DIN[10],microblaze_riscv_0_ilmb_cntlr_DIN[11],microblaze_riscv_0_ilmb_cntlr_DIN[12],microblaze_riscv_0_ilmb_cntlr_DIN[13],microblaze_riscv_0_ilmb_cntlr_DIN[14],microblaze_riscv_0_ilmb_cntlr_DIN[15],microblaze_riscv_0_ilmb_cntlr_DIN[16],microblaze_riscv_0_ilmb_cntlr_DIN[17],microblaze_riscv_0_ilmb_cntlr_DIN[18],microblaze_riscv_0_ilmb_cntlr_DIN[19],microblaze_riscv_0_ilmb_cntlr_DIN[20],microblaze_riscv_0_ilmb_cntlr_DIN[21],microblaze_riscv_0_ilmb_cntlr_DIN[22],microblaze_riscv_0_ilmb_cntlr_DIN[23],microblaze_riscv_0_ilmb_cntlr_DIN[24],microblaze_riscv_0_ilmb_cntlr_DIN[25],microblaze_riscv_0_ilmb_cntlr_DIN[26],microblaze_riscv_0_ilmb_cntlr_DIN[27],microblaze_riscv_0_ilmb_cntlr_DIN[28],microblaze_riscv_0_ilmb_cntlr_DIN[29],microblaze_riscv_0_ilmb_cntlr_DIN[30],microblaze_riscv_0_ilmb_cntlr_DIN[31]}),
        .douta(microblaze_riscv_0_dlmb_cntlr_DOUT),
        .doutb(microblaze_riscv_0_ilmb_cntlr_DOUT),
        .ena(microblaze_riscv_0_dlmb_cntlr_EN),
        .enb(microblaze_riscv_0_ilmb_cntlr_EN),
        .rsta(microblaze_riscv_0_dlmb_cntlr_RST),
        .rstb(microblaze_riscv_0_ilmb_cntlr_RST),
        .wea({microblaze_riscv_0_dlmb_cntlr_WE[0],microblaze_riscv_0_dlmb_cntlr_WE[1],microblaze_riscv_0_dlmb_cntlr_WE[2],microblaze_riscv_0_dlmb_cntlr_WE[3]}),
        .web({microblaze_riscv_0_ilmb_cntlr_WE[0],microblaze_riscv_0_ilmb_cntlr_WE[1],microblaze_riscv_0_ilmb_cntlr_WE[2],microblaze_riscv_0_ilmb_cntlr_WE[3]}));
endmodule

(* CORE_GENERATION_INFO = "system,IP_Integrator,{x_ipVendor=xilinx.com,x_ipLibrary=BlockDiagram,x_ipName=system,x_ipVersion=1.00.a,x_ipLanguage=VERILOG,numBlks=17,numReposBlks=16,numNonXlnxBlks=0,numHierBlks=1,maxHierDepth=1,numSysgenBlks=0,numHlsBlks=1,numHdlrefBlks=0,numPkgbdBlks=0,bdsource=USER,da_axi4_cnt=7,da_board_cnt=7,da_microblaze_riscv_cnt=2,synth_mode=Hierarchical}" *) (* HW_HANDOFF = "system.hwdef" *) 
module system
   (ddr3_sdram_addr,
    ddr3_sdram_ba,
    ddr3_sdram_cas_n,
    ddr3_sdram_ck_n,
    ddr3_sdram_ck_p,
    ddr3_sdram_cke,
    ddr3_sdram_cs_n,
    ddr3_sdram_dm,
    ddr3_sdram_dq,
    ddr3_sdram_dqs_n,
    ddr3_sdram_dqs_p,
    ddr3_sdram_odt,
    ddr3_sdram_ras_n,
    ddr3_sdram_reset_n,
    ddr3_sdram_we_n,
    eth_mdio_mdc_mdc,
    eth_mdio_mdc_mdio_i,
    eth_mdio_mdc_mdio_o,
    eth_mdio_mdc_mdio_t,
    eth_mii_col,
    eth_mii_crs,
    eth_mii_rst_n,
    eth_mii_rx_clk,
    eth_mii_rx_dv,
    eth_mii_rx_er,
    eth_mii_rxd,
    eth_mii_tx_clk,
    eth_mii_tx_en,
    eth_mii_txd,
    eth_ref_clk,
    reset,
    sys_clock,
    usb_uart_rxd,
    usb_uart_txd);
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram ADDR" *) (* X_INTERFACE_MODE = "Master" *) (* X_INTERFACE_PARAMETER = "XIL_INTERFACENAME ddr3_sdram, AXI_ARBITRATION_SCHEME TDM, BURST_LENGTH 8, CAN_DEBUG false, CAS_LATENCY 11, CAS_WRITE_LATENCY 11, CS_ENABLED true, DATA_MASK_ENABLED true, DATA_WIDTH 8, MEMORY_TYPE COMPONENTS, MEM_ADDR_MAP ROW_COLUMN_BANK, SLOT Single, TIMEPERIOD_PS 1250" *) output [13:0]ddr3_sdram_addr;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram BA" *) output [2:0]ddr3_sdram_ba;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram CAS_N" *) output ddr3_sdram_cas_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram CK_N" *) output [0:0]ddr3_sdram_ck_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram CK_P" *) output [0:0]ddr3_sdram_ck_p;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram CKE" *) output [0:0]ddr3_sdram_cke;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram CS_N" *) output [0:0]ddr3_sdram_cs_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram DM" *) output [1:0]ddr3_sdram_dm;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram DQ" *) inout [15:0]ddr3_sdram_dq;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram DQS_N" *) inout [1:0]ddr3_sdram_dqs_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram DQS_P" *) inout [1:0]ddr3_sdram_dqs_p;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram ODT" *) output [0:0]ddr3_sdram_odt;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram RAS_N" *) output ddr3_sdram_ras_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram RESET_N" *) output ddr3_sdram_reset_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:ddrx:1.0 ddr3_sdram WE_N" *) output ddr3_sdram_we_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mdio:1.0 eth_mdio_mdc MDC" *) (* X_INTERFACE_MODE = "Master" *) (* X_INTERFACE_PARAMETER = "XIL_INTERFACENAME eth_mdio_mdc, CAN_DEBUG false" *) output eth_mdio_mdc_mdc;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mdio:1.0 eth_mdio_mdc MDIO_I" *) input eth_mdio_mdc_mdio_i;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mdio:1.0 eth_mdio_mdc MDIO_O" *) output eth_mdio_mdc_mdio_o;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mdio:1.0 eth_mdio_mdc MDIO_T" *) output eth_mdio_mdc_mdio_t;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii COL" *) (* X_INTERFACE_MODE = "Master" *) input eth_mii_col;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii CRS" *) input eth_mii_crs;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii RST_N" *) output eth_mii_rst_n;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii RX_CLK" *) input eth_mii_rx_clk;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii RX_DV" *) input eth_mii_rx_dv;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii RX_ER" *) input eth_mii_rx_er;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii RXD" *) input [3:0]eth_mii_rxd;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii TX_CLK" *) input eth_mii_tx_clk;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii TX_EN" *) output eth_mii_tx_en;
  (* X_INTERFACE_INFO = "xilinx.com:interface:mii:1.0 eth_mii TXD" *) output [3:0]eth_mii_txd;
  (* X_INTERFACE_INFO = "xilinx.com:signal:clock:1.0 CLK.ETH_REF_CLK CLK" *) (* X_INTERFACE_PARAMETER = "XIL_INTERFACENAME CLK.ETH_REF_CLK, CLK_DOMAIN /clk_wiz_0_clk_out1, FREQ_HZ 25000000, FREQ_TOLERANCE_HZ 0, INSERT_VIP 0, PHASE 0.0" *) output eth_ref_clk;
  (* X_INTERFACE_INFO = "xilinx.com:signal:reset:1.0 RST.RESET RST" *) (* X_INTERFACE_PARAMETER = "XIL_INTERFACENAME RST.RESET, INSERT_VIP 0, POLARITY ACTIVE_LOW" *) input reset;
  (* X_INTERFACE_INFO = "xilinx.com:signal:clock:1.0 CLK.SYS_CLOCK CLK" *) (* X_INTERFACE_PARAMETER = "XIL_INTERFACENAME CLK.SYS_CLOCK, CLK_DOMAIN system_sys_clock, FREQ_HZ 100000000, FREQ_TOLERANCE_HZ 0, INSERT_VIP 0, PHASE 0.0" *) input sys_clock;
  (* X_INTERFACE_INFO = "xilinx.com:interface:uart:1.0 usb_uart RxD" *) (* X_INTERFACE_MODE = "Master" *) input usb_uart_rxd;
  (* X_INTERFACE_INFO = "xilinx.com:interface:uart:1.0 usb_uart TxD" *) output usb_uart_txd;

  wire clk_wiz_0_clk_out2;
  wire clk_wiz_0_clk_out3;
  wire clk_wiz_0_locked;
  wire [13:0]ddr3_sdram_addr;
  wire [2:0]ddr3_sdram_ba;
  wire ddr3_sdram_cas_n;
  wire [0:0]ddr3_sdram_ck_n;
  wire [0:0]ddr3_sdram_ck_p;
  wire [0:0]ddr3_sdram_cke;
  wire [0:0]ddr3_sdram_cs_n;
  wire [1:0]ddr3_sdram_dm;
  wire [15:0]ddr3_sdram_dq;
  wire [1:0]ddr3_sdram_dqs_n;
  wire [1:0]ddr3_sdram_dqs_p;
  wire [0:0]ddr3_sdram_odt;
  wire ddr3_sdram_ras_n;
  wire ddr3_sdram_reset_n;
  wire ddr3_sdram_we_n;
  wire eth_mdio_mdc_mdc;
  wire eth_mdio_mdc_mdio_i;
  wire eth_mdio_mdc_mdio_o;
  wire eth_mdio_mdc_mdio_t;
  wire eth_mii_col;
  wire eth_mii_crs;
  wire eth_mii_rst_n;
  wire eth_mii_rx_clk;
  wire eth_mii_rx_dv;
  wire eth_mii_rx_er;
  wire [3:0]eth_mii_rxd;
  wire eth_mii_tx_clk;
  wire eth_mii_tx_en;
  wire [3:0]eth_mii_txd;
  wire eth_ref_clk;
  wire [63:0]matvec_i8_0_m_axi_gmem_ARADDR;
  wire [1:0]matvec_i8_0_m_axi_gmem_ARBURST;
  wire [3:0]matvec_i8_0_m_axi_gmem_ARCACHE;
  wire [0:0]matvec_i8_0_m_axi_gmem_ARID;
  wire [7:0]matvec_i8_0_m_axi_gmem_ARLEN;
  wire [1:0]matvec_i8_0_m_axi_gmem_ARLOCK;
  wire [2:0]matvec_i8_0_m_axi_gmem_ARPROT;
  wire [3:0]matvec_i8_0_m_axi_gmem_ARQOS;
  wire matvec_i8_0_m_axi_gmem_ARREADY;
  wire [2:0]matvec_i8_0_m_axi_gmem_ARSIZE;
  wire matvec_i8_0_m_axi_gmem_ARVALID;
  wire [63:0]matvec_i8_0_m_axi_gmem_AWADDR;
  wire [1:0]matvec_i8_0_m_axi_gmem_AWBURST;
  wire [3:0]matvec_i8_0_m_axi_gmem_AWCACHE;
  wire [0:0]matvec_i8_0_m_axi_gmem_AWID;
  wire [7:0]matvec_i8_0_m_axi_gmem_AWLEN;
  wire [1:0]matvec_i8_0_m_axi_gmem_AWLOCK;
  wire [2:0]matvec_i8_0_m_axi_gmem_AWPROT;
  wire [3:0]matvec_i8_0_m_axi_gmem_AWQOS;
  wire matvec_i8_0_m_axi_gmem_AWREADY;
  wire [2:0]matvec_i8_0_m_axi_gmem_AWSIZE;
  wire matvec_i8_0_m_axi_gmem_AWVALID;
  wire [0:0]matvec_i8_0_m_axi_gmem_BID;
  wire matvec_i8_0_m_axi_gmem_BREADY;
  wire [1:0]matvec_i8_0_m_axi_gmem_BRESP;
  wire matvec_i8_0_m_axi_gmem_BVALID;
  wire [127:0]matvec_i8_0_m_axi_gmem_RDATA;
  wire [0:0]matvec_i8_0_m_axi_gmem_RID;
  wire matvec_i8_0_m_axi_gmem_RLAST;
  wire matvec_i8_0_m_axi_gmem_RREADY;
  wire [1:0]matvec_i8_0_m_axi_gmem_RRESP;
  wire matvec_i8_0_m_axi_gmem_RVALID;
  wire [127:0]matvec_i8_0_m_axi_gmem_WDATA;
  wire matvec_i8_0_m_axi_gmem_WLAST;
  wire matvec_i8_0_m_axi_gmem_WREADY;
  wire [15:0]matvec_i8_0_m_axi_gmem_WSTRB;
  wire matvec_i8_0_m_axi_gmem_WVALID;
  wire mdm_1_debug_sys_rst;
  wire microblaze_riscv_0_Clk;
  wire [31:0]microblaze_riscv_0_M_AXI_DC_ARADDR;
  wire [1:0]microblaze_riscv_0_M_AXI_DC_ARBURST;
  wire [3:0]microblaze_riscv_0_M_AXI_DC_ARCACHE;
  wire [7:0]microblaze_riscv_0_M_AXI_DC_ARLEN;
  wire microblaze_riscv_0_M_AXI_DC_ARLOCK;
  wire [2:0]microblaze_riscv_0_M_AXI_DC_ARPROT;
  wire [3:0]microblaze_riscv_0_M_AXI_DC_ARQOS;
  wire microblaze_riscv_0_M_AXI_DC_ARREADY;
  wire [2:0]microblaze_riscv_0_M_AXI_DC_ARSIZE;
  wire microblaze_riscv_0_M_AXI_DC_ARVALID;
  wire [31:0]microblaze_riscv_0_M_AXI_DC_AWADDR;
  wire [1:0]microblaze_riscv_0_M_AXI_DC_AWBURST;
  wire [3:0]microblaze_riscv_0_M_AXI_DC_AWCACHE;
  wire [7:0]microblaze_riscv_0_M_AXI_DC_AWLEN;
  wire microblaze_riscv_0_M_AXI_DC_AWLOCK;
  wire [2:0]microblaze_riscv_0_M_AXI_DC_AWPROT;
  wire [3:0]microblaze_riscv_0_M_AXI_DC_AWQOS;
  wire microblaze_riscv_0_M_AXI_DC_AWREADY;
  wire [2:0]microblaze_riscv_0_M_AXI_DC_AWSIZE;
  wire microblaze_riscv_0_M_AXI_DC_AWVALID;
  wire microblaze_riscv_0_M_AXI_DC_BREADY;
  wire [1:0]microblaze_riscv_0_M_AXI_DC_BRESP;
  wire microblaze_riscv_0_M_AXI_DC_BVALID;
  wire [31:0]microblaze_riscv_0_M_AXI_DC_RDATA;
  wire microblaze_riscv_0_M_AXI_DC_RLAST;
  wire microblaze_riscv_0_M_AXI_DC_RREADY;
  wire [1:0]microblaze_riscv_0_M_AXI_DC_RRESP;
  wire microblaze_riscv_0_M_AXI_DC_RVALID;
  wire [31:0]microblaze_riscv_0_M_AXI_DC_WDATA;
  wire microblaze_riscv_0_M_AXI_DC_WLAST;
  wire microblaze_riscv_0_M_AXI_DC_WREADY;
  wire [3:0]microblaze_riscv_0_M_AXI_DC_WSTRB;
  wire microblaze_riscv_0_M_AXI_DC_WVALID;
  wire [31:0]microblaze_riscv_0_M_AXI_IC_ARADDR;
  wire [1:0]microblaze_riscv_0_M_AXI_IC_ARBURST;
  wire [3:0]microblaze_riscv_0_M_AXI_IC_ARCACHE;
  wire [7:0]microblaze_riscv_0_M_AXI_IC_ARLEN;
  wire microblaze_riscv_0_M_AXI_IC_ARLOCK;
  wire [2:0]microblaze_riscv_0_M_AXI_IC_ARPROT;
  wire [3:0]microblaze_riscv_0_M_AXI_IC_ARQOS;
  wire microblaze_riscv_0_M_AXI_IC_ARREADY;
  wire [2:0]microblaze_riscv_0_M_AXI_IC_ARSIZE;
  wire microblaze_riscv_0_M_AXI_IC_ARVALID;
  wire [31:0]microblaze_riscv_0_M_AXI_IC_RDATA;
  wire microblaze_riscv_0_M_AXI_IC_RLAST;
  wire microblaze_riscv_0_M_AXI_IC_RREADY;
  wire [1:0]microblaze_riscv_0_M_AXI_IC_RRESP;
  wire microblaze_riscv_0_M_AXI_IC_RVALID;
  wire [31:0]microblaze_riscv_0_axi_dp_ARADDR;
  wire [2:0]microblaze_riscv_0_axi_dp_ARPROT;
  wire microblaze_riscv_0_axi_dp_ARREADY;
  wire microblaze_riscv_0_axi_dp_ARVALID;
  wire [31:0]microblaze_riscv_0_axi_dp_AWADDR;
  wire [2:0]microblaze_riscv_0_axi_dp_AWPROT;
  wire microblaze_riscv_0_axi_dp_AWREADY;
  wire microblaze_riscv_0_axi_dp_AWVALID;
  wire microblaze_riscv_0_axi_dp_BREADY;
  wire [1:0]microblaze_riscv_0_axi_dp_BRESP;
  wire microblaze_riscv_0_axi_dp_BVALID;
  wire [31:0]microblaze_riscv_0_axi_dp_RDATA;
  wire microblaze_riscv_0_axi_dp_RREADY;
  wire [1:0]microblaze_riscv_0_axi_dp_RRESP;
  wire microblaze_riscv_0_axi_dp_RVALID;
  wire [31:0]microblaze_riscv_0_axi_dp_WDATA;
  wire microblaze_riscv_0_axi_dp_WREADY;
  wire [3:0]microblaze_riscv_0_axi_dp_WSTRB;
  wire microblaze_riscv_0_axi_dp_WVALID;
  wire [3:0]microblaze_riscv_0_axi_periph_M01_AXI_ARADDR;
  wire microblaze_riscv_0_axi_periph_M01_AXI_ARREADY;
  wire microblaze_riscv_0_axi_periph_M01_AXI_ARVALID;
  wire [3:0]microblaze_riscv_0_axi_periph_M01_AXI_AWADDR;
  wire microblaze_riscv_0_axi_periph_M01_AXI_AWREADY;
  wire microblaze_riscv_0_axi_periph_M01_AXI_AWVALID;
  wire microblaze_riscv_0_axi_periph_M01_AXI_BREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M01_AXI_BRESP;
  wire microblaze_riscv_0_axi_periph_M01_AXI_BVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M01_AXI_RDATA;
  wire microblaze_riscv_0_axi_periph_M01_AXI_RREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M01_AXI_RRESP;
  wire microblaze_riscv_0_axi_periph_M01_AXI_RVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M01_AXI_WDATA;
  wire microblaze_riscv_0_axi_periph_M01_AXI_WREADY;
  wire [3:0]microblaze_riscv_0_axi_periph_M01_AXI_WSTRB;
  wire microblaze_riscv_0_axi_periph_M01_AXI_WVALID;
  wire [27:0]microblaze_riscv_0_axi_periph_M02_AXI_ARADDR;
  wire [1:0]microblaze_riscv_0_axi_periph_M02_AXI_ARBURST;
  wire [3:0]microblaze_riscv_0_axi_periph_M02_AXI_ARCACHE;
  wire [7:0]microblaze_riscv_0_axi_periph_M02_AXI_ARLEN;
  wire [0:0]microblaze_riscv_0_axi_periph_M02_AXI_ARLOCK;
  wire [2:0]microblaze_riscv_0_axi_periph_M02_AXI_ARPROT;
  wire [3:0]microblaze_riscv_0_axi_periph_M02_AXI_ARQOS;
  wire microblaze_riscv_0_axi_periph_M02_AXI_ARREADY;
  wire [2:0]microblaze_riscv_0_axi_periph_M02_AXI_ARSIZE;
  wire microblaze_riscv_0_axi_periph_M02_AXI_ARVALID;
  wire [27:0]microblaze_riscv_0_axi_periph_M02_AXI_AWADDR;
  wire [1:0]microblaze_riscv_0_axi_periph_M02_AXI_AWBURST;
  wire [3:0]microblaze_riscv_0_axi_periph_M02_AXI_AWCACHE;
  wire [7:0]microblaze_riscv_0_axi_periph_M02_AXI_AWLEN;
  wire [0:0]microblaze_riscv_0_axi_periph_M02_AXI_AWLOCK;
  wire [2:0]microblaze_riscv_0_axi_periph_M02_AXI_AWPROT;
  wire [3:0]microblaze_riscv_0_axi_periph_M02_AXI_AWQOS;
  wire microblaze_riscv_0_axi_periph_M02_AXI_AWREADY;
  wire [2:0]microblaze_riscv_0_axi_periph_M02_AXI_AWSIZE;
  wire microblaze_riscv_0_axi_periph_M02_AXI_AWVALID;
  wire microblaze_riscv_0_axi_periph_M02_AXI_BREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M02_AXI_BRESP;
  wire microblaze_riscv_0_axi_periph_M02_AXI_BVALID;
  wire [127:0]microblaze_riscv_0_axi_periph_M02_AXI_RDATA;
  wire microblaze_riscv_0_axi_periph_M02_AXI_RLAST;
  wire microblaze_riscv_0_axi_periph_M02_AXI_RREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M02_AXI_RRESP;
  wire microblaze_riscv_0_axi_periph_M02_AXI_RVALID;
  wire [127:0]microblaze_riscv_0_axi_periph_M02_AXI_WDATA;
  wire microblaze_riscv_0_axi_periph_M02_AXI_WLAST;
  wire microblaze_riscv_0_axi_periph_M02_AXI_WREADY;
  wire [15:0]microblaze_riscv_0_axi_periph_M02_AXI_WSTRB;
  wire microblaze_riscv_0_axi_periph_M02_AXI_WVALID;
  wire [12:0]microblaze_riscv_0_axi_periph_M03_AXI_ARADDR;
  wire microblaze_riscv_0_axi_periph_M03_AXI_ARREADY;
  wire microblaze_riscv_0_axi_periph_M03_AXI_ARVALID;
  wire [12:0]microblaze_riscv_0_axi_periph_M03_AXI_AWADDR;
  wire microblaze_riscv_0_axi_periph_M03_AXI_AWREADY;
  wire microblaze_riscv_0_axi_periph_M03_AXI_AWVALID;
  wire microblaze_riscv_0_axi_periph_M03_AXI_BREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M03_AXI_BRESP;
  wire microblaze_riscv_0_axi_periph_M03_AXI_BVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M03_AXI_RDATA;
  wire microblaze_riscv_0_axi_periph_M03_AXI_RREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M03_AXI_RRESP;
  wire microblaze_riscv_0_axi_periph_M03_AXI_RVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M03_AXI_WDATA;
  wire microblaze_riscv_0_axi_periph_M03_AXI_WREADY;
  wire [3:0]microblaze_riscv_0_axi_periph_M03_AXI_WSTRB;
  wire microblaze_riscv_0_axi_periph_M03_AXI_WVALID;
  wire [7:0]microblaze_riscv_0_axi_periph_M04_AXI_ARADDR;
  wire microblaze_riscv_0_axi_periph_M04_AXI_ARREADY;
  wire microblaze_riscv_0_axi_periph_M04_AXI_ARVALID;
  wire [7:0]microblaze_riscv_0_axi_periph_M04_AXI_AWADDR;
  wire microblaze_riscv_0_axi_periph_M04_AXI_AWREADY;
  wire microblaze_riscv_0_axi_periph_M04_AXI_AWVALID;
  wire microblaze_riscv_0_axi_periph_M04_AXI_BREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M04_AXI_BRESP;
  wire microblaze_riscv_0_axi_periph_M04_AXI_BVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M04_AXI_RDATA;
  wire microblaze_riscv_0_axi_periph_M04_AXI_RREADY;
  wire [1:0]microblaze_riscv_0_axi_periph_M04_AXI_RRESP;
  wire microblaze_riscv_0_axi_periph_M04_AXI_RVALID;
  wire [31:0]microblaze_riscv_0_axi_periph_M04_AXI_WDATA;
  wire microblaze_riscv_0_axi_periph_M04_AXI_WREADY;
  wire [3:0]microblaze_riscv_0_axi_periph_M04_AXI_WSTRB;
  wire microblaze_riscv_0_axi_periph_M04_AXI_WVALID;
  wire microblaze_riscv_0_debug_CAPTURE;
  wire microblaze_riscv_0_debug_CLK;
  wire microblaze_riscv_0_debug_DISABLE;
  wire [0:7]microblaze_riscv_0_debug_REG_EN;
  wire microblaze_riscv_0_debug_RST;
  wire microblaze_riscv_0_debug_SHIFT;
  wire microblaze_riscv_0_debug_TDI;
  wire microblaze_riscv_0_debug_TDO;
  wire microblaze_riscv_0_debug_UPDATE;
  wire [0:31]microblaze_riscv_0_dlmb_1_ABUS;
  wire microblaze_riscv_0_dlmb_1_ADDRSTROBE;
  wire [0:3]microblaze_riscv_0_dlmb_1_BE;
  wire microblaze_riscv_0_dlmb_1_CE;
  wire [0:31]microblaze_riscv_0_dlmb_1_READDBUS;
  wire microblaze_riscv_0_dlmb_1_READSTROBE;
  wire microblaze_riscv_0_dlmb_1_READY;
  wire microblaze_riscv_0_dlmb_1_UE;
  wire microblaze_riscv_0_dlmb_1_WAIT;
  wire [0:31]microblaze_riscv_0_dlmb_1_WRITEDBUS;
  wire microblaze_riscv_0_dlmb_1_WRITESTROBE;
  wire [0:31]microblaze_riscv_0_ilmb_1_ABUS;
  wire microblaze_riscv_0_ilmb_1_ADDRSTROBE;
  wire microblaze_riscv_0_ilmb_1_CE;
  wire [0:31]microblaze_riscv_0_ilmb_1_READDBUS;
  wire microblaze_riscv_0_ilmb_1_READSTROBE;
  wire microblaze_riscv_0_ilmb_1_READY;
  wire microblaze_riscv_0_ilmb_1_UE;
  wire microblaze_riscv_0_ilmb_1_WAIT;
  wire [3:0]microblaze_riscv_0_mdm_axi_ARADDR;
  wire microblaze_riscv_0_mdm_axi_ARREADY;
  wire microblaze_riscv_0_mdm_axi_ARVALID;
  wire [3:0]microblaze_riscv_0_mdm_axi_AWADDR;
  wire microblaze_riscv_0_mdm_axi_AWREADY;
  wire microblaze_riscv_0_mdm_axi_AWVALID;
  wire microblaze_riscv_0_mdm_axi_BREADY;
  wire [1:0]microblaze_riscv_0_mdm_axi_BRESP;
  wire microblaze_riscv_0_mdm_axi_BVALID;
  wire [31:0]microblaze_riscv_0_mdm_axi_RDATA;
  wire microblaze_riscv_0_mdm_axi_RREADY;
  wire [1:0]microblaze_riscv_0_mdm_axi_RRESP;
  wire microblaze_riscv_0_mdm_axi_RVALID;
  wire [31:0]microblaze_riscv_0_mdm_axi_WDATA;
  wire microblaze_riscv_0_mdm_axi_WREADY;
  wire [3:0]microblaze_riscv_0_mdm_axi_WSTRB;
  wire microblaze_riscv_0_mdm_axi_WVALID;
  wire mig_7series_0_mmcm_locked;
  wire mig_7series_0_ui_clk;
  wire mig_7series_0_ui_clk_sync_rst;
  wire reset;
  wire [0:0]reset_inv_0_Res;
  wire [0:0]rst_clk_wiz_0_100M_bus_struct_reset;
  wire rst_clk_wiz_0_100M_mb_reset;
  wire [0:0]rst_clk_wiz_0_100M_peripheral_aresetn;
  wire [0:0]rst_mig_7series_0_81M_peripheral_aresetn;
  wire sys_clock;
  wire usb_uart_rxd;
  wire usb_uart_txd;

  system_axi_ethernetlite_0_0 axi_ethernetlite_0
       (.phy_col(eth_mii_col),
        .phy_crs(eth_mii_crs),
        .phy_dv(eth_mii_rx_dv),
        .phy_mdc(eth_mdio_mdc_mdc),
        .phy_mdio_i(eth_mdio_mdc_mdio_i),
        .phy_mdio_o(eth_mdio_mdc_mdio_o),
        .phy_mdio_t(eth_mdio_mdc_mdio_t),
        .phy_rst_n(eth_mii_rst_n),
        .phy_rx_clk(eth_mii_rx_clk),
        .phy_rx_data(eth_mii_rxd),
        .phy_rx_er(eth_mii_rx_er),
        .phy_tx_clk(eth_mii_tx_clk),
        .phy_tx_data(eth_mii_txd),
        .phy_tx_en(eth_mii_tx_en),
        .s_axi_aclk(microblaze_riscv_0_Clk),
        .s_axi_araddr(microblaze_riscv_0_axi_periph_M03_AXI_ARADDR),
        .s_axi_aresetn(rst_clk_wiz_0_100M_peripheral_aresetn),
        .s_axi_arready(microblaze_riscv_0_axi_periph_M03_AXI_ARREADY),
        .s_axi_arvalid(microblaze_riscv_0_axi_periph_M03_AXI_ARVALID),
        .s_axi_awaddr(microblaze_riscv_0_axi_periph_M03_AXI_AWADDR),
        .s_axi_awready(microblaze_riscv_0_axi_periph_M03_AXI_AWREADY),
        .s_axi_awvalid(microblaze_riscv_0_axi_periph_M03_AXI_AWVALID),
        .s_axi_bready(microblaze_riscv_0_axi_periph_M03_AXI_BREADY),
        .s_axi_bresp(microblaze_riscv_0_axi_periph_M03_AXI_BRESP),
        .s_axi_bvalid(microblaze_riscv_0_axi_periph_M03_AXI_BVALID),
        .s_axi_rdata(microblaze_riscv_0_axi_periph_M03_AXI_RDATA),
        .s_axi_rready(microblaze_riscv_0_axi_periph_M03_AXI_RREADY),
        .s_axi_rresp(microblaze_riscv_0_axi_periph_M03_AXI_RRESP),
        .s_axi_rvalid(microblaze_riscv_0_axi_periph_M03_AXI_RVALID),
        .s_axi_wdata(microblaze_riscv_0_axi_periph_M03_AXI_WDATA),
        .s_axi_wready(microblaze_riscv_0_axi_periph_M03_AXI_WREADY),
        .s_axi_wstrb(microblaze_riscv_0_axi_periph_M03_AXI_WSTRB),
        .s_axi_wvalid(microblaze_riscv_0_axi_periph_M03_AXI_WVALID));
  system_axi_uartlite_0_0 axi_uartlite_0
       (.rx(usb_uart_rxd),
        .s_axi_aclk(microblaze_riscv_0_Clk),
        .s_axi_araddr(microblaze_riscv_0_axi_periph_M01_AXI_ARADDR),
        .s_axi_aresetn(rst_clk_wiz_0_100M_peripheral_aresetn),
        .s_axi_arready(microblaze_riscv_0_axi_periph_M01_AXI_ARREADY),
        .s_axi_arvalid(microblaze_riscv_0_axi_periph_M01_AXI_ARVALID),
        .s_axi_awaddr(microblaze_riscv_0_axi_periph_M01_AXI_AWADDR),
        .s_axi_awready(microblaze_riscv_0_axi_periph_M01_AXI_AWREADY),
        .s_axi_awvalid(microblaze_riscv_0_axi_periph_M01_AXI_AWVALID),
        .s_axi_bready(microblaze_riscv_0_axi_periph_M01_AXI_BREADY),
        .s_axi_bresp(microblaze_riscv_0_axi_periph_M01_AXI_BRESP),
        .s_axi_bvalid(microblaze_riscv_0_axi_periph_M01_AXI_BVALID),
        .s_axi_rdata(microblaze_riscv_0_axi_periph_M01_AXI_RDATA),
        .s_axi_rready(microblaze_riscv_0_axi_periph_M01_AXI_RREADY),
        .s_axi_rresp(microblaze_riscv_0_axi_periph_M01_AXI_RRESP),
        .s_axi_rvalid(microblaze_riscv_0_axi_periph_M01_AXI_RVALID),
        .s_axi_wdata(microblaze_riscv_0_axi_periph_M01_AXI_WDATA),
        .s_axi_wready(microblaze_riscv_0_axi_periph_M01_AXI_WREADY),
        .s_axi_wstrb(microblaze_riscv_0_axi_periph_M01_AXI_WSTRB),
        .s_axi_wvalid(microblaze_riscv_0_axi_periph_M01_AXI_WVALID),
        .tx(usb_uart_txd));
  system_clk_wiz_0_3 clk_wiz_0
       (.clk_in1(sys_clock),
        .clk_out1(microblaze_riscv_0_Clk),
        .clk_out2(clk_wiz_0_clk_out2),
        .clk_out3(clk_wiz_0_clk_out3),
        .clk_out4(eth_ref_clk),
        .locked(clk_wiz_0_locked),
        .reset(reset_inv_0_Res));
  system_matvec_i8_0_0 matvec_i8_0
       (.ap_clk(mig_7series_0_ui_clk),
        .ap_rst_n(rst_mig_7series_0_81M_peripheral_aresetn),
        .m_axi_gmem_ARADDR(matvec_i8_0_m_axi_gmem_ARADDR),
        .m_axi_gmem_ARBURST(matvec_i8_0_m_axi_gmem_ARBURST),
        .m_axi_gmem_ARCACHE(matvec_i8_0_m_axi_gmem_ARCACHE),
        .m_axi_gmem_ARID(matvec_i8_0_m_axi_gmem_ARID),
        .m_axi_gmem_ARLEN(matvec_i8_0_m_axi_gmem_ARLEN),
        .m_axi_gmem_ARLOCK(matvec_i8_0_m_axi_gmem_ARLOCK),
        .m_axi_gmem_ARPROT(matvec_i8_0_m_axi_gmem_ARPROT),
        .m_axi_gmem_ARQOS(matvec_i8_0_m_axi_gmem_ARQOS),
        .m_axi_gmem_ARREADY(matvec_i8_0_m_axi_gmem_ARREADY),
        .m_axi_gmem_ARSIZE(matvec_i8_0_m_axi_gmem_ARSIZE),
        .m_axi_gmem_ARVALID(matvec_i8_0_m_axi_gmem_ARVALID),
        .m_axi_gmem_AWADDR(matvec_i8_0_m_axi_gmem_AWADDR),
        .m_axi_gmem_AWBURST(matvec_i8_0_m_axi_gmem_AWBURST),
        .m_axi_gmem_AWCACHE(matvec_i8_0_m_axi_gmem_AWCACHE),
        .m_axi_gmem_AWID(matvec_i8_0_m_axi_gmem_AWID),
        .m_axi_gmem_AWLEN(matvec_i8_0_m_axi_gmem_AWLEN),
        .m_axi_gmem_AWLOCK(matvec_i8_0_m_axi_gmem_AWLOCK),
        .m_axi_gmem_AWPROT(matvec_i8_0_m_axi_gmem_AWPROT),
        .m_axi_gmem_AWQOS(matvec_i8_0_m_axi_gmem_AWQOS),
        .m_axi_gmem_AWREADY(matvec_i8_0_m_axi_gmem_AWREADY),
        .m_axi_gmem_AWSIZE(matvec_i8_0_m_axi_gmem_AWSIZE),
        .m_axi_gmem_AWVALID(matvec_i8_0_m_axi_gmem_AWVALID),
        .m_axi_gmem_BID(matvec_i8_0_m_axi_gmem_BID),
        .m_axi_gmem_BREADY(matvec_i8_0_m_axi_gmem_BREADY),
        .m_axi_gmem_BRESP(matvec_i8_0_m_axi_gmem_BRESP),
        .m_axi_gmem_BVALID(matvec_i8_0_m_axi_gmem_BVALID),
        .m_axi_gmem_RDATA(matvec_i8_0_m_axi_gmem_RDATA),
        .m_axi_gmem_RID(matvec_i8_0_m_axi_gmem_RID),
        .m_axi_gmem_RLAST(matvec_i8_0_m_axi_gmem_RLAST),
        .m_axi_gmem_RREADY(matvec_i8_0_m_axi_gmem_RREADY),
        .m_axi_gmem_RRESP(matvec_i8_0_m_axi_gmem_RRESP),
        .m_axi_gmem_RVALID(matvec_i8_0_m_axi_gmem_RVALID),
        .m_axi_gmem_WDATA(matvec_i8_0_m_axi_gmem_WDATA),
        .m_axi_gmem_WLAST(matvec_i8_0_m_axi_gmem_WLAST),
        .m_axi_gmem_WREADY(matvec_i8_0_m_axi_gmem_WREADY),
        .m_axi_gmem_WSTRB(matvec_i8_0_m_axi_gmem_WSTRB),
        .m_axi_gmem_WVALID(matvec_i8_0_m_axi_gmem_WVALID),
        .s_axi_control_ARADDR(microblaze_riscv_0_axi_periph_M04_AXI_ARADDR),
        .s_axi_control_ARREADY(microblaze_riscv_0_axi_periph_M04_AXI_ARREADY),
        .s_axi_control_ARVALID(microblaze_riscv_0_axi_periph_M04_AXI_ARVALID),
        .s_axi_control_AWADDR(microblaze_riscv_0_axi_periph_M04_AXI_AWADDR),
        .s_axi_control_AWREADY(microblaze_riscv_0_axi_periph_M04_AXI_AWREADY),
        .s_axi_control_AWVALID(microblaze_riscv_0_axi_periph_M04_AXI_AWVALID),
        .s_axi_control_BREADY(microblaze_riscv_0_axi_periph_M04_AXI_BREADY),
        .s_axi_control_BRESP(microblaze_riscv_0_axi_periph_M04_AXI_BRESP),
        .s_axi_control_BVALID(microblaze_riscv_0_axi_periph_M04_AXI_BVALID),
        .s_axi_control_RDATA(microblaze_riscv_0_axi_periph_M04_AXI_RDATA),
        .s_axi_control_RREADY(microblaze_riscv_0_axi_periph_M04_AXI_RREADY),
        .s_axi_control_RRESP(microblaze_riscv_0_axi_periph_M04_AXI_RRESP),
        .s_axi_control_RVALID(microblaze_riscv_0_axi_periph_M04_AXI_RVALID),
        .s_axi_control_WDATA(microblaze_riscv_0_axi_periph_M04_AXI_WDATA),
        .s_axi_control_WREADY(microblaze_riscv_0_axi_periph_M04_AXI_WREADY),
        .s_axi_control_WSTRB(microblaze_riscv_0_axi_periph_M04_AXI_WSTRB),
        .s_axi_control_WVALID(microblaze_riscv_0_axi_periph_M04_AXI_WVALID));
  system_mdm_1_1 mdm_1
       (.Dbg_Capture_0(microblaze_riscv_0_debug_CAPTURE),
        .Dbg_Clk_0(microblaze_riscv_0_debug_CLK),
        .Dbg_Disable_0(microblaze_riscv_0_debug_DISABLE),
        .Dbg_Reg_En_0(microblaze_riscv_0_debug_REG_EN),
        .Dbg_Rst_0(microblaze_riscv_0_debug_RST),
        .Dbg_Shift_0(microblaze_riscv_0_debug_SHIFT),
        .Dbg_TDI_0(microblaze_riscv_0_debug_TDI),
        .Dbg_TDO_0(microblaze_riscv_0_debug_TDO),
        .Dbg_Update_0(microblaze_riscv_0_debug_UPDATE),
        .Debug_SYS_Rst(mdm_1_debug_sys_rst),
        .S_AXI_ACLK(microblaze_riscv_0_Clk),
        .S_AXI_ARADDR(microblaze_riscv_0_mdm_axi_ARADDR),
        .S_AXI_ARESETN(rst_clk_wiz_0_100M_peripheral_aresetn),
        .S_AXI_ARREADY(microblaze_riscv_0_mdm_axi_ARREADY),
        .S_AXI_ARVALID(microblaze_riscv_0_mdm_axi_ARVALID),
        .S_AXI_AWADDR(microblaze_riscv_0_mdm_axi_AWADDR),
        .S_AXI_AWREADY(microblaze_riscv_0_mdm_axi_AWREADY),
        .S_AXI_AWVALID(microblaze_riscv_0_mdm_axi_AWVALID),
        .S_AXI_BREADY(microblaze_riscv_0_mdm_axi_BREADY),
        .S_AXI_BRESP(microblaze_riscv_0_mdm_axi_BRESP),
        .S_AXI_BVALID(microblaze_riscv_0_mdm_axi_BVALID),
        .S_AXI_RDATA(microblaze_riscv_0_mdm_axi_RDATA),
        .S_AXI_RREADY(microblaze_riscv_0_mdm_axi_RREADY),
        .S_AXI_RRESP(microblaze_riscv_0_mdm_axi_RRESP),
        .S_AXI_RVALID(microblaze_riscv_0_mdm_axi_RVALID),
        .S_AXI_WDATA(microblaze_riscv_0_mdm_axi_WDATA),
        .S_AXI_WREADY(microblaze_riscv_0_mdm_axi_WREADY),
        .S_AXI_WSTRB(microblaze_riscv_0_mdm_axi_WSTRB),
        .S_AXI_WVALID(microblaze_riscv_0_mdm_axi_WVALID));
  (* BMM_INFO_PROCESSOR = "riscv > system microblaze_riscv_0_local_memory/dlmb_bram_if_cntlr" *) 
  (* KEEP_HIERARCHY = "YES" *) 
  system_microblaze_riscv_0_4 microblaze_riscv_0
       (.Byte_Enable(microblaze_riscv_0_dlmb_1_BE),
        .Clk(microblaze_riscv_0_Clk),
        .DCE(microblaze_riscv_0_dlmb_1_CE),
        .DReady(microblaze_riscv_0_dlmb_1_READY),
        .DUE(microblaze_riscv_0_dlmb_1_UE),
        .DWait(microblaze_riscv_0_dlmb_1_WAIT),
        .D_AS(microblaze_riscv_0_dlmb_1_ADDRSTROBE),
        .Data_Addr(microblaze_riscv_0_dlmb_1_ABUS),
        .Data_Read(microblaze_riscv_0_dlmb_1_READDBUS),
        .Data_Write(microblaze_riscv_0_dlmb_1_WRITEDBUS),
        .Dbg_Capture(microblaze_riscv_0_debug_CAPTURE),
        .Dbg_Clk(microblaze_riscv_0_debug_CLK),
        .Dbg_Disable(microblaze_riscv_0_debug_DISABLE),
        .Dbg_Reg_En(microblaze_riscv_0_debug_REG_EN),
        .Dbg_Shift(microblaze_riscv_0_debug_SHIFT),
        .Dbg_TDI(microblaze_riscv_0_debug_TDI),
        .Dbg_TDO(microblaze_riscv_0_debug_TDO),
        .Dbg_Trig_Ack_In({1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0}),
        .Dbg_Trig_Out({1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0}),
        .Dbg_Update(microblaze_riscv_0_debug_UPDATE),
        .Debug_Rst(microblaze_riscv_0_debug_RST),
        .ICE(microblaze_riscv_0_ilmb_1_CE),
        .IFetch(microblaze_riscv_0_ilmb_1_READSTROBE),
        .IReady(microblaze_riscv_0_ilmb_1_READY),
        .IUE(microblaze_riscv_0_ilmb_1_UE),
        .IWAIT(microblaze_riscv_0_ilmb_1_WAIT),
        .I_AS(microblaze_riscv_0_ilmb_1_ADDRSTROBE),
        .Instr(microblaze_riscv_0_ilmb_1_READDBUS),
        .Instr_Addr(microblaze_riscv_0_ilmb_1_ABUS),
        .Interrupt(1'b0),
        .Interrupt_Address({1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0,1'b0}),
        .M_AXI_DC_ARADDR(microblaze_riscv_0_M_AXI_DC_ARADDR),
        .M_AXI_DC_ARBURST(microblaze_riscv_0_M_AXI_DC_ARBURST),
        .M_AXI_DC_ARCACHE(microblaze_riscv_0_M_AXI_DC_ARCACHE),
        .M_AXI_DC_ARLEN(microblaze_riscv_0_M_AXI_DC_ARLEN),
        .M_AXI_DC_ARLOCK(microblaze_riscv_0_M_AXI_DC_ARLOCK),
        .M_AXI_DC_ARPROT(microblaze_riscv_0_M_AXI_DC_ARPROT),
        .M_AXI_DC_ARQOS(microblaze_riscv_0_M_AXI_DC_ARQOS),
        .M_AXI_DC_ARREADY(microblaze_riscv_0_M_AXI_DC_ARREADY),
        .M_AXI_DC_ARSIZE(microblaze_riscv_0_M_AXI_DC_ARSIZE),
        .M_AXI_DC_ARVALID(microblaze_riscv_0_M_AXI_DC_ARVALID),
        .M_AXI_DC_AWADDR(microblaze_riscv_0_M_AXI_DC_AWADDR),
        .M_AXI_DC_AWBURST(microblaze_riscv_0_M_AXI_DC_AWBURST),
        .M_AXI_DC_AWCACHE(microblaze_riscv_0_M_AXI_DC_AWCACHE),
        .M_AXI_DC_AWLEN(microblaze_riscv_0_M_AXI_DC_AWLEN),
        .M_AXI_DC_AWLOCK(microblaze_riscv_0_M_AXI_DC_AWLOCK),
        .M_AXI_DC_AWPROT(microblaze_riscv_0_M_AXI_DC_AWPROT),
        .M_AXI_DC_AWQOS(microblaze_riscv_0_M_AXI_DC_AWQOS),
        .M_AXI_DC_AWREADY(microblaze_riscv_0_M_AXI_DC_AWREADY),
        .M_AXI_DC_AWSIZE(microblaze_riscv_0_M_AXI_DC_AWSIZE),
        .M_AXI_DC_AWVALID(microblaze_riscv_0_M_AXI_DC_AWVALID),
        .M_AXI_DC_BID(1'b0),
        .M_AXI_DC_BREADY(microblaze_riscv_0_M_AXI_DC_BREADY),
        .M_AXI_DC_BRESP(microblaze_riscv_0_M_AXI_DC_BRESP),
        .M_AXI_DC_BVALID(microblaze_riscv_0_M_AXI_DC_BVALID),
        .M_AXI_DC_RDATA(microblaze_riscv_0_M_AXI_DC_RDATA),
        .M_AXI_DC_RID(1'b0),
        .M_AXI_DC_RLAST(microblaze_riscv_0_M_AXI_DC_RLAST),
        .M_AXI_DC_RREADY(microblaze_riscv_0_M_AXI_DC_RREADY),
        .M_AXI_DC_RRESP(microblaze_riscv_0_M_AXI_DC_RRESP),
        .M_AXI_DC_RVALID(microblaze_riscv_0_M_AXI_DC_RVALID),
        .M_AXI_DC_WDATA(microblaze_riscv_0_M_AXI_DC_WDATA),
        .M_AXI_DC_WLAST(microblaze_riscv_0_M_AXI_DC_WLAST),
        .M_AXI_DC_WREADY(microblaze_riscv_0_M_AXI_DC_WREADY),
        .M_AXI_DC_WSTRB(microblaze_riscv_0_M_AXI_DC_WSTRB),
        .M_AXI_DC_WVALID(microblaze_riscv_0_M_AXI_DC_WVALID),
        .M_AXI_DP_ARADDR(microblaze_riscv_0_axi_dp_ARADDR),
        .M_AXI_DP_ARPROT(microblaze_riscv_0_axi_dp_ARPROT),
        .M_AXI_DP_ARREADY(microblaze_riscv_0_axi_dp_ARREADY),
        .M_AXI_DP_ARVALID(microblaze_riscv_0_axi_dp_ARVALID),
        .M_AXI_DP_AWADDR(microblaze_riscv_0_axi_dp_AWADDR),
        .M_AXI_DP_AWPROT(microblaze_riscv_0_axi_dp_AWPROT),
        .M_AXI_DP_AWREADY(microblaze_riscv_0_axi_dp_AWREADY),
        .M_AXI_DP_AWVALID(microblaze_riscv_0_axi_dp_AWVALID),
        .M_AXI_DP_BREADY(microblaze_riscv_0_axi_dp_BREADY),
        .M_AXI_DP_BRESP(microblaze_riscv_0_axi_dp_BRESP),
        .M_AXI_DP_BVALID(microblaze_riscv_0_axi_dp_BVALID),
        .M_AXI_DP_RDATA(microblaze_riscv_0_axi_dp_RDATA),
        .M_AXI_DP_RREADY(microblaze_riscv_0_axi_dp_RREADY),
        .M_AXI_DP_RRESP(microblaze_riscv_0_axi_dp_RRESP),
        .M_AXI_DP_RVALID(microblaze_riscv_0_axi_dp_RVALID),
        .M_AXI_DP_WDATA(microblaze_riscv_0_axi_dp_WDATA),
        .M_AXI_DP_WREADY(microblaze_riscv_0_axi_dp_WREADY),
        .M_AXI_DP_WSTRB(microblaze_riscv_0_axi_dp_WSTRB),
        .M_AXI_DP_WVALID(microblaze_riscv_0_axi_dp_WVALID),
        .M_AXI_IC_ARADDR(microblaze_riscv_0_M_AXI_IC_ARADDR),
        .M_AXI_IC_ARBURST(microblaze_riscv_0_M_AXI_IC_ARBURST),
        .M_AXI_IC_ARCACHE(microblaze_riscv_0_M_AXI_IC_ARCACHE),
        .M_AXI_IC_ARLEN(microblaze_riscv_0_M_AXI_IC_ARLEN),
        .M_AXI_IC_ARLOCK(microblaze_riscv_0_M_AXI_IC_ARLOCK),
        .M_AXI_IC_ARPROT(microblaze_riscv_0_M_AXI_IC_ARPROT),
        .M_AXI_IC_ARQOS(microblaze_riscv_0_M_AXI_IC_ARQOS),
        .M_AXI_IC_ARREADY(microblaze_riscv_0_M_AXI_IC_ARREADY),
        .M_AXI_IC_ARSIZE(microblaze_riscv_0_M_AXI_IC_ARSIZE),
        .M_AXI_IC_ARVALID(microblaze_riscv_0_M_AXI_IC_ARVALID),
        .M_AXI_IC_AWREADY(1'b0),
        .M_AXI_IC_BID(1'b0),
        .M_AXI_IC_BRESP({1'b0,1'b0}),
        .M_AXI_IC_BVALID(1'b0),
        .M_AXI_IC_RDATA(microblaze_riscv_0_M_AXI_IC_RDATA),
        .M_AXI_IC_RID(1'b0),
        .M_AXI_IC_RLAST(microblaze_riscv_0_M_AXI_IC_RLAST),
        .M_AXI_IC_RREADY(microblaze_riscv_0_M_AXI_IC_RREADY),
        .M_AXI_IC_RRESP(microblaze_riscv_0_M_AXI_IC_RRESP),
        .M_AXI_IC_RVALID(microblaze_riscv_0_M_AXI_IC_RVALID),
        .M_AXI_IC_WREADY(1'b0),
        .Read_Strobe(microblaze_riscv_0_dlmb_1_READSTROBE),
        .Reset(rst_clk_wiz_0_100M_mb_reset),
        .Write_Strobe(microblaze_riscv_0_dlmb_1_WRITESTROBE));
  system_microblaze_riscv_0_axi_periph_0 microblaze_riscv_0_axi_periph
       (.M00_AXI_araddr(microblaze_riscv_0_mdm_axi_ARADDR),
        .M00_AXI_arready(microblaze_riscv_0_mdm_axi_ARREADY),
        .M00_AXI_arvalid(microblaze_riscv_0_mdm_axi_ARVALID),
        .M00_AXI_awaddr(microblaze_riscv_0_mdm_axi_AWADDR),
        .M00_AXI_awready(microblaze_riscv_0_mdm_axi_AWREADY),
        .M00_AXI_awvalid(microblaze_riscv_0_mdm_axi_AWVALID),
        .M00_AXI_bready(microblaze_riscv_0_mdm_axi_BREADY),
        .M00_AXI_bresp(microblaze_riscv_0_mdm_axi_BRESP),
        .M00_AXI_bvalid(microblaze_riscv_0_mdm_axi_BVALID),
        .M00_AXI_rdata(microblaze_riscv_0_mdm_axi_RDATA),
        .M00_AXI_rready(microblaze_riscv_0_mdm_axi_RREADY),
        .M00_AXI_rresp(microblaze_riscv_0_mdm_axi_RRESP),
        .M00_AXI_rvalid(microblaze_riscv_0_mdm_axi_RVALID),
        .M00_AXI_wdata(microblaze_riscv_0_mdm_axi_WDATA),
        .M00_AXI_wready(microblaze_riscv_0_mdm_axi_WREADY),
        .M00_AXI_wstrb(microblaze_riscv_0_mdm_axi_WSTRB),
        .M00_AXI_wvalid(microblaze_riscv_0_mdm_axi_WVALID),
        .M01_AXI_araddr(microblaze_riscv_0_axi_periph_M01_AXI_ARADDR),
        .M01_AXI_arready(microblaze_riscv_0_axi_periph_M01_AXI_ARREADY),
        .M01_AXI_arvalid(microblaze_riscv_0_axi_periph_M01_AXI_ARVALID),
        .M01_AXI_awaddr(microblaze_riscv_0_axi_periph_M01_AXI_AWADDR),
        .M01_AXI_awready(microblaze_riscv_0_axi_periph_M01_AXI_AWREADY),
        .M01_AXI_awvalid(microblaze_riscv_0_axi_periph_M01_AXI_AWVALID),
        .M01_AXI_bready(microblaze_riscv_0_axi_periph_M01_AXI_BREADY),
        .M01_AXI_bresp(microblaze_riscv_0_axi_periph_M01_AXI_BRESP),
        .M01_AXI_bvalid(microblaze_riscv_0_axi_periph_M01_AXI_BVALID),
        .M01_AXI_rdata(microblaze_riscv_0_axi_periph_M01_AXI_RDATA),
        .M01_AXI_rready(microblaze_riscv_0_axi_periph_M01_AXI_RREADY),
        .M01_AXI_rresp(microblaze_riscv_0_axi_periph_M01_AXI_RRESP),
        .M01_AXI_rvalid(microblaze_riscv_0_axi_periph_M01_AXI_RVALID),
        .M01_AXI_wdata(microblaze_riscv_0_axi_periph_M01_AXI_WDATA),
        .M01_AXI_wready(microblaze_riscv_0_axi_periph_M01_AXI_WREADY),
        .M01_AXI_wstrb(microblaze_riscv_0_axi_periph_M01_AXI_WSTRB),
        .M01_AXI_wvalid(microblaze_riscv_0_axi_periph_M01_AXI_WVALID),
        .M02_AXI_araddr(microblaze_riscv_0_axi_periph_M02_AXI_ARADDR),
        .M02_AXI_arburst(microblaze_riscv_0_axi_periph_M02_AXI_ARBURST),
        .M02_AXI_arcache(microblaze_riscv_0_axi_periph_M02_AXI_ARCACHE),
        .M02_AXI_arlen(microblaze_riscv_0_axi_periph_M02_AXI_ARLEN),
        .M02_AXI_arlock(microblaze_riscv_0_axi_periph_M02_AXI_ARLOCK),
        .M02_AXI_arprot(microblaze_riscv_0_axi_periph_M02_AXI_ARPROT),
        .M02_AXI_arqos(microblaze_riscv_0_axi_periph_M02_AXI_ARQOS),
        .M02_AXI_arready(microblaze_riscv_0_axi_periph_M02_AXI_ARREADY),
        .M02_AXI_arsize(microblaze_riscv_0_axi_periph_M02_AXI_ARSIZE),
        .M02_AXI_arvalid(microblaze_riscv_0_axi_periph_M02_AXI_ARVALID),
        .M02_AXI_awaddr(microblaze_riscv_0_axi_periph_M02_AXI_AWADDR),
        .M02_AXI_awburst(microblaze_riscv_0_axi_periph_M02_AXI_AWBURST),
        .M02_AXI_awcache(microblaze_riscv_0_axi_periph_M02_AXI_AWCACHE),
        .M02_AXI_awlen(microblaze_riscv_0_axi_periph_M02_AXI_AWLEN),
        .M02_AXI_awlock(microblaze_riscv_0_axi_periph_M02_AXI_AWLOCK),
        .M02_AXI_awprot(microblaze_riscv_0_axi_periph_M02_AXI_AWPROT),
        .M02_AXI_awqos(microblaze_riscv_0_axi_periph_M02_AXI_AWQOS),
        .M02_AXI_awready(microblaze_riscv_0_axi_periph_M02_AXI_AWREADY),
        .M02_AXI_awsize(microblaze_riscv_0_axi_periph_M02_AXI_AWSIZE),
        .M02_AXI_awvalid(microblaze_riscv_0_axi_periph_M02_AXI_AWVALID),
        .M02_AXI_bready(microblaze_riscv_0_axi_periph_M02_AXI_BREADY),
        .M02_AXI_bresp(microblaze_riscv_0_axi_periph_M02_AXI_BRESP),
        .M02_AXI_bvalid(microblaze_riscv_0_axi_periph_M02_AXI_BVALID),
        .M02_AXI_rdata(microblaze_riscv_0_axi_periph_M02_AXI_RDATA),
        .M02_AXI_rlast(microblaze_riscv_0_axi_periph_M02_AXI_RLAST),
        .M02_AXI_rready(microblaze_riscv_0_axi_periph_M02_AXI_RREADY),
        .M02_AXI_rresp(microblaze_riscv_0_axi_periph_M02_AXI_RRESP),
        .M02_AXI_rvalid(microblaze_riscv_0_axi_periph_M02_AXI_RVALID),
        .M02_AXI_wdata(microblaze_riscv_0_axi_periph_M02_AXI_WDATA),
        .M02_AXI_wlast(microblaze_riscv_0_axi_periph_M02_AXI_WLAST),
        .M02_AXI_wready(microblaze_riscv_0_axi_periph_M02_AXI_WREADY),
        .M02_AXI_wstrb(microblaze_riscv_0_axi_periph_M02_AXI_WSTRB),
        .M02_AXI_wvalid(microblaze_riscv_0_axi_periph_M02_AXI_WVALID),
        .M03_AXI_araddr(microblaze_riscv_0_axi_periph_M03_AXI_ARADDR),
        .M03_AXI_arready(microblaze_riscv_0_axi_periph_M03_AXI_ARREADY),
        .M03_AXI_arvalid(microblaze_riscv_0_axi_periph_M03_AXI_ARVALID),
        .M03_AXI_awaddr(microblaze_riscv_0_axi_periph_M03_AXI_AWADDR),
        .M03_AXI_awready(microblaze_riscv_0_axi_periph_M03_AXI_AWREADY),
        .M03_AXI_awvalid(microblaze_riscv_0_axi_periph_M03_AXI_AWVALID),
        .M03_AXI_bready(microblaze_riscv_0_axi_periph_M03_AXI_BREADY),
        .M03_AXI_bresp(microblaze_riscv_0_axi_periph_M03_AXI_BRESP),
        .M03_AXI_bvalid(microblaze_riscv_0_axi_periph_M03_AXI_BVALID),
        .M03_AXI_rdata(microblaze_riscv_0_axi_periph_M03_AXI_RDATA),
        .M03_AXI_rready(microblaze_riscv_0_axi_periph_M03_AXI_RREADY),
        .M03_AXI_rresp(microblaze_riscv_0_axi_periph_M03_AXI_RRESP),
        .M03_AXI_rvalid(microblaze_riscv_0_axi_periph_M03_AXI_RVALID),
        .M03_AXI_wdata(microblaze_riscv_0_axi_periph_M03_AXI_WDATA),
        .M03_AXI_wready(microblaze_riscv_0_axi_periph_M03_AXI_WREADY),
        .M03_AXI_wstrb(microblaze_riscv_0_axi_periph_M03_AXI_WSTRB),
        .M03_AXI_wvalid(microblaze_riscv_0_axi_periph_M03_AXI_WVALID),
        .M04_AXI_araddr(microblaze_riscv_0_axi_periph_M04_AXI_ARADDR),
        .M04_AXI_arready(microblaze_riscv_0_axi_periph_M04_AXI_ARREADY),
        .M04_AXI_arvalid(microblaze_riscv_0_axi_periph_M04_AXI_ARVALID),
        .M04_AXI_awaddr(microblaze_riscv_0_axi_periph_M04_AXI_AWADDR),
        .M04_AXI_awready(microblaze_riscv_0_axi_periph_M04_AXI_AWREADY),
        .M04_AXI_awvalid(microblaze_riscv_0_axi_periph_M04_AXI_AWVALID),
        .M04_AXI_bready(microblaze_riscv_0_axi_periph_M04_AXI_BREADY),
        .M04_AXI_bresp(microblaze_riscv_0_axi_periph_M04_AXI_BRESP),
        .M04_AXI_bvalid(microblaze_riscv_0_axi_periph_M04_AXI_BVALID),
        .M04_AXI_rdata(microblaze_riscv_0_axi_periph_M04_AXI_RDATA),
        .M04_AXI_rready(microblaze_riscv_0_axi_periph_M04_AXI_RREADY),
        .M04_AXI_rresp(microblaze_riscv_0_axi_periph_M04_AXI_RRESP),
        .M04_AXI_rvalid(microblaze_riscv_0_axi_periph_M04_AXI_RVALID),
        .M04_AXI_wdata(microblaze_riscv_0_axi_periph_M04_AXI_WDATA),
        .M04_AXI_wready(microblaze_riscv_0_axi_periph_M04_AXI_WREADY),
        .M04_AXI_wstrb(microblaze_riscv_0_axi_periph_M04_AXI_WSTRB),
        .M04_AXI_wvalid(microblaze_riscv_0_axi_periph_M04_AXI_WVALID),
        .S00_AXI_araddr(microblaze_riscv_0_axi_dp_ARADDR),
        .S00_AXI_arprot(microblaze_riscv_0_axi_dp_ARPROT),
        .S00_AXI_arready(microblaze_riscv_0_axi_dp_ARREADY),
        .S00_AXI_arvalid(microblaze_riscv_0_axi_dp_ARVALID),
        .S00_AXI_awaddr(microblaze_riscv_0_axi_dp_AWADDR),
        .S00_AXI_awprot(microblaze_riscv_0_axi_dp_AWPROT),
        .S00_AXI_awready(microblaze_riscv_0_axi_dp_AWREADY),
        .S00_AXI_awvalid(microblaze_riscv_0_axi_dp_AWVALID),
        .S00_AXI_bready(microblaze_riscv_0_axi_dp_BREADY),
        .S00_AXI_bresp(microblaze_riscv_0_axi_dp_BRESP),
        .S00_AXI_bvalid(microblaze_riscv_0_axi_dp_BVALID),
        .S00_AXI_rdata(microblaze_riscv_0_axi_dp_RDATA),
        .S00_AXI_rready(microblaze_riscv_0_axi_dp_RREADY),
        .S00_AXI_rresp(microblaze_riscv_0_axi_dp_RRESP),
        .S00_AXI_rvalid(microblaze_riscv_0_axi_dp_RVALID),
        .S00_AXI_wdata(microblaze_riscv_0_axi_dp_WDATA),
        .S00_AXI_wready(microblaze_riscv_0_axi_dp_WREADY),
        .S00_AXI_wstrb(microblaze_riscv_0_axi_dp_WSTRB),
        .S00_AXI_wvalid(microblaze_riscv_0_axi_dp_WVALID),
        .S01_AXI_araddr(microblaze_riscv_0_M_AXI_DC_ARADDR),
        .S01_AXI_arburst(microblaze_riscv_0_M_AXI_DC_ARBURST),
        .S01_AXI_arcache(microblaze_riscv_0_M_AXI_DC_ARCACHE),
        .S01_AXI_arlen(microblaze_riscv_0_M_AXI_DC_ARLEN),
        .S01_AXI_arlock(microblaze_riscv_0_M_AXI_DC_ARLOCK),
        .S01_AXI_arprot(microblaze_riscv_0_M_AXI_DC_ARPROT),
        .S01_AXI_arqos(microblaze_riscv_0_M_AXI_DC_ARQOS),
        .S01_AXI_arready(microblaze_riscv_0_M_AXI_DC_ARREADY),
        .S01_AXI_arsize(microblaze_riscv_0_M_AXI_DC_ARSIZE),
        .S01_AXI_arvalid(microblaze_riscv_0_M_AXI_DC_ARVALID),
        .S01_AXI_awaddr(microblaze_riscv_0_M_AXI_DC_AWADDR),
        .S01_AXI_awburst(microblaze_riscv_0_M_AXI_DC_AWBURST),
        .S01_AXI_awcache(microblaze_riscv_0_M_AXI_DC_AWCACHE),
        .S01_AXI_awlen(microblaze_riscv_0_M_AXI_DC_AWLEN),
        .S01_AXI_awlock(microblaze_riscv_0_M_AXI_DC_AWLOCK),
        .S01_AXI_awprot(microblaze_riscv_0_M_AXI_DC_AWPROT),
        .S01_AXI_awqos(microblaze_riscv_0_M_AXI_DC_AWQOS),
        .S01_AXI_awready(microblaze_riscv_0_M_AXI_DC_AWREADY),
        .S01_AXI_awsize(microblaze_riscv_0_M_AXI_DC_AWSIZE),
        .S01_AXI_awvalid(microblaze_riscv_0_M_AXI_DC_AWVALID),
        .S01_AXI_bready(microblaze_riscv_0_M_AXI_DC_BREADY),
        .S01_AXI_bresp(microblaze_riscv_0_M_AXI_DC_BRESP),
        .S01_AXI_bvalid(microblaze_riscv_0_M_AXI_DC_BVALID),
        .S01_AXI_rdata(microblaze_riscv_0_M_AXI_DC_RDATA),
        .S01_AXI_rlast(microblaze_riscv_0_M_AXI_DC_RLAST),
        .S01_AXI_rready(microblaze_riscv_0_M_AXI_DC_RREADY),
        .S01_AXI_rresp(microblaze_riscv_0_M_AXI_DC_RRESP),
        .S01_AXI_rvalid(microblaze_riscv_0_M_AXI_DC_RVALID),
        .S01_AXI_wdata(microblaze_riscv_0_M_AXI_DC_WDATA),
        .S01_AXI_wlast(microblaze_riscv_0_M_AXI_DC_WLAST),
        .S01_AXI_wready(microblaze_riscv_0_M_AXI_DC_WREADY),
        .S01_AXI_wstrb(microblaze_riscv_0_M_AXI_DC_WSTRB),
        .S01_AXI_wvalid(microblaze_riscv_0_M_AXI_DC_WVALID),
        .S02_AXI_araddr(microblaze_riscv_0_M_AXI_IC_ARADDR),
        .S02_AXI_arburst(microblaze_riscv_0_M_AXI_IC_ARBURST),
        .S02_AXI_arcache(microblaze_riscv_0_M_AXI_IC_ARCACHE),
        .S02_AXI_arlen(microblaze_riscv_0_M_AXI_IC_ARLEN),
        .S02_AXI_arlock(microblaze_riscv_0_M_AXI_IC_ARLOCK),
        .S02_AXI_arprot(microblaze_riscv_0_M_AXI_IC_ARPROT),
        .S02_AXI_arqos(microblaze_riscv_0_M_AXI_IC_ARQOS),
        .S02_AXI_arready(microblaze_riscv_0_M_AXI_IC_ARREADY),
        .S02_AXI_arsize(microblaze_riscv_0_M_AXI_IC_ARSIZE),
        .S02_AXI_arvalid(microblaze_riscv_0_M_AXI_IC_ARVALID),
        .S02_AXI_rdata(microblaze_riscv_0_M_AXI_IC_RDATA),
        .S02_AXI_rlast(microblaze_riscv_0_M_AXI_IC_RLAST),
        .S02_AXI_rready(microblaze_riscv_0_M_AXI_IC_RREADY),
        .S02_AXI_rresp(microblaze_riscv_0_M_AXI_IC_RRESP),
        .S02_AXI_rvalid(microblaze_riscv_0_M_AXI_IC_RVALID),
        .S03_AXI_araddr(matvec_i8_0_m_axi_gmem_ARADDR),
        .S03_AXI_arburst(matvec_i8_0_m_axi_gmem_ARBURST),
        .S03_AXI_arcache(matvec_i8_0_m_axi_gmem_ARCACHE),
        .S03_AXI_arid(matvec_i8_0_m_axi_gmem_ARID),
        .S03_AXI_arlen(matvec_i8_0_m_axi_gmem_ARLEN),
        .S03_AXI_arlock(matvec_i8_0_m_axi_gmem_ARLOCK[0]),
        .S03_AXI_arprot(matvec_i8_0_m_axi_gmem_ARPROT),
        .S03_AXI_arqos(matvec_i8_0_m_axi_gmem_ARQOS),
        .S03_AXI_arready(matvec_i8_0_m_axi_gmem_ARREADY),
        .S03_AXI_arsize(matvec_i8_0_m_axi_gmem_ARSIZE),
        .S03_AXI_arvalid(matvec_i8_0_m_axi_gmem_ARVALID),
        .S03_AXI_awaddr(matvec_i8_0_m_axi_gmem_AWADDR),
        .S03_AXI_awburst(matvec_i8_0_m_axi_gmem_AWBURST),
        .S03_AXI_awcache(matvec_i8_0_m_axi_gmem_AWCACHE),
        .S03_AXI_awid(matvec_i8_0_m_axi_gmem_AWID),
        .S03_AXI_awlen(matvec_i8_0_m_axi_gmem_AWLEN),
        .S03_AXI_awlock(matvec_i8_0_m_axi_gmem_AWLOCK[0]),
        .S03_AXI_awprot(matvec_i8_0_m_axi_gmem_AWPROT),
        .S03_AXI_awqos(matvec_i8_0_m_axi_gmem_AWQOS),
        .S03_AXI_awready(matvec_i8_0_m_axi_gmem_AWREADY),
        .S03_AXI_awsize(matvec_i8_0_m_axi_gmem_AWSIZE),
        .S03_AXI_awvalid(matvec_i8_0_m_axi_gmem_AWVALID),
        .S03_AXI_bid(matvec_i8_0_m_axi_gmem_BID),
        .S03_AXI_bready(matvec_i8_0_m_axi_gmem_BREADY),
        .S03_AXI_bresp(matvec_i8_0_m_axi_gmem_BRESP),
        .S03_AXI_bvalid(matvec_i8_0_m_axi_gmem_BVALID),
        .S03_AXI_rdata(matvec_i8_0_m_axi_gmem_RDATA),
        .S03_AXI_rid(matvec_i8_0_m_axi_gmem_RID),
        .S03_AXI_rlast(matvec_i8_0_m_axi_gmem_RLAST),
        .S03_AXI_rready(matvec_i8_0_m_axi_gmem_RREADY),
        .S03_AXI_rresp(matvec_i8_0_m_axi_gmem_RRESP),
        .S03_AXI_rvalid(matvec_i8_0_m_axi_gmem_RVALID),
        .S03_AXI_wdata(matvec_i8_0_m_axi_gmem_WDATA),
        .S03_AXI_wlast(matvec_i8_0_m_axi_gmem_WLAST),
        .S03_AXI_wready(matvec_i8_0_m_axi_gmem_WREADY),
        .S03_AXI_wstrb(matvec_i8_0_m_axi_gmem_WSTRB),
        .S03_AXI_wvalid(matvec_i8_0_m_axi_gmem_WVALID),
        .aclk(microblaze_riscv_0_Clk),
        .aclk1(mig_7series_0_ui_clk),
        .aresetn(rst_clk_wiz_0_100M_peripheral_aresetn));
  microblaze_riscv_0_local_memory_imp_XAY26L microblaze_riscv_0_local_memory
       (.DLMB_abus(microblaze_riscv_0_dlmb_1_ABUS),
        .DLMB_addrstrobe(microblaze_riscv_0_dlmb_1_ADDRSTROBE),
        .DLMB_be(microblaze_riscv_0_dlmb_1_BE),
        .DLMB_ce(microblaze_riscv_0_dlmb_1_CE),
        .DLMB_readdbus(microblaze_riscv_0_dlmb_1_READDBUS),
        .DLMB_readstrobe(microblaze_riscv_0_dlmb_1_READSTROBE),
        .DLMB_ready(microblaze_riscv_0_dlmb_1_READY),
        .DLMB_ue(microblaze_riscv_0_dlmb_1_UE),
        .DLMB_wait(microblaze_riscv_0_dlmb_1_WAIT),
        .DLMB_writedbus(microblaze_riscv_0_dlmb_1_WRITEDBUS),
        .DLMB_writestrobe(microblaze_riscv_0_dlmb_1_WRITESTROBE),
        .ILMB_abus(microblaze_riscv_0_ilmb_1_ABUS),
        .ILMB_addrstrobe(microblaze_riscv_0_ilmb_1_ADDRSTROBE),
        .ILMB_ce(microblaze_riscv_0_ilmb_1_CE),
        .ILMB_readdbus(microblaze_riscv_0_ilmb_1_READDBUS),
        .ILMB_readstrobe(microblaze_riscv_0_ilmb_1_READSTROBE),
        .ILMB_ready(microblaze_riscv_0_ilmb_1_READY),
        .ILMB_ue(microblaze_riscv_0_ilmb_1_UE),
        .ILMB_wait(microblaze_riscv_0_ilmb_1_WAIT),
        .LMB_Clk(microblaze_riscv_0_Clk),
        .SYS_Rst(rst_clk_wiz_0_100M_bus_struct_reset));
  system_mig_7series_0_0 mig_7series_0
       (.aresetn(rst_mig_7series_0_81M_peripheral_aresetn),
        .clk_ref_i(clk_wiz_0_clk_out3),
        .ddr3_addr(ddr3_sdram_addr),
        .ddr3_ba(ddr3_sdram_ba),
        .ddr3_cas_n(ddr3_sdram_cas_n),
        .ddr3_ck_n(ddr3_sdram_ck_n),
        .ddr3_ck_p(ddr3_sdram_ck_p),
        .ddr3_cke(ddr3_sdram_cke),
        .ddr3_cs_n(ddr3_sdram_cs_n),
        .ddr3_dm(ddr3_sdram_dm),
        .ddr3_dq(ddr3_sdram_dq),
        .ddr3_dqs_n(ddr3_sdram_dqs_n),
        .ddr3_dqs_p(ddr3_sdram_dqs_p),
        .ddr3_odt(ddr3_sdram_odt),
        .ddr3_ras_n(ddr3_sdram_ras_n),
        .ddr3_reset_n(ddr3_sdram_reset_n),
        .ddr3_we_n(ddr3_sdram_we_n),
        .mmcm_locked(mig_7series_0_mmcm_locked),
        .s_axi_araddr(microblaze_riscv_0_axi_periph_M02_AXI_ARADDR),
        .s_axi_arburst(microblaze_riscv_0_axi_periph_M02_AXI_ARBURST),
        .s_axi_arcache(microblaze_riscv_0_axi_periph_M02_AXI_ARCACHE),
        .s_axi_arid({1'b0,1'b0,1'b0,1'b0}),
        .s_axi_arlen(microblaze_riscv_0_axi_periph_M02_AXI_ARLEN),
        .s_axi_arlock(microblaze_riscv_0_axi_periph_M02_AXI_ARLOCK),
        .s_axi_arprot(microblaze_riscv_0_axi_periph_M02_AXI_ARPROT),
        .s_axi_arqos(microblaze_riscv_0_axi_periph_M02_AXI_ARQOS),
        .s_axi_arready(microblaze_riscv_0_axi_periph_M02_AXI_ARREADY),
        .s_axi_arsize(microblaze_riscv_0_axi_periph_M02_AXI_ARSIZE),
        .s_axi_arvalid(microblaze_riscv_0_axi_periph_M02_AXI_ARVALID),
        .s_axi_awaddr(microblaze_riscv_0_axi_periph_M02_AXI_AWADDR),
        .s_axi_awburst(microblaze_riscv_0_axi_periph_M02_AXI_AWBURST),
        .s_axi_awcache(microblaze_riscv_0_axi_periph_M02_AXI_AWCACHE),
        .s_axi_awid({1'b0,1'b0,1'b0,1'b0}),
        .s_axi_awlen(microblaze_riscv_0_axi_periph_M02_AXI_AWLEN),
        .s_axi_awlock(microblaze_riscv_0_axi_periph_M02_AXI_AWLOCK),
        .s_axi_awprot(microblaze_riscv_0_axi_periph_M02_AXI_AWPROT),
        .s_axi_awqos(microblaze_riscv_0_axi_periph_M02_AXI_AWQOS),
        .s_axi_awready(microblaze_riscv_0_axi_periph_M02_AXI_AWREADY),
        .s_axi_awsize(microblaze_riscv_0_axi_periph_M02_AXI_AWSIZE),
        .s_axi_awvalid(microblaze_riscv_0_axi_periph_M02_AXI_AWVALID),
        .s_axi_bready(microblaze_riscv_0_axi_periph_M02_AXI_BREADY),
        .s_axi_bresp(microblaze_riscv_0_axi_periph_M02_AXI_BRESP),
        .s_axi_bvalid(microblaze_riscv_0_axi_periph_M02_AXI_BVALID),
        .s_axi_rdata(microblaze_riscv_0_axi_periph_M02_AXI_RDATA),
        .s_axi_rlast(microblaze_riscv_0_axi_periph_M02_AXI_RLAST),
        .s_axi_rready(microblaze_riscv_0_axi_periph_M02_AXI_RREADY),
        .s_axi_rresp(microblaze_riscv_0_axi_periph_M02_AXI_RRESP),
        .s_axi_rvalid(microblaze_riscv_0_axi_periph_M02_AXI_RVALID),
        .s_axi_wdata(microblaze_riscv_0_axi_periph_M02_AXI_WDATA),
        .s_axi_wlast(microblaze_riscv_0_axi_periph_M02_AXI_WLAST),
        .s_axi_wready(microblaze_riscv_0_axi_periph_M02_AXI_WREADY),
        .s_axi_wstrb(microblaze_riscv_0_axi_periph_M02_AXI_WSTRB),
        .s_axi_wvalid(microblaze_riscv_0_axi_periph_M02_AXI_WVALID),
        .sys_clk_i(clk_wiz_0_clk_out2),
        .sys_rst(reset_inv_0_Res),
        .ui_clk(mig_7series_0_ui_clk),
        .ui_clk_sync_rst(mig_7series_0_ui_clk_sync_rst));
  assign reset_inv_0_Res = ~ reset;
  system_rst_clk_wiz_0_100M_1 rst_clk_wiz_0_100M
       (.aux_reset_in(1'b1),
        .bus_struct_reset(rst_clk_wiz_0_100M_bus_struct_reset),
        .dcm_locked(clk_wiz_0_locked),
        .ext_reset_in(reset_inv_0_Res),
        .mb_debug_sys_rst(mdm_1_debug_sys_rst),
        .mb_reset(rst_clk_wiz_0_100M_mb_reset),
        .peripheral_aresetn(rst_clk_wiz_0_100M_peripheral_aresetn),
        .slowest_sync_clk(microblaze_riscv_0_Clk));
  system_rst_mig_7series_0_81M_0 rst_mig_7series_0_81M
       (.aux_reset_in(1'b1),
        .dcm_locked(mig_7series_0_mmcm_locked),
        .ext_reset_in(mig_7series_0_ui_clk_sync_rst),
        .mb_debug_sys_rst(1'b0),
        .peripheral_aresetn(rst_mig_7series_0_81M_peripheral_aresetn),
        .slowest_sync_clk(mig_7series_0_ui_clk));
endmodule
