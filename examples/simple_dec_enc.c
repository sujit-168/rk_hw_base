#include "rk_hw_base.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    printf("RK-HW-BASE: Simple Decoder/Encoder Example\n");

    /* 1. Init Decoder */
    RK_DecCtx dec = rk_decoder_create(RK_CODING_AVC);
    if (!dec) {
        printf("Failed to create decoder\n");
        return -1;
    }

    /* 2. Init Encoder */
    RK_EncConfig enc_cfg = {
        .width = 1920,
        .height = 1080,
        .fps_num = 30,
        .fps_den = 1,
        .bit_rate = 4000000,
        .gop_size = 30,
        .rc_mode = 0, /* VBR */
        .qp_init = 26
    };
    RK_EncCtx enc = rk_encoder_create(RK_CODING_AVC, &enc_cfg);
    if (!enc) {
        printf("Failed to create encoder\n");
        rk_decoder_destroy(dec);
        return -1;
    }

    printf("Hardware contexts initialized successfully.\n");

    /* ... In a real app, you would loop:
       1. dec_send_packet(pkt)
       2. dec_receive_frame(frame)
       3. enc_send_frame(frame)
       4. enc_receive_packet(pkt)
    */

    /* Cleanup */
    rk_encoder_destroy(enc);
    rk_decoder_destroy(dec);

    printf("Cleanup complete. Example finished.\n");
    return 0;
}
