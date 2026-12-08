/*
*
accl_stories15m_lqf_quant_infer.c
* Hardware acceleration emabled
*
* reference soft_stories15m_lqf_quant_infer.c
*
*/

#include <stddef.h>
#include <xil_printf.h>
#include <xil_types.h>

#include "runtime_config.h"

#include "platform.h"
#include "common/constants.h"
#include "common/tensorfunc.h"
#include "common/model.h"
#include "hw/mv_hw.h"
#include "common/report.h"

void forward(TransformerWeights *tfWeights, LQFConfig *config, RTState *rtstate, int token, int pos) {

    // embeded loopup and dequant
    dequant_i4(x, (s8*)tfWeights->token_embedding + (config->dim / 2 * token), token, tfWeights->token_embedding_slptr, /*config->qdesc[0].group_size,*/ config->dim);

    int head_size = config->dim / config->n_heads;
    int kv_dim = (config->dim * config->n_kv_heads) / config->n_heads;
    int kv_mul = config->n_heads / config->n_kv_heads;
    float32 hs_sqrtf = sqrtf(head_size);

    // for rope
    rope_prep(pos, head_size);

    for (int nl = 0; nl < config->n_layers; nl++) {

        // attention rmsnorm
        rmsnorm(xbf, x, (float32 *)tfWeights->rms_att_weight[nl], config->dim);
        
        // matvec h
        mv_hw_set_xf(xbf, config->dim);
        mv_hw_matmul_f(q, (s8*)tfWeights->wq[nl], nl, tfWeights->wq_slptr, config->dim, config->dim, MV_SRC_XF);
        mv_hw_matmul_f((float32*)rtstate->k_cache[nl][pos], (s8*)tfWeights->wk[nl], nl, tfWeights->wk_slptr, config->dim, kv_dim, MV_SRC_XF);
        mv_hw_matmul_f((float32*)rtstate->v_cache[nl][pos], (s8*)tfWeights->wv[nl], nl, tfWeights->wv_slptr, config->dim, kv_dim, MV_SRC_XF);

        // rope
        rope_apply(q, (float32*)rtstate->k_cache[nl][pos], kv_dim, head_size);

        // mv_hw_attention hardware accl    
        mv_hw_attention(NULL, q, (float32*)rtstate->k_cache[nl], (float32*)rtstate->v_cache[nl],
                pos, config->n_heads, head_size, kv_mul, hs_sqrtf);                

        // final matmul to get the output of the attention
        mv_hw_matmul_f(xb2, (s8*)tfWeights->wo[nl], nl, tfWeights->wo_slptr, config->dim, config->dim, MV_SRC_Y);
        residual(x, xb2, config->dim);

        // ffn rmsnorm
        rmsnorm(xbf, x, (float32*)tfWeights->rms_ffn_weight[nl], config->dim);
        
        // swiglu hardware accl
        mv_hw_set_xf(xbf, config->dim);
        mv_hw_swiglu_f(NULL, (s8*)tfWeights->w1[nl], (s8*)tfWeights->w3[nl], nl, tfWeights->w1_slptr, tfWeights->w3_slptr, config->dim, config->hidden_dim);

        // final matmul to get the output of the ffn
        mv_hw_matmul_f(xbf, (s8*)tfWeights->w2[nl], nl, tfWeights->w2_slptr, config->hidden_dim, config->dim, MV_SRC_Y);
        residual(x, xbf, config->dim);

    }  // for layer

    // final rmsnorm(
    rmsnorm(x, x, (float32*)tfWeights->rms_final_weight, config->dim);

    // W (d,n) @ x (n,) -> xout (d,)
    mv_hw_set_xf(x, config->dim);    
    mv_hw_matmul_i4_f(rtstate->logits, (s8*)tfWeights->token_embedding, tfWeights->token_embedding_slptr, config->dim, config->vocab_size);
    
}

int main() {
    
    xil_printf("%s %s\r\n", __DATE__, __TIME__);

    xil_printf("\r\n=== Softcore with Hardware Acceleration LQF Inference Runtime (Stories15M.lqf) (HW v6.1) ===\r\n\r\n");
#ifdef __OPTIMIZE__
    xil_printf("build: optimized\r\n\r\n");
#else
    xil_printf("build: -O0\r\n\r\n");
#endif

#ifdef HARDWARE_ACCELERATION
    xil_printf("HARDWARE_ACCELERATION is enabled\n\r");
#endif    
    
    init_platform();

    xil_printf("DDR_BASE addr: 0x%08x\n\r\n\r", DDR_BASE);
    xil_printf("Reading model data...\n\r\n\r");
    

    // read model header
    // dim 288, hidden_dim 768, n_layers 6, n_heads 6, n_kv_heads 6, vocab_size 32000, seq_len 256
    xil_printf("------- LQF Config -------\n\r");

    LQFConfig config = {0};
    size_t latest_offset = memory_map_config(&config);

    if (latest_offset <= 0) {
        xil_printf("Config cannot be read\n\r");
        return -1;
    }
    
    xil_printf("magic: "); print_as_char(config.magic);
    xil_printf(", version: %u, header_size: %u, file_size: %u\n\r", config.version, config.header_size, config.file_size);

    xil_printf("dim:%u, hidden_dim:%u, n_layers:%u, n_heads:%u, n_kv_heads:%u, vocab_size:%u, seq_len:%u, reservedl: %u, ",
         config.dim, config.hidden_dim, config.n_layers, config.n_heads, config.n_kv_heads, 
         config.vocab_size, config.seq_len, config.reservedl);

    xil_printf("n_tensors:%u, rope_layout:%u\n\r", config.n_tensors, config.rope_layout);
    print_float_log("rope_theta", config.rope_theta);
    print_float_log("norm_eps", config.norm_eps);
    xil_printf("\n\r\n\r");
    
    /*
    xil_printf("---- Weights Scale -----\n\r");
    for (size_t i = 0; i < config.n_tensors; i++) {
        xil_printf("qd[%d] dtype: %u, scale_type: %u, group_size: %u, data_offset: %u, scale_offset: %u, reserved: %u\n\r", i,
        config.qdesc[i].dtype, config.qdesc[i].scale_type, config.qdesc[i].group_size,
        config.qdesc[i].data_offset, config.qdesc[i].scale_offset, config.qdesc[i].reserved);
    }
    */
    
    xil_printf("\n\r");
    
    TransformerWeights tfWeights = {0};
    // memory_map_weights
    size_t base_addr = memory_map_weights(&tfWeights, &config);
    
    // revise base address
    base_addr += DDR_BASE;
    size_t last_offset = 0;
    

    // runtime variable
    RTState rtstate = {0};
    rtstate.k_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config.n_layers * config.seq_len * config.dim);
    last_offset += config.n_layers * config.seq_len * config.dim;

    rtstate.v_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config.n_layers * config.seq_len * config.dim);
    last_offset += config.n_layers * config.seq_len * config.dim;

    // logits
    rtstate.logits = (float32 (*))map_mem_float(base_addr, last_offset, config.vocab_size);
    last_offset += config.vocab_size;
    memset(rtstate.logits, 0, config.vocab_size * sizeof(float32));

    /* set HW work memory addr*/
    u64 hw_work_addr = (u64)base_addr + (((u64)last_offset * sizeof(float32) + 15ULL) & ~15ULL);  // 16 byte algined
    mv_hw_init(hw_work_addr);

     // print addr
    xil_printf("k_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.k_cache);
    xil_printf("v_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.v_cache);
    xil_printf("Logit addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.logits);
    xil_printf("End of data block offset: 0x%08x\n\r", (u32)(uintptr_t)last_offset);
    xil_printf("HW working addr: 0x%08x\n\r", (u32)(uintptr_t)hw_work_addr);

    //print_all_w_fl
    //print_all_w_fl(&tfWeights, &config);

    /* generate */
    const size_t loop_c = 52; // test case 206, 40. 52 tok/s
    size_t token = 1;
    int tokens[loop_c];
    
    xil_printf("\n\rGenerate [loop %d]\n\r", loop_c);

    // starting detla timer
    uint64_t t0 = cyc_now();
    uint64_t tf = 0;
    uint64_t tfd = 0;
    uint64_t tl = 0;
    uint64_t tld = 0;
    
    for (size_t i = 0; i < loop_c; i++) {
        if (i == 0)
            tf = cyc_now();
        tl =  cyc_now();
            
        forward(&tfWeights, &config, &rtstate, token, i);
        
        if (i == 0)
            tfd =  cyc_now();

        int nxt = (int)mv_hw_last_argmax(); // hw accl

        if (nxt == 1) {
             tld =  cyc_now();
            break;
        }

        if (i == loop_c - 1)
            tld =  cyc_now();
        
        tokens[i] = nxt;
        //out += decode(vocab, token, nxt)
        token = nxt;
    }

    // stoping detla timer
    uint64_t t1 = cyc_now();
    uint64_t d  = t1 - t0;
    report_delta("Generate Time", d);
    //xil_printf("mv us/token: %u\r\n", (unsigned)(mv_hw_total_cycles() * 11u / 1000u / 40u));
    report_delta("first pos Time", tfd - tf);
    report_delta("latest pos Time", tld - tl);
    
    xil_printf("\n\rgen-tokens -> ");
    for (size_t i = 0; i < loop_c; i++) {        
        if (tokens[i] <= 0)
            break;
        xil_printf("%d ", tokens[i] );
    }
    xil_printf("\n\r");

    // for DDR dump to binary file
    //Xil_DCacheFlushRange((UINTPTR)rtstate.logits, config.vocab_size * sizeof(float));
    
    cleanup_platform();
    return 0;
}