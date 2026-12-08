/*
*
* soft_base_stories15m_infer.c
* Full softcore base variant
*
* Python reference base_static_stories15m_infer.py
*
*/

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <xil_types.h>
#include "platform.h"
#include "xil_printf.h"
#include "xil_cache.h"
#include "xparameters.h"
#include "math.h"

#include "runtime_config.h"

#include "common/constants.h"
#include "common/tensorfunc.h"
#include "common/report.h"


typedef struct {
    int dim; // transformer dimension
    int hidden_dim; // for ffn layers
    int n_layers; // number of layers
    int n_heads; // number of query heads
    int n_kv_heads; // number of key/value heads
    int vocab_size; // vocabulary size
    int seq_len; // max sequence length
} Config;

/* model data struct on stories15M.bin file
"token_embedding": (32000, 288),
"rms_att":   (6, 288),
"wq":        (6, 288, 288),
"wk":        (6, 288, 288),
"wv":        (6, 288, 288),
"wo":        (6, 288, 288),
"rms_ffn":   (6, 288),
"w1":        (6, 768, 288),
"w2":        (6, 288, 768),
"w3":        (6, 768, 288),
"rms_final": (288,),
"skip":      (256, 48),
*/
typedef struct {
    // token embedding table
    float (*token_embedding)[MODEL_CONFIG_DIM]; // (vocab_size, dim)

    // weights for rmsnorms
    float (*rms_att_weight)[MODEL_CONFIG_DIM]; // (layer, dim) rmsnorm weights
    float (*rms_ffn_weight)[MODEL_CONFIG_DIM]; // (layer, dim)
    
    
    // head_size = dim * n_heads
    float (*wq)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_heads * head_size)
    float (*wk)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_KV_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_kv_heads * head_size)
    float (*wv)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_KV_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_kv_heads * head_size)
    float (*wo)[MODEL_CONFIG_N_HEADS * MODEL_CONFIG_HEAD_SIZE][MODEL_CONFIG_DIM]; // (layer, n_heads * head_size, dim)
    
    // weights for ffn
    float (*w1)[MODEL_CONFIG_HIDDEN_DIN][MODEL_CONFIG_DIM]; // (layer, hidden_dim, dim)
    float (*w2)[MODEL_CONFIG_DIM][MODEL_CONFIG_HIDDEN_DIN]; // (layer, dim, hidden_dim)
    float (*w3)[MODEL_CONFIG_HIDDEN_DIN][MODEL_CONFIG_DIM]; // (layer, hidden_dim, dim)
    // final rmsnorm
    float (*rms_final_weight); // (dim,)
    
} SimpleTransformerWeights;


size_t memory_map_weights_bin_file(SimpleTransformerWeights *tfWeights, Config *config) {
    size_t offset = MF_CONFIG_HEADER_SIZE; // file header size 28 byte
    
    // token_embedding_table (vocab_size,* dim)
    tfWeights->token_embedding = (float (*)[config->dim])map_mem_float(DDR_BASE, offset, config->vocab_size * config->dim);
    offset += config->vocab_size * config->dim;
    
    // rms_att_weight (layer, dim) rmsnorm weights
    tfWeights->rms_att_weight = (float (*)[config->dim])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim);
    offset += config->n_layers * config->dim;
    
    // wq (layer, dim, n_heads * head_size)
    tfWeights->wq = (float (*)[config->dim][config->n_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim * (config->n_heads * MODEL_CONFIG_HEAD_SIZE));
    offset += config->n_layers * config->dim * (config->n_heads * MODEL_CONFIG_HEAD_SIZE);
    
    // wk (layer, dim, n_kv_heads * head_size)
    tfWeights->wk = (float (*)[config->dim][config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE));
    offset += config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE);
    
    // wv (layer, dim, n_kv_heads * head_size)
    tfWeights->wv = (float (*)[config->dim][config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE));
    offset += config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE);
    
    // wo (layer, n_heads * head_size, dim)
    tfWeights->wo = (float (*)[config->n_heads * MODEL_CONFIG_HEAD_SIZE][config->dim])map_mem_float(DDR_BASE, offset, config->n_layers * (config->n_heads * MODEL_CONFIG_HEAD_SIZE) * config->dim);
    offset += config->n_layers * (config->n_heads * MODEL_CONFIG_HEAD_SIZE) * config->dim;

    // rms_ffn (layer, dim)
    tfWeights->rms_ffn_weight = (float (*)[config->dim])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim);
    offset += config->n_layers * config->dim;

    // w1 (layer, hidden_dim, dim)
    tfWeights->w1 = (float (*)[config->hidden_dim][config->dim])map_mem_float(DDR_BASE, offset, config->n_layers * config->hidden_dim * config->dim);
    offset += config->n_layers * config->hidden_dim * config->dim;

    // w2 (layer, dim, hidden_dim)
    tfWeights->w2 = (float (*)[config->dim][config->hidden_dim])map_mem_float(DDR_BASE, offset, config->n_layers * config->dim * config->hidden_dim);
    offset += config->n_layers * config->dim * config->hidden_dim;

    // w3 (layer, hidden_dim, dim)
    tfWeights->w3 = (float (*)[config->hidden_dim][config->dim])map_mem_float(DDR_BASE, offset, config->n_layers * config->hidden_dim * config->dim);
    offset += config->n_layers * config->hidden_dim * config->dim;

    // (dim,)
    tfWeights->rms_final_weight = (float (*))map_mem_float(DDR_BASE, offset, config->dim);
    offset += config->dim;

    return offset;
}


void forward(SimpleTransformerWeights *tfWeights, Config *config, RTState *rtstate, int token, int pos) {
    // embedded
    memcpy(x, tfWeights->token_embedding[token], config->dim * sizeof(float));

    
    int head_size = config->dim / config->n_heads;
    int kv_dim = (config->dim * config->n_kv_heads) / config->n_heads;
    int kv_mul = config->n_heads / config->n_kv_heads;
    float hs_sqrtf = sqrtf(head_size);

    // for rope
    rope_prep(pos, head_size);

    for (int nl = 0; nl < config->n_layers; nl++) {

        // kv cache layer offset for convenience
        int nloffet = nl * config->seq_len * config->dim;
        
        // attention rmsnorm
        rmsnorm(xb, x, tfWeights->rms_att_weight[nl], config->dim);
        
        // matvec
        matmul(q, xb, (float*)tfWeights->wq[nl], config->dim, config->dim);
        matmul((float*)rtstate->k_cache[nl][pos], xb, (float*)tfWeights->wk[nl], config->dim, kv_dim);
        matmul((float*)rtstate->v_cache[nl][pos], xb, (float*)tfWeights->wv[nl], config->dim, kv_dim);
        
        // rope
        rope_apply(q, (float*)rtstate->k_cache[nl][pos], kv_dim, head_size);
        
        //head
        for (int h = 0; h < config->n_heads; h++) {
            // get the query vector for this head
            // iterate over all timesteps, including the current one
            for (int t = 0; t <= pos; t++) {
                // get the key vector for this head and at this timestep
                float* cq = q + h * head_size;
                //k_cache = np.zeros((6, 256, 288), dtype=np.float32)
                float* ck = (float*)rtstate->k_cache + nloffet + t * kv_dim + (h / kv_mul) * head_size;
                // calculate the attention score as the dot product of q and k
                float score = 0.0f;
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
            float* cxb = xb + h * head_size;
            memset(cxb, 0, head_size * sizeof(float));
            for (int t = 0; t <= pos; t++) {
                // get the value vector for this head and at this timestep
                float* cv = (float*)rtstate->v_cache + nloffet + t * kv_dim + (h / kv_mul) * head_size;
                // get the attention weight for this timestep
                for (int y = 0; y < head_size; y++) {
                    cxb[y] += att[t] * cv[y];
                }
            }
        } // head
        
        // final matmul to get the output of the attention
        matmul(xb2, xb, (float*)tfWeights->wo[nl], config->dim, config->dim);
        residual(x, xb2, config->dim);

        // ffn rmsnorm
        rmsnorm(xb, x, (float*)tfWeights->rms_ffn_weight[nl], config->dim);

        // first calculate self.w1(x) and self.w3(x)
        matmul(hb, xb, (float*)tfWeights->w1[nl], config->dim, config->hidden_dim);
        matmul(hb2, xb, (float*)tfWeights->w3[nl], config->dim, config->hidden_dim);
        
        // swiglu
        swiglu(hb, hb2, config->hidden_dim);
        
        // final matmul to get the output of the ffn
        matmul(xb, hb, (float*)tfWeights->w2[nl], config->hidden_dim, config->dim);
        residual(x, xb, config->dim);
        
    }// for layer
    
    // final rmsnorm
    rmsnorm(x, x, tfWeights->rms_final_weight, config->dim);
    
    // W (d,n) @ x (n,) -> xout (d,)
    matmul(rtstate->logits, x, (float*)tfWeights->token_embedding, config->dim, config->vocab_size);
}


int main() {
    
    xil_printf("%s %s\r\n", __DATE__, __TIME__);

    xil_printf("\r\n=== SoftCore Inference Runtime (stories15M.bin) ===\r\n\r\n");
#ifdef __OPTIMIZE__
    xil_printf("build: optimized\r\n\r\n");
#else
    xil_printf("build: -O0\r\n\r\n");
#endif
    
    init_platform();

    xil_printf("Reading model data...\n\r");
    xil_printf("DDR_BASE: %u\n\r\n\r", DDR_BASE);

    // read model header
    // dim 288, hidden_dim 768, n_layers 6, n_heads 6, n_kv_heads 6, vocab_size 32000, seq_len 256
    xil_printf("------- Model Config -------\n\r");
    
    Config *config = (Config*)map_mem_u32(DDR_BASE, 0, MF_CONFIG_HEADER_SIZE);
        xil_printf("dim:%u, hidden_dim:%u, n_layers:%u, n_heads:%u, n_kv_heads:%u, vocab_size:%u, seq_len:%u\n\r\n\r",
         config->dim, config->hidden_dim, config->n_layers, config->n_heads, config->n_kv_heads, 
         config->vocab_size, config->seq_len);

    SimpleTransformerWeights tfWeights = {0};
    // memory_map_weights
    size_t base_addr = memory_map_weights_bin_file(&tfWeights, config);
    
    // revise base address
    base_addr += DDR_BASE;
    size_t last_offset = 0;
    
    // runtime variable
    RTState rtstate = {0};
    int head_size = config->dim / config->n_heads;    
    int kv_dim = head_size * config->n_kv_heads;
    rtstate.k_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config->n_layers * config->seq_len * kv_dim);
    last_offset += config->n_layers * config->seq_len * kv_dim;

    rtstate.v_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config->n_layers * config->seq_len * kv_dim);
    last_offset += config->n_layers * config->seq_len * kv_dim;

    // logits
    rtstate.logits = (float32 (*))map_mem_float(base_addr, last_offset, config->vocab_size);
    last_offset += config->vocab_size;
    memset(rtstate.logits, 0, config->vocab_size * sizeof(float32));

    // print addr
    xil_printf("-- State Data Address --\n\r");
    xil_printf("k_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.k_cache);
    xil_printf("v_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.v_cache);
    xil_printf("Logit addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.logits);
    xil_printf("End of data block offset: 0x%08x\n\r", (u32)(uintptr_t)last_offset);

    //print_all_w_fl
    //print_all_w_fl(&tfWeights, config);

    // generate
    xil_printf("\n\rgenerate...\n\r");
    
    const size_t loop_c = 40;
    size_t token = 1;
    
    int tokens[loop_c];

    for (size_t i = 0; i < loop_c; i++) {
        forward(&tfWeights, config, &rtstate, token, i);

        int nxt = argmax(rtstate.logits, config->vocab_size);
        
        tokens[i] = nxt;
        token = nxt;
    }

    xil_printf("gen-tokens:-> ");
    for (size_t i = 0; i < loop_c; i++) {        
        xil_printf("%d ", tokens[i] );
    }
    xil_printf("\n\r");

    // for DDR dump to binary file
    //Xil_DCacheFlushRange((UINTPTR)rtstate.logits, config->vocab_size * sizeof(float));

    cleanup_platform();
    return 0;
}