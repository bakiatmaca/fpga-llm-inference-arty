
#ifndef SLM_INTERACTIVE_H
#define SLM_INTERACTIVE_H

#include "xil_printf.h"
#include "xparameters.h"
#include "xuartlite.h"
#include <stddef.h>

static XUartLite uart;

static int uart_init(void) {
    return XUartLite_Initialize(&uart, XPAR_XUARTLITE_0_BASEADDR);
}

void uart_backspace() {
    XUartLite_SendByte(XPAR_XUARTLITE_0_BASEADDR, '\b');
    XUartLite_SendByte(XPAR_XUARTLITE_0_BASEADDR, ' ');
    XUartLite_SendByte(XPAR_XUARTLITE_0_BASEADDR, '\b');    
}

void uart_puts(const u8 *s, size_t sl) {
    size_t i = 0;
    while (i < sl) {
        if (s[i] == (u8)'\n')
            XUartLite_SendByte(XPAR_XUARTLITE_0_BASEADDR, '\r');
        
        XUartLite_SendByte(XPAR_XUARTLITE_0_BASEADDR, s[i++]);
    }
}

static int read_uart(u8 *buf, int buf_size, int echo) {
    int ret = uart_init();
    if (ret != 0) {
        xil_printf("uart_init error %d\n\r", ret);
        return -1;
    }

    //unsigned int n = XUartLite_Recv(&uart, buf, sizeof(buf));
    int i = 0;
    while (i < buf_size - 1) {
        u8 c = XUartLite_RecvByte(XPAR_XUARTLITE_0_BASEADDR);

        // enter return \n \r 
        if (c == 0x0D || c == 0x0A) 
            break;;
        
        // backspace del
        if (c == 0x08 || c == 0x7F) {
            if ( i > 0) {
                i--;
                uart_backspace();
            }
            continue;
        }
            
        buf[i] = c;
        
        if (echo)
            xil_printf("%c", buf[i]);

        buf[++i] = 0;
    }

    return i;
}

static int get_uart(u8 *buf, int buf_size) {
    return XUartLite_Recv(&uart, buf, buf_size);
}

static int key_press(const u8 key) {
    int buf_size = 8;
    u8 buf[buf_size];
    int len = get_uart(buf, buf_size);
    if (len > 0)
        for (int i = 0; i < len; i++) {
            if (buf[i] == key)
                return 1;
        }
    return 0;
}

static int concat(char *out, const size_t s_out, const char *a, const char *b, const char *c) {
    size_t la = strlen(a), lb = strlen(b), lc = strlen(c);
    
    if (la + lb + lc >= s_out)
        return -1;
    
    memcpy(out, a, la);
    memcpy(out + la, b, lb);
    memcpy(out + la + lb, c, lc);
    *(out + la + lb + lc) = '\0';

    return 0;
}

#endif // #ifndef SLM_INTERACTIVE_H