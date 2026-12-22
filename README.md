# LLM Inference with a Softcore on a Constrained FPGA

LLM inference runtime for the Digilent Arty A7-100T, an Artix-7 board with no hard CPU. The runtime runs on a MicroBlaze V softcore and offloads the heavy work to a single Vitis HLS accelerator IP (`matvec_i8`).

## Blog posts

- Part 1: stories15M, 53 token/s [English](https://medium.com/@bakituranatmaca/llm-inference-with-a-softcore-on-a-constrained-fpga-stories15m-53-tokens-86cf2b6c6423), [Türkçe](https://medium.com/@bakituranatmaca/fpga-softcore-llm-inference-stories15m-53-tokens-a30d7e83b45b)
- Part 2: SmolLM2-135M-Instruct Chat Mode [English](https://medium.com/@bakituranatmaca/llm-inference-with-a-softcore-on-a-constrained-fpga-smollm2-135m-instruct-chat-mode-043476de3b44), [Türkçe](https://medium.com/@bakituranatmaca/fpga-softcore-llm-inference-smollm2-135m-instruct-chat-mode-56d71527e5a5)


## Results

| Model | Weights | Speed (40 steps) | Notes |
|---|---|---|---|
| stories15M | int8 layers, int4 embedding/classifier | 18.9 ms/token (~53 token/s) | from 4.4 s/token on the pure softcore |
| SmolLM2-135M-Instruct | int8 | 193.9 ms/token (~5.2 token/s) | on-board tokenizer, multi-turn chat (ChatML) |

## Platform

- **Board:** Digilent Arty A7-100T (Artix-7 XC7A100T, 256 MB DDR3, 16-bit bus)
- **CPU:** MicroBlaze V (RV32IMF) softcore at 90.909 MHz
- **Accelerator:** `matvec_i8` (Vitis HLS), runs at the DDR3 controller clock (81.25 MHz) and reads weights directly from DDR3
- **IDE:** Vivado / Vitis 2025.2

**On the softcore:** RMSNorm, RoPE, residual, embedding lookup, tokenizer, chat loop, driver.
**In hardware:** all matrix-vector products, SwiGLU, attention + softmax, activation quantization, argmax.

## Repository layout

| Path | Contents |
|---|---|
| `components/hls/` | `matvec_i8` IP source and testbench |
| `components/rtl/` | Block Design *(Attention: re-create the HDL wrapper in the project)* |
| `runtime/` | C inference runtime variants for MicroBlaze V. The header section of the C variant file contains the Python reference (oracle) file name |
| `reference/` | Python reference runtime variants |
| `tools/` | model export (`export_lqf.py`) and Ethernet loader (`eth_load.py`), host side |
| `tools/bin/` | prebuilt model loader (`eth_model_loader.elf`) and ping tester (`ping.elf`) for MicroBlaze V |
| `bitstreams/` | prebuilt `matvec_i8` bitstreams |
| `models/` | model files |

## Quick start

All commands are run from the repository root.

1. Program the FPGA with the bitstream from `bitstreams/`.
   ```bash
   # on xsdb console
   connect
   fpga -f bitstreams/matvec_i8_v6.1.bit
   ```
2. Convert the model to LQF.
   ```bash
   python3 tools/export_lqf.py models/smollm2-135m-instruct/ models/smol_e8_l8_full_v2.lqf --seq-len 1536 \
       --type token_embedding=i8 --tokenizer models/smollm2-135m-instruct/tokenizer.json --unicode full

   python3 tools/export_lqf.py models/stories15M.bin models/stories15M_v2.lqf --tokenizer models/tokenizer.bin
   ```
3. Download `eth_model_loader.elf` to the MicroBlaze V.
   ```bash
   # on xsdb console (select the MicroBlaze V target with `targets` first)
   dow tools/bin/eth_model_loader.elf
   con
   ```
4. Load the model into DDR3 over Ethernet (replace `enp0s34a1` with your network interface).  
**Attention:** MAC address is included in the bitstream by default and IP address is set to 192.168.2.27 by default in eth_load.py file
   ```bash
   # Update host ARP table
   ip neigh replace 192.168.2.27 lladdr 00:0a:35:02:22:5e dev [HOST INTERFACE]

   python3 tools/eth_load.py --file models/smol_e8_l8_full_v2.lqf --iface enp0s34a1
   ```
5. Open the UART terminal at 9600 baud (the device name may differ on your system).
   ```bash
   minicom -b 9600 -D /dev/ttyUSB1
   ```
6. Run the inference runtime from the Vitis project `runtime/inference_rt`.
> **Attention:** before running, open `runtime_config.h` and uncomment the definition for the model you want to use. Do not reprogram the FPGA after loading the model, or the model has to be loaded again.

## Quantization

Weights are quantized symmetrically (no zero point) in groups of 32, with one float32 scale per group. Activations are quantized to int8 the same way before every matrix-vector product.

| Model | Layers | Embedding / classifier | KL vs FP32 |
|---|---|---|---|
| stories15M | int8 | int4 | ~0.018 |
| SmolLM2-135M-Instruct | int8 | int8 | ~0.004 |

Abs-max int4 did not work for SmolLM2 (KL ~0.07 for int4 embedding, ~0.23 for int4 layers), so everything is int8.

## Verification

- Python reference runtimes, checked against llama2.c (`run.c`) and Hugging Face transformers.
- Every hardware step checked bit-exact against the C reference on the PC.
- Board output compared with the Python reference (tokens and KL divergence of dumped logits).

To dump the logits, flush the data cache first so that DDR3 holds the latest values:
```c
// add this line before dumping the logits from DDR3
Xil_DCacheFlushRange((UINTPTR)rtstate.logits, config.vocab_size * sizeof(float32));
```
```bash
# on xsdb console (the count is in 32-bit words, i.e. vocab_size)
mrd -bin -file dumplogits.bin [LOGITS_ADDR] [VOCAB_SIZE]
```

### More details
- [Early On-Board Benchmarks (Arty A7-100T)](https://gist.github.com/bakiatmaca/b7fd26cf0e17ab4da891ee31ad53b11c)
- [Speed progression: stories15M (Arty A7-100T)](https://gist.github.com/bakiatmaca/07a996ffaadd471c52659c7d7749b92e)
- [Division of labor: softcore and hardware](https://gist.github.com/bakiatmaca/14b8b8bff2631d6944f1361b06c970de)

### SmolLM2-135M-Instruct Chat Mode Demo
![Demo: SmolLM2-135M-Instruct Chat Mode Demo on Artix-7 XC7A100T](assets/arty_smolLM2_135M_Instruct_chat_mode.gif)

## Limitations

- Greedy decoding only (no temperature / top-p).
- Context length: 256 tokens (stories15M), 1536 tokens (SmolLM2).
- Model is loaded over Ethernet after every power-up (no QSPI boot).
- UART at 9600 baud.
- The DDR3 bandwidth (~1.2 GB/s) is the main limit for larger models.

## AI contribution

The HLS accelerator code and test tools were written with the help of an AI assistant. The C runtime, Python reference (oracle), integration and board work are by the author.

## License

MIT. See [LICENSE](LICENSE).

## Acknowledgements

- [llama2.c](https://github.com/karpathy/llama2.c) by Andrej Karpathy (MIT), the stories15M model and its tokenizer
- [SmolLM2](https://huggingface.co/HuggingFaceTB/SmolLM2-135M-Instruct) by Hugging Face (Apache-2.0)
