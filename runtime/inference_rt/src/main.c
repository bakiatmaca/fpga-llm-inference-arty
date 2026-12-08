/*
*
* main.c
*
* LQF Multi model inference runtime
*
* see runtime_config.h file to config
*
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <xil_printf.h>
#include <xil_types.h>
#include <math.h>
#include "platform.h"

#include "runtime_config.h" // model config

#include "common/constants.h"
#include "common/tensorfunc.h"
#include "common/model.h"
#include "hw/mv_hw.h"
#include "common/report.h"
#include "common/interactive.h"
#include "encoder/tok2.h"

void forward(TransformerWeights *tfWeights, LQFConfig *config, RTState *rtstate, int token, int pos) {

    // embeded loopup and dequant
    //0 = F32, 1 = I8, 2 = I4)
    if (config->qdesc[0].dtype == 0)
        memcpy(x, tfWeights->token_embedding[token], config->dim * sizeof(float32));
    else if (config->qdesc[0].dtype == 1)
        dequant_i8(x, (s8*)tfWeights->token_embedding + (config->dim * token), token, tfWeights->token_embedding_slptr, /*config->qdesc[0].group_size,*/ config->dim);
    else if (config->qdesc[0].dtype == 2)
        dequant_i4(x, (s8*)tfWeights->token_embedding + (config->dim / 2 * token), token, tfWeights->token_embedding_slptr, /*config->qdesc[0].group_size,*/ config->dim);
    else {        
        xil_printf("unknown token_embedding dtype\n\r");
        return;
    }
     
    int head_size = config->dim / config->n_heads;
    
    int kv_dim = (config->dim * config->n_kv_heads) / config->n_heads;
    int kv_mul = config->n_heads / config->n_kv_heads;
    float32 hs_sqrtf = sqrtf(head_size);

    // for rope
    //rope_prep(pos, head_size);
    rope_prep_v2(pos, head_size, config->rope_theta);

    for (int nl = 0; nl < config->n_layers; nl++) {

        // attention rmsnorm
        rmsnorm(xbf, x, (float32 *)tfWeights->rms_att_weight[nl], config->dim);
        
        // matvec h
        mv_hw_set_xf(xbf, config->dim);
        mv_hw_matmul_f(q, (s8*)tfWeights->wq[nl], nl, tfWeights->wq_slptr, config->dim, config->dim, MV_SRC_XF);
        mv_hw_matmul_f((float32*)rtstate->k_cache[nl][pos], (s8*)tfWeights->wk[nl], nl, tfWeights->wk_slptr, config->dim, kv_dim, MV_SRC_XF);
        mv_hw_matmul_f((float32*)rtstate->v_cache[nl][pos], (s8*)tfWeights->wv[nl], nl, tfWeights->wv_slptr, config->dim, kv_dim, MV_SRC_XF);

        // rope
        //rope_apply(q, (float32*)rtstate->k_cache[nl][pos], kv_dim, head_size);
        if (config->rope_layout == 1) {
            rope_apply_half(q, config->dim, head_size); 
            rope_apply_half((float32*)rtstate->k_cache[nl][pos], kv_dim, head_size); 
        } else { 
            rope_apply_pair(q, config->dim, head_size); 
            rope_apply_pair((float32*)rtstate->k_cache[nl][pos], kv_dim, head_size); 
        }

        // mv_hw_attention hardware accl    
        mv_hw_attention(NULL, q, (float32*)rtstate->k_cache[nl], (float32*)rtstate->v_cache[nl], pos, config->n_heads, head_size, kv_mul, hs_sqrtf);                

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
    if (config->qdesc[0].dtype == 0) { //0 = F32, 1 = I8, 2 = I4)
        xil_printf("unknown token_embedding dtype\n\r");
        return;
    } else if (config->qdesc[0].dtype == 1)
        mv_hw_matmul_i8cls_f(rtstate->logits, (s8*)tfWeights->token_embedding, tfWeights->token_embedding_slptr, config->dim, config->vocab_size);
    else if (config->qdesc[0].dtype == 2)
        mv_hw_matmul_i4_f(rtstate->logits, (s8*)tfWeights->token_embedding, tfWeights->token_embedding_slptr, config->dim, config->vocab_size);
}


void generate(TransformerWeights *tfWeights, LQFConfig *config, tok2_t *tokenizer, RTState *rtstate) {
    const size_t loop_c = 5; // test case 206, 40. 52 tok/s
    size_t token = 1;
    int tokens[loop_c];
    
    xil_printf("\n\r--------- Time ----------\n\r");
    xil_printf("Generate [loop %d]\n\r", loop_c);


    // timer counter
    uint64_t tfirstend = 0;
    uint64_t tlatest = 0;
    uint64_t tpenultimate = 0;    
    uint64_t t0 = cyc_now();
    
    size_t pos = 0;
    for (pos = 0; pos < loop_c; pos++) {        
        tpenultimate = cyc_now();
        
        forward(tfWeights, config, rtstate, token, pos);

        int nxt = (int)mv_hw_last_argmax(); // hw accl

        if (pos == 0)
            tfirstend =  cyc_now();
        
        /* if (nxt == 1) break; */

        tokens[pos] = nxt;
        token = nxt;
    }
    tlatest =  cyc_now();

    // stoping detla timer
    uint64_t d  = tlatest - t0;
    report_delta("Generate Time", d);
    report_delta("first Pos Time", tfirstend - t0);
    report_delta("latest Pos Time", tlatest - tpenultimate);
    report_delta("MV us/token", (unsigned)(mv_hw_total_cycles() / (pos)));
    xil_printf("Complated loop %d\n\r", pos);
    
    xil_printf("\n\rgen-tokens -> ");
    for (size_t i = 0; i < loop_c; i++) {        
        if (tokens[i] <= 0)
            break;
        xil_printf("%d ", tokens[i] );
    }
    xil_printf("\n\r");

    if (config->version < LQF_SUPPORTED_VERSION) // there is not tokenizer data at the DDR
        return;

    xil_printf("\n\rdecode-tokens -> ");
    uint32_t tl = 0;
    for (size_t i = 0; i < loop_c; i++) {        
        if (tokens[i] <= 0)
            break;
        const uint8_t *s = tok2_token(tokenizer, tokens[i], &tl);
        if (s)
            xil_printf("%s", s);
    }    
    xil_printf("\n\r");
}

void start_chat(TransformerWeights *tfWeights, LQFConfig *config, Tokenizer *tokenizer, RTState *rtstate, int max_turn) {
    s32 pos = 0;
    const int max_len = config->token_cfg.max_token_length;
    size_t input_size = 64;;
    xil_printf("\n\rAssistant Ready\n\r");
    while (1) {
        char text[input_size];
        xil_printf("(%d/%d) [User]: ", pos, config->seq_len);
        int ret = read_uart(text, input_size, 1);

        // input red error or empty promt
        if (ret <= 0) {
            xil_printf("\n\rExiting\n\r");
            break;
        }

#ifndef INF_USE_PROMT_TEMPLATE        
        // discard using tamplate
        char *prompt = text;
#else
        // using tamplate 
        size_t prompt_size = input_size + 16;
        char prompt[prompt_size];
        ret = concat(prompt, prompt_size,"[INST] ", text, " [/INST]");
        if (ret != 0) {
            xil_printf("\r\n[prompt reached max len, reset]\r\n");
            pos = 0;
            continue;
        }
#endif        

#if VERBODE_LOG == 1
        uint64_t t0 = cyc_now();
#endif
 
        int tokens[strlen(prompt) + 3];
        size_t n_tokens = encode(prompt, tokenizer, config, 1, 0, tokens);
        
        
        if (n_tokens >= 0 && pos + n_tokens >= config->seq_len) {
            xil_printf("\r\n[context full, reset]\r\n");
            pos = 0;
        }

        if (n_tokens < 0) {
            xil_printf("\n\rtok2_chat_prompt error\n\r");
            pos = 0;
            continue;
        }        
        
        xil_printf("\n\r[Assistant]: ");
        for (size_t i = 0; i < n_tokens; i++) {
            forward(tfWeights, config, rtstate, tokens[i], pos++);
            //xil_printf("[%d]", tokens[i] );
        }
        
#if VERBODE_LOG == 1
        uint64_t t1 = cyc_now();
#endif

        int next = (int)mv_hw_last_argmax(); // hw accl
        int prev = tokens[n_tokens - 1];
        int k = 0;
        while (next != config->token_cfg.BOS && next != config->token_cfg.EOS
               && k < max_turn && pos < config->seq_len) {
            
            char dtxt[max_len + 1];
            decode_chat(dtxt, max_len, config, tokenizer, prev, next);
            uart_puts((u8*)dtxt, strlen(dtxt)); // replace \n to \r\n

            prev = next;
            forward(tfWeights, config, rtstate, next, pos++);
            next = (int)mv_hw_last_argmax(); // hw accl
            k++;
        } 

#if VERBODE_LOG == 1
        uint64_t tf = cyc_now();
        xil_printf("\n\r\n\rDelta times [%d/%d in/out tokens]\n\r", n_tokens, k);
        report_delta("Total", tf - t0);
        report_delta("Prefill", t1 - t0);
        report_delta("Decoding", tf - t1);
#endif

        xil_printf("\n\r\n\r");
    }
}


void start_chatML(TransformerWeights *tfWeights, LQFConfig *config, tok2_t *tokenizer, RTState *rtstate, int max_turn) {
    s32 pos = 0;
    const size_t input_size = 384;
    const int scratch_size = input_size + 8;
    int promt_flag = TOK2_CHAT_FIRST; 
    
    u8 scratch[scratch_size];
    s32 tokens[input_size + 64]; // add 56 byte headroom
    
    const int max_ids = (int)(sizeof tokens / sizeof tokens[0]);
    
    int warmup = 1; // 1 enabled. Prefill for improvement in first response time ~4 sec
    
    xil_printf("\n\rAssistant Chat Mode\n\r");
    xil_printf("Enter an empty prompt to clear session. Press 'q' to cancel the current turn.\n\r\n\r");
    while (1) {
        if (warmup) { // Prefill for improvement in first response time ~4 sec
            pos = 0;
            int n_sys_tokens = tok2_chat_system(tokenizer, tokens, 0, max_ids);

            xil_printf("Assistant preparing ");;
            for (int i = 0; i < n_sys_tokens; i++) { // Prefill system promt
                uart_puts((const u8*)((i % 2 == 0)  ? "-\0" : "|\0"), 1); //put progress symbol   
                // forward
                forward(tfWeights, config, rtstate, tokens[i], pos++);
                uart_backspace(); // remove progres symbol 
            }
            xil_printf("OK\n\r\n\r");
            
            warmup = 0;
            promt_flag = TOK2_CHAT_CLOSE_EOS;
            continue;
        }

        u8 prompt[input_size];
        xil_printf("(%d/%d) [User]: ", pos, config->seq_len);
        int psize = read_uart(prompt, input_size, 1);            

        // input red error or empty promt
        if (psize <= 0) {
            xil_printf("\n\r\n\r[Clear session]\n\r\n\r");
            pos = 0;
            promt_flag = TOK2_CHAT_FIRST;
            continue;
        }
        
#if VERBODE_LOG == 1
        uint64_t t0 = cyc_now();
#endif

        int n_tokens = tok2_chat_prompt(tokenizer, prompt, psize, promt_flag, scratch, scratch_size, tokens, 0, max_ids);
        
        if (n_tokens >= 0 && pos + n_tokens >= config->seq_len) {
            xil_printf("\n\r[context full, reset]\n\r");
            pos = 0;
            
            n_tokens = tok2_chat_prompt(tokenizer, prompt, psize, TOK2_CHAT_FIRST, scratch, scratch_size, tokens, 0, max_ids);
        }

        if (n_tokens < 0) {
            xil_printf("\n\rtok2_chat_prompt error\n\r");
            pos = 0;
            promt_flag = TOK2_CHAT_FIRST;
            continue;
        }
        
        xil_printf("\n\r[Assistant]: ");
        for (int i = 0; i < n_tokens; i++) { // Prefill
            uart_puts((const u8*)((i % 2 == 0)  ? "-\0" : "|\0"), 1); //put progress symbol
            
            // forward
            forward(tfWeights, config, rtstate, tokens[i], pos++);
            
            uart_backspace(); // remove progres symbol 
        }

#if VERBODE_LOG == 1
        uint64_t t1 = cyc_now();
#endif

        int next = (int)mv_hw_last_argmax(); // hw accl
        int k = 0;
        uint32_t tl = 0;
        while (!tok2_is_special(tokenizer, next) && k < max_turn && pos < config->seq_len) { // Decoding
            
            const u8 *s = tok2_token(tokenizer, next, &tl);
            
            if (tl > 0)
                uart_puts(s, tl); // replace \n to \r\n
                        
            // forward
            forward(tfWeights, config, rtstate, next, pos++);
            
            next = (int)mv_hw_last_argmax(); // hw accl
            k++;
            
            if (key_press(0x71)) // press 'q' abort current turn
                break;
        }
        promt_flag = TOK2_CHAT_CLOSE_EOS;

#if VERBODE_LOG == 1
        uint64_t tf = cyc_now();
        xil_printf("\n\r\n\rDelta times [%d/%d in/out tokens]\n\r", n_tokens, k);
        report_delta("Total", tf - t0);
        report_delta("Prefill", t1 - t0);
        report_delta("Decoding", tf - t1);
#endif

        xil_printf("\n\r\n\r");
    }
}


int main() {
    xil_printf("%s %s\r\n", __DATE__, __TIME__);

    xil_printf("\r\n=== Multi Model Softcore with Hardware Acceleration LQF Inference Runtime (HW v6.1) ===\r\n\r\n");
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
    
    xil_printf("LQF Model Config magic: "); print_as_char(config.magic);
    xil_printf(", version: %u, header_size: %u, file_size: %u\n\r", config.version, config.header_size, config.file_size);

    //if (config.version !=2) {
    if (config.version != LQF_SUPPORTED_VERSION) {
        xil_printf("\n\rLQF VVERSION IS NOT 2 ABORT!.\n\r");
        return -1;
    }

    xil_printf("dim:%u, hidden_dim:%u, n_layers:%u, n_heads:%u, n_kv_heads:%u, vocab_size:%u, seq_len:%u, model_size:%u, reservedl:%u, ",
         config.dim, config.hidden_dim, config.n_layers, config.n_heads, config.n_kv_heads, 
         config.vocab_size, config.seq_len, config.model_size, config.reservedl);
    xil_printf("n_tensors:%u, rope_layout:%u ", config.n_tensors, config.rope_layout);
    print_float_log("rope_theta", config.rope_theta);
    print_float_log("norm_eps", config.norm_eps);

    if (config.version == 2) {
        xil_printf("\n\r\n\r");
        xil_printf("LQF Tokenizer Config magic: "); print_as_char(config.token_cfg.magic);
        xil_printf(", version: %u, header_size: %u, part_size: %u, ttype: %u, vocab_size: %d, max_token_length: %u, BOS: %d, EOS: %d, byte_base: %u, dummy_prefix: %d, score_off: %u, text_offset_off: %u, text: %u, sorted_txt_idx_off: %u, reserved: %u\n\r", 
        config.token_cfg.version, config.token_cfg.header_size, config.token_cfg.part_size, config.token_cfg.ttype, 
        config.token_cfg.vocab_size, config.token_cfg.max_token_length, config.token_cfg.BOS, config.token_cfg.EOS, 
        config.token_cfg.byte_base, config.token_cfg.dummy_prefix, config.token_cfg.score_off, config.token_cfg.text_offset_off,
        config.token_cfg.text, config.token_cfg.sorted_txt_idx_off, config.token_cfg.reserved);
    }
    
    /*
    xil_printf("\n\r---- Weights Scale -----\n\r");
    for (size_t i = 0; i < config.n_tensors; i++) {
        xil_printf("qd[%d] dtype: %u, scale_type: %u, group_size: %u, data_offset: %u, scale_offset: %u, reserved: %u\n\r", i,
        config.qdesc[i].dtype, config.qdesc[i].scale_type, config.qdesc[i].group_size,
        config.qdesc[i].data_offset, config.qdesc[i].scale_offset, config.qdesc[i].reserved);
    }
    */
    xil_printf("\n\r\n\r");
    
    TransformerWeights tfWeights = {0};
    // memory_map_weights
    size_t base_addr = memory_map_weights(&tfWeights, &config);
    
    // revise base address
    base_addr += DDR_BASE;
    size_t last_offset = 0;
    
    // runtime variable
    RTState rtstate = {0};
    int head_size = config.dim / config.n_heads;    
    int kv_dim = head_size * config.n_kv_heads;
    rtstate.k_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config.n_layers * config.seq_len * kv_dim);
    last_offset += config.n_layers * config.seq_len * kv_dim;

    rtstate.v_cache = (float32 (*)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_DIM])map_mem_float(base_addr, last_offset, config.n_layers * config.seq_len * kv_dim);
    last_offset += config.n_layers * config.seq_len * kv_dim;

    // logits
    rtstate.logits = (float32 (*))map_mem_float(base_addr, last_offset, config.vocab_size);
    last_offset += config.vocab_size;
    memset(rtstate.logits, 0, config.vocab_size * sizeof(float32));

    /* set HW work memory addr*/
    u64 hw_work_addr = (u64)base_addr + (((u64)last_offset * sizeof(float32) + 15ULL) & ~15ULL);  // 16 byte algined 64 KB
    mv_hw_init(hw_work_addr);


     // print addr
    xil_printf("-- State Data Address --\n\r");
    xil_printf("k_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.k_cache);
    xil_printf("v_cache addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.v_cache);
    xil_printf("Logit addr: 0x%08x\n\r", (u32)(uintptr_t)rtstate.logits);
    xil_printf("End of data block offset: 0x%08x\n\r", (u32)(uintptr_t)last_offset);
    xil_printf("HW working addr: 0x%08x\n\r", (u32)(uintptr_t)hw_work_addr);
    xil_printf("Latest Data Addr: 0x%08x\n\r", (u32)(uintptr_t)hw_work_addr + (64 * 1024) + 1024); // IP drive 64kb working space and 1kb headroom
    
   /*
    for (size_t p = 0; p < csize; p++) {
        //xil_printf("%c", (char)(*( text_arr + text_off_arr[logit_idx] + p)));
        //xil_printf("%c", (char)(*( text_arr + text_off_arr[logit_idx] + p)));
        
        //xil_printf("%c", (char)((*( text_arr + text_off_arr[logit_idx] + p)) >> (p * 8)) & 0xFF);
            
        //xil_printf("%c", (char)((text_arr[logit_idx] >> (p * 8)) & 0xFF));
        //xil_printf("%c", (char) (text_arr[logit_idx] + p));
    }
    
    //print_all_w_fl(&tfWeights, &config);    
    */

#if defined(MODEL_CHATML_TEMPLATE)
    if (config.token_cfg.ttype != 2) {
        xil_printf("UNSPORTED Tokonizer version\n\r");
        return 1;
    }

    tok2_t tokenizer;
    int ret = tok2_init(&tokenizer, (const void *)DDR_BASE + config.model_size, config.token_cfg.part_size, config.token_cfg.vocab_size);

    if (ret) {
        xil_printf("tok2_init error %d\n\r", ret);
        return 1;;
    }
        
    /* start chat */
    start_chatML(&tfWeights, &config, &tokenizer, &rtstate, 1024);

#elif defined(MODEL_CHAT_NO_TEMPLATE)
    
    Tokenizer tokenizer = {0};
    memory_map_tokenizer(&tokenizer, &config);
    
    /* start chat */
    start_chat(&tfWeights, &config, &tokenizer, &rtstate, 256);

#else

    /* generate */
    generate(&tfWeights, &config, &tokenizer, &rtstate);

#endif //MODEL_CHATML_TEMPLATE

    // dump DDR3 logits
    //Xil_DCacheFlushRange((UINTPTR)rtstate.logits, config.vocab_size * sizeof(float));
    
    cleanup_platform();
    return 0;
}
