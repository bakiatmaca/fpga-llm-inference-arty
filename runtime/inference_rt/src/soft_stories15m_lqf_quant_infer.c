/*
*
soft_stories15m_lqf_quant_infer.c
* Full softcore
*
* Python reference stories15m_lqf_quant.py
*
*/
 

#include <stddef.h>
#include <xil_printf.h>
#include <xil_types.h>
#include <math.h>
#include "platform.h"

#include "runtime_config.h"
#include "constants.h"
#include "common/tensorfunc.h"
#include "common/model.h"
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
        // kv cache layer offset for convenience
        int nloffet = nl * config->seq_len * config->dim;
        
        // attention rmsnorm
        rmsnorm(xbf, x, (float32 *)tfWeights->rms_att_weight[nl], config->dim);
        
        // i8 quant act
        quant_i8(xb, sx, xbf, config->dim);
        
        // matvec h
        matmul_i8_qx(q, xb, sx, (s8 *)tfWeights->wq[nl], nl, tfWeights->wq_slptr, /*config->qdesc[2].group_size,*/ config->dim, config->dim);
        matmul_i8_qx((float32*)rtstate->k_cache[nl][pos], xb, sx, (s8*)tfWeights->wk[nl], nl, tfWeights->wk_slptr, /*config->qdesc[3].group_size,*/ config->dim, kv_dim);
        matmul_i8_qx((float32*)rtstate->v_cache[nl][pos], xb, sx, (s8*)tfWeights->wv[nl], nl, tfWeights->wv_slptr, /*config->qdesc[4].group_size,*/ config->dim, kv_dim);

        // rope
        rope_apply(q, (float32*)rtstate->k_cache[nl][pos], kv_dim, head_size);

        //head
        for (int h = 0; h < config->n_heads; h++) {
            // get the query vector for this head
            // iterate over all timesteps, including the current one
            
            for (int t = 0; t <= pos; t++) {
                // get the key vector for this head and at this timestep
                float32* cq = q + h * head_size;
                //k_cache = np.zeros((6, 256, 288), dtype=np.float32)
                float32* ck = (float32*)rtstate->k_cache + nloffet + t * kv_dim + (h / kv_mul) * head_size;
                // calculate the attention score as the dot product of q and k
                float32 score = 0.0f;
                for (int y = 0; y < head_size; y++) {
                    score += cq[y] * ck[y];
                }
                score /= hs_sqrtf;
                // save the score to the attention buffer
                att[t] = score;
            }

            // softmax the scores to get attention weights, from 0..pos inclusively
            softmax(att, pos + 1);

            // weighted sum of the values, store back into xb
            float32* cxb = xbf + h * head_size;
            memset(cxb, 0, head_size * sizeof(float32));
            for (int t = 0; t <= pos; t++) {
                // get the value vector for this head and at this timestep
                float32* cv = (float32*)rtstate->v_cache + nloffet + t * kv_dim + (h / kv_mul) * head_size;
                // get the attention weight for this timestep
                for (int y = 0; y < head_size; y++) {
                    cxb[y] += att[t] * cv[y];
                }
            }
        } // head

        // final matmul to get the output of the attention
        quant_i8(xb, sx, xbf, config->dim);
        matmul_i8_qx(xb2, xb, sx, (s8*)tfWeights->wo[nl], nl, tfWeights->wo_slptr, /*config->qdesc[5].group_size,*/  config->dim, config->dim);        
        residual(x, xb2, config->dim);

        // ffn rmsnorm
        rmsnorm(xbf, x, (float32*)tfWeights->rms_ffn_weight[nl], config->dim);
        // i8 quant act
        quant_i8(xb, sx, xbf, config->dim);

        // first calculate self.w1(x) and self.w3(x)
        matmul_i8_qx(hb, xb, sx, (s8*)tfWeights->w1[nl], nl, tfWeights->w1_slptr, /*config->qdesc[7].group_size,*/ config->dim, config->hidden_dim);
        matmul_i8_qx(hb2, xb, sx, (s8*)tfWeights->w3[nl], nl, tfWeights->w3_slptr, /*config->qdesc[9].group_size,*/  config->dim, config->hidden_dim);

        // swiglu
        swiglu(hb, hb2, config->hidden_dim);

        // i8 quant act
        quant_i8(xbf, sx, hb, config->hidden_dim);
        // final matmul to get the output of the ffn
        matmul_i8_qx(xbf, xbf, sx, (s8*)tfWeights->w2[nl], nl, tfWeights->w2_slptr, /*config->qdesc[8].group_size,*/  config->hidden_dim, config->dim);
        residual(x, xbf, config->dim);
        
    }  // for layer

    // final rmsnorm(
    rmsnorm(x, x, (float32*)tfWeights->rms_final_weight, config->dim);
    // i8 quant act
    quant_i8(xb, sx, x, config->dim);

    // W (d,n) @ x (n,) -> xout (d,)
    matmul_i4_qx(rtstate->logits, xb, sx, (s8*)tfWeights->token_embedding, tfWeights->token_embedding_slptr, /*config->qdesc[0].group_size,*/ config->dim, config->vocab_size);
}

int main() {
    
    xil_printf("%s %s\r\n", __DATE__, __TIME__);

    xil_printf("\r\n=== SoftCore Inference Runtime LQF ===\r\n\r\n");
#ifdef __OPTIMIZE__
    xil_printf("build: optimized\r\n\r\n");
#else
    xil_printf("build: -O0\r\n\r\n");
#endif

#ifdef ACT_INT8_QUANT
    xil_printf("ACT_INT8_QUANT is enabled\n\r");
#endif    
    
    init_platform();

    xil_printf("Reading model data...\n\r");
    xil_printf("DDR_BASE: 0x%08x\n\r\n\r", DDR_BASE);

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

    // print addr
    xil_printf("k_cache %08x\n\r", (u32)(uintptr_t)rtstate.k_cache);
    xil_printf("v_cache %08x\n\r", (u32)(uintptr_t)rtstate.v_cache);
    xil_printf("ddr_logit_addr %08x\n\r", (u32)(uintptr_t)rtstate.logits);

    //print_all_w_fl
    //print_all_w_fl(&tfWeights, &config);

    // generate
    xil_printf("\n\rgenerate...\n\r");
    
    const size_t loop_c = 20;
    size_t token = 1;
    
    int tokens[loop_c];

    for (size_t i = 0; i < loop_c; i++) {
        forward(&tfWeights, &config, &rtstate, token, i);

        int nxt = argmax(rtstate.logits, config.vocab_size);
        if (nxt == 1)
            break;
        
        tokens[i] = nxt;
        //out += decode(vocab, token, nxt)
        token = nxt;
    }

    xil_printf("gen-tokens:-> ");
    for (size_t i = 0; i < loop_c; i++) {        
        xil_printf("%d ", tokens[i] );
    }
    xil_printf("\n\r");

    // for DDR dump to binary file
    Xil_DCacheFlushRange((UINTPTR)rtstate.logits, config.vocab_size * sizeof(float));
    
    cleanup_platform();
    return 0;
}