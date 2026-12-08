#ifndef SLM_MODEL_H
#define SLM_MODEL_H

#include <stddef.h>
#include <xil_cache.h>
#include <xil_printf.h>
#include "constants.h"
#include "quant.h"

typedef struct {
    u32 magic; // magic value LQT1
    u32 version; // 1
    u32 header_size; // 64
    u32 part_size; // size pf tokenizer part
    u32 ttype; //1 = llama2.c (SentencePiece style BPE)
    int32_t vocab_size; // 32.000 (it must be same LQF header)
    u32 max_token_length; // 27
    int32_t BOS; // 1
    int32_t EOS; // 2
    u32 byte_base; // first byte is token id 3 (<0x00>…<0xFF> = 3…258)
    int32_t dummy_prefix; // -1 not exist ex: 29871 (" ")
    u32 score_off; // score offset
    u32 text_offset_off; // text offset offset
    u32 text; // text !Attention pointer must be u8 (uint8_t)
    u32 sorted_txt_idx_off; // sorted text index offset
    u32 reserved; // 0
} TokenizerConfig; // LQF version 2

typedef struct {
    u8   dtype;         // 0=F32, 1=I8, 2=I4
    u8   scale_type;    // 0=not, 1=F32
    u16  group_size;    // if no scale 0
    u32  data_offset;   // from file header
    u32  scale_offset;  // if no scale  0
    u32  reserved;      // 0
} QDesc;

typedef struct {
    u32 magic; // magic value LQF1L
    u32 version;
    u32 header_size; // 256
    u32 file_size;
    
    s32 dim; // transformer dimension
    s32 hidden_dim; // for ffn layers    
    s32 n_layers; // number of layers
    s32 n_heads; // number of query heads
    s32 n_kv_heads; // number of key/value heads
    s32 vocab_size; // vocabulary size
    s32 seq_len; // max sequence length
    
    float32 rope_theta;
    float32 norm_eps;
    u32 rope_layout;
    u32 n_tensors;
    u32 model_size; // version 1 reservedf, version 2 model_size
    
    QDesc (*qdesc); // offset 64,each one 16 bytes
    u32  reservedl; // 0

    TokenizerConfig token_cfg; // only version >= 2
} LQFConfig;

typedef struct {
    s8* q;    // quantized values
    float32* s; // scaling factors
} QuantizedTensor;

/* model struct on stories15M.bin file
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
    s8 (*token_embedding)[MODEL_CONFIG_DIM]; // (vocab_size, dim)
    float32 (*token_embedding_slptr);

    // weights for rmsnorms
    float32 (*rms_att_weight)[MODEL_CONFIG_DIM]; // (layer, dim) rmsnorm weights
    //float32 (*rms_att_weight_slptr);
    
    float32 (*rms_ffn_weight)[MODEL_CONFIG_DIM]; // (layer, dim)
    //float32 (*rms_ffn_weight_slptr);
    
    // head_size = dim * n_heads
    s8 (*wq)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_heads * head_size)
    float32 (*wq_slptr);
    s8 (*wk)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_KV_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_kv_heads * head_size)
    float32 (*wk_slptr);
    s8 (*wv)[MODEL_CONFIG_DIM][MODEL_CONFIG_N_KV_HEADS * MODEL_CONFIG_HEAD_SIZE]; // (layer, dim, n_kv_heads * head_size)
    float32 (*wv_slptr);
    s8 (*wo)[MODEL_CONFIG_N_HEADS * MODEL_CONFIG_HEAD_SIZE][MODEL_CONFIG_DIM]; // (layer, n_heads * head_size, dim)
    float32 (*wo_slptr);
    
    // weights for ffn
    s8 (*w1)[MODEL_CONFIG_HIDDEN_DIN][MODEL_CONFIG_DIM]; // (layer, hidden_dim, dim)
    float32 (*w1_slptr);
    s8 (*w2)[MODEL_CONFIG_DIM][MODEL_CONFIG_HIDDEN_DIN]; // (layer, dim, hidden_dim)
    float32 (*w2_slptr);
    s8 (*w3)[MODEL_CONFIG_HIDDEN_DIN][MODEL_CONFIG_DIM]; // (layer, hidden_dim, dim)
    float32 (*w3_slptr);
    
    // final rmsnorm
    float32 (*rms_final_weight); // (dim,)
    //float32 (*rms_final_weight_slptr);
    
} TransformerWeights;

typedef struct {
    float32 (*k_cache)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_KV_DIM];
    float32 (*v_cache)[MODEL_CONFIG_SEQ_LEN][MODEL_CONFIG_KV_DIM];
    float32 (*logits);
} RTState;


typedef struct {
    float32 (*score); // vocab_size
    u32 (*txt_idx_off); // vocab_size
    u32 (*text_off); // vocab_size + 1
    u8 (*text); // vocab_size
} Tokenizer;


void read_mem(u32 base_addr, u32 offset, size_t len, u32 *buffer) {
    uintptr_t begin_addr = base_addr + offset;
    
    Xil_DCacheInvalidateRange(begin_addr, len);
    
    const volatile u32 *addr = (const volatile u32*)begin_addr;

    // uint32_t = 4 bytes
    for (size_t i=0; i < len / sizeof(u32); i++) {
        buffer[i] = addr[i];
    }
}

const volatile s8* map_mem_raw(uintptr_t base_addr, u32 offset, size_t len) {
    // s8 as raw data type
    uintptr_t begin_addr = base_addr + offset;
    
    Xil_DCacheInvalidateRange(begin_addr, len * sizeof(s8));
    
    return (const volatile s8*)begin_addr;
}


const volatile u32* map_mem_u32(uintptr_t base_addr, u32 offset, size_t len) {
    uintptr_t begin_addr = base_addr + (offset * sizeof(u32));
    
    Xil_DCacheInvalidateRange(begin_addr, len * sizeof(u32));
    
    return (const volatile u32*)begin_addr;
}

const volatile float32* map_mem_float(uintptr_t base_addr, u32 offset, size_t len) {
    uintptr_t begin_addr = base_addr + (offset * sizeof(float32));
    
    Xil_DCacheInvalidateRange(begin_addr, len * sizeof(float32));

    return (const volatile float32*)begin_addr;
}

size_t memory_map_weights(TransformerWeights *tfWeights, LQFConfig *config) {
    tfWeights->token_embedding = (s8 (*)[config->dim])map_mem_raw(DDR_BASE, config->qdesc[0].data_offset, config->vocab_size * config->dim);
    tfWeights->token_embedding_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[0].scale_offset, sizeof(float32));

    tfWeights->rms_att_weight = (float32 (*)[config->dim])map_mem_raw(DDR_BASE, config->qdesc[1].data_offset, config->n_layers * config->dim);

    tfWeights->wq = (s8 (*)[config->dim][config->n_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_raw(DDR_BASE, config->qdesc[2].data_offset, config->n_layers * config->dim * (config->n_heads * MODEL_CONFIG_HEAD_SIZE));
    tfWeights->wq_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[2].scale_offset, sizeof(float32));

    tfWeights->wk = (s8 (*)[config->dim][config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_raw(DDR_BASE, config->qdesc[3].data_offset, config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE));
    tfWeights->wk_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[3].scale_offset, sizeof(float32));

    tfWeights->wv = (s8 (*)[config->dim][config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE])map_mem_raw(DDR_BASE, config->qdesc[4].data_offset, config->n_layers * config->dim * (config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE));
    tfWeights->wv_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[4].scale_offset, sizeof(float32));
    
    tfWeights->wo = (s8 (*)[config->n_heads * MODEL_CONFIG_HEAD_SIZE][config->dim])map_mem_raw(DDR_BASE, config->qdesc[5].data_offset, config->n_layers * (config->n_heads * MODEL_CONFIG_HEAD_SIZE) * config->dim);
    tfWeights->wo_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[5].scale_offset, sizeof(float32));
    
    tfWeights->rms_ffn_weight = (float32 (*)[config->dim])map_mem_raw(DDR_BASE, config->qdesc[6].data_offset, config->n_layers * config->dim);
    
    tfWeights->w1 = (s8 (*)[config->hidden_dim][config->dim])map_mem_raw(DDR_BASE, config->qdesc[7].data_offset, config->n_layers * config->hidden_dim * config->dim);
    tfWeights->w1_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[7].scale_offset, sizeof(float32));
    
    tfWeights->w2 = (s8 (*)[config->dim][config->hidden_dim])map_mem_raw(DDR_BASE, config->qdesc[8].data_offset, config->n_layers * config->dim * config->hidden_dim);
    tfWeights->w2_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[8].scale_offset, sizeof(float32));
    
    tfWeights->w3 = (s8 (*)[config->hidden_dim][config->dim])map_mem_raw(DDR_BASE, config->qdesc[9].data_offset, config->n_layers * config->hidden_dim * config->dim);
    tfWeights->w3_slptr = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[9].scale_offset, sizeof(float32));
    
    tfWeights->rms_final_weight = (float32 (*))map_mem_raw(DDR_BASE, config->qdesc[10].data_offset, config->dim);
    
    return config->file_size;
}

size_t memory_map_tokenizer(Tokenizer *tokenizer, LQFConfig *config) {
    tokenizer->score = (float32 (*))map_mem_raw(DDR_BASE + config->model_size, config->token_cfg.score_off, config->vocab_size);;
    tokenizer->txt_idx_off = (u32 (*))map_mem_raw(DDR_BASE + config->model_size, config->token_cfg.sorted_txt_idx_off, config->vocab_size);;
    tokenizer->text_off = (u32 (*))map_mem_raw(DDR_BASE + config->model_size, config->token_cfg.text_offset_off, config->vocab_size + 1);;
    tokenizer->text = (u8 (*))map_mem_raw(DDR_BASE + config->model_size, config->token_cfg.text, config->vocab_size);;
    
    return config->file_size;
}


size_t decode(char *txt, size_t size, Tokenizer *tokenizer, int token) {
    size_t csize = tokenizer->text_off[token + 1] - tokenizer->text_off[token] - 1;
    
    if (size < csize)
        return -1;
    
    memcpy(txt, tokenizer->text + (tokenizer->text_off[token]), csize);
    txt[csize] = '\0';
    
    return csize;
}


size_t decode_chat(char *txt, size_t size, LQFConfig *config, Tokenizer *tk, int prev, int token) {
    if (size == 0) 
        return -1;
    
    txt[0] = '\0';
    
    if (token < 0 || token >= config->token_cfg.vocab_size)
        return -1;
    
    if (token >= (int)config->token_cfg.byte_base && 
        token <= (int)config->token_cfg.byte_base + 255) {   /* <0xXX> */
        
        if (size < 2) 
            return -1;
        
        txt[0] = (char)(token - config->token_cfg.byte_base);
        txt[1] = '\0';
        
        return 1;
    }
    
    const char *p = (char *)(tk->text + tk->text_off[token]);
    size_t n = tk->text_off[token + 1] - tk->text_off[token] - 1;
    
    if (prev == config->token_cfg.BOS && n > 0 && p[0] == ' ') { 
        p++; 
        n--; 
    }
    
    if (n + 1 > size) 
        return -1;
    
    memcpy(txt, p, n);
    
    txt[n] = '\0';
    
    return n;
}

size_t memory_map_config(LQFConfig *config) {
    size_t offset = 0x000000;
    
    size_t csize = 4; // reading magic, version, header_size, file_size
    const volatile u32* refu32 = (const volatile u32*)map_mem_u32(DDR_BASE, 0, csize);
    config->magic = (s32)*(refu32++);
    config->version = (s32)*(refu32++);
    config->header_size = (s32)*(refu32++);
    config->file_size = (s32)*(refu32++);
    
    offset += csize;
    csize = 7; // reading dim, hidden_dim, n_layers, n_heads, n_kv_heads, vocab_size, seq_len
    refu32 = (const volatile u32*)map_mem_u32(DDR_BASE, offset, csize);
    
    config->dim = (s32)*(refu32++);
    config->hidden_dim = (s32)*(refu32++);
    config->n_layers = (s32)*(refu32++);
    config->n_heads = (s32)*(refu32++);
    config->n_kv_heads = (s32)*(refu32++);
    config->vocab_size = (s32)*(refu32++);
    config->seq_len = (s32)*(refu32++);

    offset += csize;
    csize = 2; // reading rope_theta, norm_eps
    const volatile float32* reffloat32 = (const volatile float32*)map_mem_u32(DDR_BASE, offset, csize);
    
    config->rope_theta = (float32)*(reffloat32++);
    config->norm_eps = (float32)*(reffloat32++);
    
    offset += csize;
    csize = 3; // reading rope_layout, n_tensors, reservedf
    refu32 = (const volatile u32*)map_mem_u32(DDR_BASE, offset, csize);
    
    config->rope_layout = (u32)*(refu32++);
    config->n_tensors = (u32)*(refu32++);
    config->model_size = (u32)*(refu32++);
    
    // last pos
    offset += csize;
    
    // each one 16 bytes
    csize = 4;  // reading dtype u8, scale_type u8, group_size u16, data_offset u32, scale_offset u32, reserved u32
    for (size_t i = 0; i < config->n_tensors; i++) {
        refu32 = (const volatile u32*)map_mem_u32(DDR_BASE, offset + (i * csize), csize);
        config->qdesc[i].dtype = (u8)((*(refu32)) & 0xFF);
        config->qdesc[i].scale_type = (u8)((*(refu32) >> 8) & 0xFF);
        config->qdesc[i].group_size = (u16)((*(refu32++) >> 16) & 0xFFF);
        config->qdesc[i].data_offset = (u32)*(refu32++);
        config->qdesc[i].scale_offset = (u32)*(refu32++);
        config->qdesc[i].reserved = (u32)*(refu32++);
    }

    // version 2 Tokenizer Config
    if (config->version == 2) {
        csize = 4;
        refu32 = (const volatile u32*)map_mem_u32(DDR_BASE + config->model_size, 0, csize);        
        config->token_cfg.magic = (u32)*(refu32++);
        config->token_cfg.version = (u32)*(refu32++);
        config->token_cfg.header_size = (u32)*(refu32++);
        config->token_cfg.part_size = (u32)*(refu32++);
        config->token_cfg.ttype = (u32)*(refu32++);
        config->token_cfg.vocab_size = (int32_t)*(refu32++);
        config->token_cfg.max_token_length = (u32)*(refu32++);        
        config->token_cfg.BOS = (int32_t)*(refu32++);
        config->token_cfg.EOS = (int32_t)*(refu32++);
        config->token_cfg.byte_base = (u32)*(refu32++);
        config->token_cfg.dummy_prefix = (int32_t)*(refu32++);
        config->token_cfg.score_off = (u32)*(refu32++);
        config->token_cfg.text_offset_off = (u32)*(refu32++);
        config->token_cfg.text = (u32)*(refu32++);
        config->token_cfg.sorted_txt_idx_off = (u32)*(refu32++);
        config->token_cfg.reserved = (u32)*(refu32++);
    }
    
    return config->header_size;
}

static inline int lookup(const char *txt, Tokenizer *t, LQFConfig *c) {
    int lo = 0, hi = c->token_cfg.vocab_size - 1;
    
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        
        u32 id = t->txt_idx_off[mid];
        int r = strcmp(txt, (const char *)(t->text + t->text_off[id]));
        
        if (r == 0) 
            return (int)id;
        if (r < 0) 
            hi = mid - 1;
        else
            lo = mid + 1;
    }
    return -1;
}

size_t encode(char *txt, Tokenizer *tokenizer, LQFConfig *config, int BOS, int EOS, int *tokens) {
    if (txt == NULL || txt[0] == '\0')
        return -1;

    size_t n_tokens = 0;
    
    if (BOS == 1)
        tokens[n_tokens++] = config->token_cfg.BOS;

    if (txt[0] != '\0')
        tokens[n_tokens++] = config->token_cfg.dummy_prefix;

    size_t str_len = 0;
    size_t buff_size = config->token_cfg.max_token_length *2  + 1 + 2;
    char buff[buff_size];
    //UTF-8 code points -> token, else byte fallback (byte + 3)
    for (char *c = txt; *c != '\0'; c++) {
        if ((*c & 0xC0) != 0x80)
            str_len = 0;
        
        buff[str_len++] = *c;
        buff[str_len] ='\0';

        if (( *(c + 1) & 0xC0) == 0x80 && str_len < 4)
            continue;
        
        int id = lookup(buff, tokenizer, config);
        if (id != -1) {
            tokens[n_tokens++] = id;
            //xil_printf("encode buff:%s, id:%d\n\r", buff, id);
        } else {
            for (size_t k = 0; k < str_len; k++)
                tokens[n_tokens++] = (unsigned char)buff[k] + config->token_cfg.byte_base;
        }
        str_len = 0;
    }

    // repeatedly merge the adjacent pair with the highest score
    while (1) {
        float32 best_score = -1e10;
        int best_id = -1, best_idx = -1;
                
        for (size_t i = 0; i < n_tokens - 1; i++) {
            char *c0 = (char*) (tokenizer->text + (tokenizer->text_off[tokens[i]]));
            char *c1 = (char*) (tokenizer->text + (tokenizer->text_off[tokens[i + 1]]));
            
            size_t l0 = strlen(c0), l1 = strlen(c1);
            //memset(buff, 0, buff_size);
            memcpy(buff, c0, l0);
            memcpy(buff + l0, c1, l1 + 1);
            /*
            xil_printf("score buff: %s, strlen:%d\n\r", buff, strlen(buff));
            xil_printf("score t:%s, id:%d, strlen:%d\n\r", c0, tokens[i], strlen(c0));
            xil_printf("score t:%s, id:%d, strlen:%d\n\r", c1, tokens[i + 1], strlen(c1));
            */
            int id = lookup(buff, tokenizer, config);
            if (id != -1 && tokenizer->score[id] > best_score) {
                best_score = tokenizer->score[id];
                best_id = id;
                best_idx = i;
                
                //xil_printf("best t:%s, id:%d\n\r", buff, id);
            }
        }
        
        if (best_idx == -1)
            break;

        tokens[best_idx] = best_id;
        // delete token at position best_idx + 1 and shift
        for (size_t p = best_idx + 1; p < (n_tokens - 1); p++) {
            tokens[p] = tokens[p + 1];
        }
        n_tokens--;
    }

    if (EOS == 1)
        tokens[n_tokens++] = config->token_cfg.EOS;

    return n_tokens;
}


#endif //SLM_MODEL_H