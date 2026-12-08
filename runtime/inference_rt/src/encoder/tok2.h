/*
 * tok2.h - encode / decode with an LQF tokenizer section of type 2
 * (Hugging Face byte-level BPE, e.g. SmolLM2). Reference C code: no malloc,
 * no libc beyond memcpy / memcmp; the tables are used in place (the section
 * as it lies in memory, e.g. in DDR3 after the model).
 *
 * Same algorithm, step for step, as tok2_ref.py (see there):
 *   UTF-8 -> characters (invalid byte = one-byte 'other' character)
 *   -> Digits (each N character isolated) -> GPT-2 regex pieces
 *   -> bytes -> byte tokens (bytes without a token dropped) -> BPE merges.
 * Special tokens inside the text are NOT recognised; ChatML special tokens
 * are put in by id (tok2_chat_prompt).
 */
#ifndef TOK2_H
#define TOK2_H

#include <stdint.h>

typedef struct {
    uint32_t vocab_size, max_token_length, n_special, n_merges;
    int32_t  bos_id, eos_id;           /* SmolLM2: 1 <|im_start|>, 2 <|im_end|> */
    const uint32_t *str_off;           /* [vocab_size + 1] */
    const uint8_t  *strings;
    const int32_t  *byte_map;          /* [256], -1 = no token */
    const uint32_t *merges;            /* n_merges x 2 words: key, rank | result << 16 */
    const uint32_t *ucls;              /* n_ucls x 2 words: lo, hi | class << 24 */
    uint32_t n_ucls, max_cp;
} tok2_t;

/* section: start of the LQT1 section (file + model_size), 4-byte aligned;
   size: section size in bytes; vocab_size: the model's (LQF header).
   Checks the header and table layout. Returns 0, or a negative code:
   -1 magic/version/type, -2 sizes, -3 table offsets, -4 alignment. */
int tok2_init(tok2_t *t, const void *section, uint32_t size, int32_t vocab_size);

/* Appends the ids of text[0..len) to ids[n0..). Returns the new count, or -1
   if more than max_ids ids would be needed (ids[] then holds a partial
   result). At most len ids are produced (each byte gives at most one). */
int tok2_encode(const tok2_t *t, const uint8_t *text, int len,
                int32_t *ids, int n0, int max_ids);

/* Bytes of one token (special tokens: their text, e.g. "<|im_end|>").
   *len receives the length; the bytes are followed by a NUL. NULL if id is
   out of range. A token may contain byte 0x00: use *len, not strlen. */
const uint8_t *tok2_token(const tok2_t *t, int32_t id, uint32_t *len);

static inline int tok2_is_special(const tok2_t *t, int32_t id)
{
    return id >= 0 && (uint32_t)id < t->n_special;
}

/* ChatML prompt (tokenizer_config.json template) for one user message.
   flags (OR them; 0 and 1 behave as before):
     TOK2_CHAT_FIRST     <|im_start|>system\n<default system><|im_end|>\n first
     TOK2_CHAT_CLOSE_NL  "\n" first: closes the previous assistant reply when
                         the loop already fed the model's <|im_end|> to forward
     TOK2_CHAT_CLOSE_EOS <|im_end|> "\n" first: closes the previous assistant
                         reply when the loop stopped on <|im_end|> without
                         feeding it to forward
   (use one CLOSE flag on every turn after the first, none on the first turn)
   then  <|im_start|>user\n<text><|im_end|>\n<|im_start|>assistant\n
   scratch: buffer of at least len + 8 bytes (holds "user\n" + text, encoded
   as one string, as Hugging Face does). Returns the new count or -1
   (also -1 for both CLOSE flags at once). */
#define TOK2_CHAT_FIRST     1
#define TOK2_CHAT_CLOSE_NL  2
#define TOK2_CHAT_CLOSE_EOS 4
int tok2_chat_prompt(const tok2_t *t, const uint8_t *text, int len, int flags,
                     uint8_t *scratch, int scratch_size,
                     int32_t *ids, int n0, int max_ids);

int tok2_chat_system(const tok2_t *t, int32_t *ids, int n0, int max_ids);

//#define TOK2_DEFAULT_SYSTEM "You are a helpful AI assistant named SmolLM, trained by Hugging Face"
#define TOK2_DEFAULT_SYSTEM "You are a helpful AI assistant named SmolLM, trained by Hugging Face"

#endif // TOK2_H
