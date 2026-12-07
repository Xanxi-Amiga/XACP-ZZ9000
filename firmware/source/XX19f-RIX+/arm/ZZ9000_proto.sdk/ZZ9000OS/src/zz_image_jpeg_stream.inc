/*
 * zz_image_jpeg_stream.inc - cooperative JPEG decoder/output adapter for stb_image
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Included by zz_image.c after STB_IMAGE_IMPLEMENTATION.  The stock stb_image
 * JPEG decoder normally consumes an entire image inside one call to
 * stbi__decode_jpeg_image().  That is unacceptable on ZZ9000 Core0 because the
 * same firmware loop must continue servicing Zorro/RTG/audio/network traffic.
 *
 * This adapter keeps stb_image's entropy, IDCT and colour-conversion code, but
 * turns JPEG entropy decode (and progressive final IDCT) into a resumable state
 * machine.  zzimage_jpeg_stream_step() performs a bounded number of MCUs/blocks
 * and then returns to the firmware main loop.
 */

#ifndef ZZ_IMAGE_JPEG_STREAM_INC
#define ZZ_IMAGE_JPEG_STREAM_INC

#define ZZJPEG_PHASE_NONE      0u
#define ZZJPEG_PHASE_MARKER    1u
#define ZZJPEG_PHASE_ENTROPY   2u
#define ZZJPEG_PHASE_FINISH    3u
#define ZZJPEG_PHASE_READY     4u
#define ZZJPEG_PHASE_ERROR     5u

#define ZZJPEG_STEP_MORE        0
#define ZZJPEG_STEP_READY       1
#define ZZJPEG_STEP_ERROR      -1

typedef struct ZZImageJPEGStream {
    stbi__context ctx;
    stbi__jpeg *jpeg;
    stbi__resample res_comp[4];
    stbi_uc *row_rgba;
    uint32_t source_width;
    uint32_t source_height;
    uint32_t output_width;
    uint32_t output_height;
    uint32_t source_y;
    uint32_t output_y;
    int decode_n;
    int is_rgb;
    uint8_t progressive;
    uint8_t ready;

    /* Cooperative entropy/final-IDCT state. */
    uint8_t phase;
    int marker;
    uint32_t ent_i;
    uint32_t ent_j;
    uint32_t finish_comp;
    uint32_t finish_i;
    uint32_t finish_j;
    uint32_t work_calls;
    uint32_t work_units;
} ZZImageJPEGStream;

static void zzimage_jpeg_stream_zero(ZZImageJPEGStream *s)
{
    if (s) memset(s, 0, sizeof(*s));
}

static void zzimage_jpeg_stream_release(ZZImageJPEGStream *s)
{
    if (!s) return;
    if (s->row_rgba) {
        zzimage_free(s->row_rgba);
        s->row_rgba = NULL;
    }
    if (s->jpeg) {
        stbi__cleanup_jpeg(s->jpeg);
        zzimage_free(s->jpeg);
        s->jpeg = NULL;
    }
    zzimage_jpeg_stream_zero(s);
}

static int zzimage_jpeg_finalize_output(ZZImageJPEGStream *s)
{
    stbi__jpeg *z;
    int k;

    if (!s || !s->jpeg) return 0;
    z = s->jpeg;

    s->source_width = z->s->img_x;
    s->source_height = z->s->img_y;
    s->progressive = z->progressive ? 1u : 0u;
    s->is_rgb = z->s->img_n == 3 &&
                (z->rgb == 3 || (z->app14_color_transform == 0 && !z->jfif));
    s->decode_n = z->s->img_n;
    if (s->decode_n <= 0 || s->decode_n > 4) return 0;

    /* Progressive coefficient storage is no longer needed after the final
     * dequantize+IDCT pass. */
    for (k = 0; k < z->s->img_n; ++k) {
        if (z->img_comp[k].raw_coeff) {
            zzimage_free(z->img_comp[k].raw_coeff);
            z->img_comp[k].raw_coeff = NULL;
            z->img_comp[k].coeff = NULL;
        }
    }

    for (k = 0; k < s->decode_n; ++k) {
        stbi__resample *r = &s->res_comp[k];
        z->img_comp[k].linebuf =
            (stbi_uc *)zzimage_malloc((size_t)z->s->img_x + 3u);
        if (!z->img_comp[k].linebuf) return 0;

        r->hs      = z->img_h_max / z->img_comp[k].h;
        r->vs      = z->img_v_max / z->img_comp[k].v;
        r->ystep   = r->vs >> 1;
        r->w_lores = (z->s->img_x + r->hs - 1) / r->hs;
        r->ypos    = 0;
        r->line0   = r->line1 = z->img_comp[k].data;

        if      (r->hs == 1 && r->vs == 1) r->resample = resample_row_1;
        else if (r->hs == 1 && r->vs == 2) r->resample = stbi__resample_row_v_2;
        else if (r->hs == 2 && r->vs == 1) r->resample = stbi__resample_row_h_2;
        else if (r->hs == 2 && r->vs == 2) r->resample = z->resample_row_hv_2_kernel;
        else                               r->resample = stbi__resample_row_generic;
    }

    if (z->s->img_x > (int)(UINT32_MAX / 4u)) return 0;
    s->row_rgba = (stbi_uc *)zzimage_malloc((size_t)z->s->img_x * 4u);
    if (!s->row_rgba) return 0;

    s->source_y = 0u;
    s->output_y = 0u;
    s->ready = 1u;
    s->phase = ZZJPEG_PHASE_READY;
    return 1;
}

static int zzimage_jpeg_entropy_done(ZZImageJPEGStream *s)
{
    stbi__jpeg *z = s->jpeg;
    if (!z) return 0;

    if (z->marker == STBI__MARKER_none)
        z->marker = stbi__skip_jpeg_junk_at_end(z);
    s->marker = stbi__get_marker(z);
    if (STBI__RESTART(s->marker))
        s->marker = stbi__get_marker(z);
    s->phase = ZZJPEG_PHASE_MARKER;
    s->ent_i = s->ent_j = 0u;
    return 1;
}

static int zzimage_jpeg_restart_after_unit(ZZImageJPEGStream *s)
{
    stbi__jpeg *z = s->jpeg;
    if (--z->todo > 0) return 1;
    if (z->code_bits < 24) stbi__grow_buffer_unsafe(z);
    if (!STBI__RESTART(z->marker)) {
        /* Same tolerant behaviour as stb_image: a non-restart marker ends
         * the current entropy segment rather than turning a partial image
         * into a hard failure. */
        return zzimage_jpeg_entropy_done(s) ? 2 : 0;
    }
    stbi__jpeg_reset(z);
    return 1;
}

/* Decode exactly one logical entropy work unit: one non-interleaved block or
 * one interleaved MCU.  Returns 1=unit complete, 2=scan complete, 0=error. */
static int zzimage_jpeg_entropy_one(ZZImageJPEGStream *s)
{
    stbi__jpeg *z = s->jpeg;
    int rr;

    if (!z) return 0;

    if (!z->progressive) {
        if (z->scan_n == 1) {
            int n = z->order[0];
            int w = (z->img_comp[n].x + 7) >> 3;
            int h = (z->img_comp[n].y + 7) >> 3;
            int ha;
            STBI_SIMD_ALIGN(short, data[64]);

            if (s->ent_j >= (uint32_t)h)
                return zzimage_jpeg_entropy_done(s) ? 2 : 0;
            ha = z->img_comp[n].ha;
            if (!stbi__jpeg_decode_block(z, data,
                    z->huff_dc + z->img_comp[n].hd,
                    z->huff_ac + ha, z->fast_ac[ha], n,
                    z->dequant[z->img_comp[n].tq])) return 0;
            z->idct_block_kernel(z->img_comp[n].data +
                    z->img_comp[n].w2 * (int)s->ent_j * 8 +
                    (int)s->ent_i * 8,
                    z->img_comp[n].w2, data);

            s->ent_i++;
            if (s->ent_i >= (uint32_t)w) {
                s->ent_i = 0u;
                s->ent_j++;
            }
            rr = zzimage_jpeg_restart_after_unit(s);
            if (!rr) return 0;
            if (rr == 2) return 2;
            if (s->ent_j >= (uint32_t)h)
                return zzimage_jpeg_entropy_done(s) ? 2 : 0;
            return 1;
        } else {
            int k, x, y;
            int i = (int)s->ent_i;
            int j = (int)s->ent_j;
            STBI_SIMD_ALIGN(short, data[64]);

            if (j >= z->img_mcu_y)
                return zzimage_jpeg_entropy_done(s) ? 2 : 0;
            for (k = 0; k < z->scan_n; ++k) {
                int n = z->order[k];
                for (y = 0; y < z->img_comp[n].v; ++y) {
                    for (x = 0; x < z->img_comp[n].h; ++x) {
                        int x2 = (i * z->img_comp[n].h + x) * 8;
                        int y2 = (j * z->img_comp[n].v + y) * 8;
                        int ha = z->img_comp[n].ha;
                        if (!stbi__jpeg_decode_block(z, data,
                                z->huff_dc + z->img_comp[n].hd,
                                z->huff_ac + ha, z->fast_ac[ha], n,
                                z->dequant[z->img_comp[n].tq])) return 0;
                        z->idct_block_kernel(z->img_comp[n].data +
                                z->img_comp[n].w2 * y2 + x2,
                                z->img_comp[n].w2, data);
                    }
                }
            }
            s->ent_i++;
            if (s->ent_i >= (uint32_t)z->img_mcu_x) {
                s->ent_i = 0u;
                s->ent_j++;
            }
            rr = zzimage_jpeg_restart_after_unit(s);
            if (!rr) return 0;
            if (rr == 2) return 2;
            if (s->ent_j >= (uint32_t)z->img_mcu_y)
                return zzimage_jpeg_entropy_done(s) ? 2 : 0;
            return 1;
        }
    }

    /* Progressive JPEG. */
    if (z->scan_n == 1) {
        int n = z->order[0];
        int w = (z->img_comp[n].x + 7) >> 3;
        int h = (z->img_comp[n].y + 7) >> 3;
        short *data;

        if (s->ent_j >= (uint32_t)h)
            return zzimage_jpeg_entropy_done(s) ? 2 : 0;
        data = z->img_comp[n].coeff + 64 *
               ((int)s->ent_i + (int)s->ent_j * z->img_comp[n].coeff_w);
        if (z->spec_start == 0) {
            if (!stbi__jpeg_decode_block_prog_dc(z, data,
                    &z->huff_dc[z->img_comp[n].hd], n)) return 0;
        } else {
            int ha = z->img_comp[n].ha;
            if (!stbi__jpeg_decode_block_prog_ac(z, data,
                    &z->huff_ac[ha], z->fast_ac[ha])) return 0;
        }
        s->ent_i++;
        if (s->ent_i >= (uint32_t)w) {
            s->ent_i = 0u;
            s->ent_j++;
        }
        rr = zzimage_jpeg_restart_after_unit(s);
        if (!rr) return 0;
        if (rr == 2) return 2;
        if (s->ent_j >= (uint32_t)h)
            return zzimage_jpeg_entropy_done(s) ? 2 : 0;
        return 1;
    } else {
        int i = (int)s->ent_i;
        int j = (int)s->ent_j;
        int k, x, y;

        if (j >= z->img_mcu_y)
            return zzimage_jpeg_entropy_done(s) ? 2 : 0;
        for (k = 0; k < z->scan_n; ++k) {
            int n = z->order[k];
            for (y = 0; y < z->img_comp[n].v; ++y) {
                for (x = 0; x < z->img_comp[n].h; ++x) {
                    int x2 = i * z->img_comp[n].h + x;
                    int y2 = j * z->img_comp[n].v + y;
                    short *data = z->img_comp[n].coeff +
                        64 * (x2 + y2 * z->img_comp[n].coeff_w);
                    if (!stbi__jpeg_decode_block_prog_dc(z, data,
                            &z->huff_dc[z->img_comp[n].hd], n)) return 0;
                }
            }
        }
        s->ent_i++;
        if (s->ent_i >= (uint32_t)z->img_mcu_x) {
            s->ent_i = 0u;
            s->ent_j++;
        }
        rr = zzimage_jpeg_restart_after_unit(s);
        if (!rr) return 0;
        if (rr == 2) return 2;
        if (s->ent_j >= (uint32_t)z->img_mcu_y)
            return zzimage_jpeg_entropy_done(s) ? 2 : 0;
        return 1;
    }
}

static int zzimage_jpeg_finish_one(ZZImageJPEGStream *s)
{
    stbi__jpeg *z = s->jpeg;
    int n;
    int w, h;
    short *data;

    if (!z) return 0;
    while (s->finish_comp < (uint32_t)z->s->img_n) {
        n = (int)s->finish_comp;
        w = (z->img_comp[n].x + 7) >> 3;
        h = (z->img_comp[n].y + 7) >> 3;
        if (s->finish_j >= (uint32_t)h) {
            s->finish_comp++;
            s->finish_i = s->finish_j = 0u;
            continue;
        }
        data = z->img_comp[n].coeff + 64 *
               ((int)s->finish_i + (int)s->finish_j * z->img_comp[n].coeff_w);
        stbi__jpeg_dequantize(data, z->dequant[z->img_comp[n].tq]);
        z->idct_block_kernel(z->img_comp[n].data +
                z->img_comp[n].w2 * (int)s->finish_j * 8 +
                (int)s->finish_i * 8,
                z->img_comp[n].w2, data);
        s->finish_i++;
        if (s->finish_i >= (uint32_t)w) {
            s->finish_i = 0u;
            s->finish_j++;
        }
        return 1;
    }
    return 2;
}

static int zzimage_jpeg_stream_start(ZZImageJPEGStream *s,
                                     const uint8_t *data, uint32_t bytes,
                                     uint32_t output_width,
                                     uint32_t output_height,
                                     uint32_t *source_comp)
{
    stbi__jpeg *z;
    int k;

    if (!s || !data || bytes == 0u || bytes > 0x7fffffffu ||
        output_width == 0u || output_height == 0u)
        return 0;

    zzimage_jpeg_stream_zero(s);
    z = (stbi__jpeg *)zzimage_malloc(sizeof(*z));
    if (!z) return 0;
    memset(z, 0, sizeof(*z));
    s->jpeg = z;

    stbi__start_mem(&s->ctx, data, (int)bytes);
    z->s = &s->ctx;
    stbi__setup_jpeg(z);
    for (k = 0; k < 4; ++k) {
        z->img_comp[k].raw_data = NULL;
        z->img_comp[k].raw_coeff = NULL;
    }
    z->restart_interval = 0;

    /* Header parse allocates the component/coefficient planes but performs no
     * full-image entropy walk. */
    if (!stbi__decode_jpeg_header(z, STBI__SCAN_load)) {
        zzimage_jpeg_stream_release(s);
        return 0;
    }

    s->source_width = z->s->img_x;
    s->source_height = z->s->img_y;
    s->output_width = output_width;
    s->output_height = output_height;
    s->progressive = z->progressive ? 1u : 0u;
    s->decode_n = z->s->img_n;
    if (source_comp)
        *source_comp = z->s->img_n >= 3 ? 3u : 1u;

    s->marker = stbi__get_marker(z);
    s->phase = ZZJPEG_PHASE_MARKER;
    return 1;
}

/* Perform at most max_units expensive entropy/IDCT units.  Marker parsing is
 * cheap and may advance without consuming a unit. */
static int zzimage_jpeg_stream_step(ZZImageJPEGStream *s, uint32_t max_units)
{
    uint32_t used = 0u;

    if (!s || !s->jpeg || max_units == 0u) return ZZJPEG_STEP_ERROR;
    if (s->phase == ZZJPEG_PHASE_READY) return ZZJPEG_STEP_READY;
    if (s->phase == ZZJPEG_PHASE_ERROR || s->phase == ZZJPEG_PHASE_NONE)
        return ZZJPEG_STEP_ERROR;

    s->work_calls++;
    while (used < max_units) {
        stbi__jpeg *z = s->jpeg;

        if (s->phase == ZZJPEG_PHASE_MARKER) {
            if (stbi__EOI(s->marker)) {
                if (z->progressive) {
                    s->phase = ZZJPEG_PHASE_FINISH;
                    s->finish_comp = s->finish_i = s->finish_j = 0u;
                    continue;
                }
                if (!zzimage_jpeg_finalize_output(s)) goto fail;
                return ZZJPEG_STEP_READY;
            }
            if (stbi__SOS(s->marker)) {
                if (!stbi__process_scan_header(z)) goto fail;
                stbi__jpeg_reset(z);
                s->ent_i = s->ent_j = 0u;
                s->phase = ZZJPEG_PHASE_ENTROPY;
                continue;
            }
            if (stbi__DNL(s->marker)) {
                int Ld = stbi__get16be(z->s);
                stbi__uint32 NL = stbi__get16be(z->s);
                if (Ld != 4 || NL != z->s->img_y) goto fail;
                s->marker = stbi__get_marker(z);
                continue;
            }
            if (!stbi__process_marker(z, s->marker)) goto fail;
            s->marker = stbi__get_marker(z);
            continue;
        }

        if (s->phase == ZZJPEG_PHASE_ENTROPY) {
            int r = zzimage_jpeg_entropy_one(s);
            if (!r) goto fail;
            used++;
            s->work_units++;
            continue;
        }

        if (s->phase == ZZJPEG_PHASE_FINISH) {
            int r = zzimage_jpeg_finish_one(s);
            if (!r) goto fail;
            if (r == 2) {
                if (!zzimage_jpeg_finalize_output(s)) goto fail;
                return ZZJPEG_STEP_READY;
            }
            used++;
            s->work_units++;
            continue;
        }

        if (s->phase == ZZJPEG_PHASE_READY)
            return ZZJPEG_STEP_READY;
        goto fail;
    }
    return ZZJPEG_STEP_MORE;

fail:
    s->phase = ZZJPEG_PHASE_ERROR;
    return ZZJPEG_STEP_ERROR;
}

/* Render the next full-resolution RGBA source row, preserving stb_image's
 * normal color conversion and upsampling behavior exactly. */
static int zzimage_jpeg_render_source_row(ZZImageJPEGStream *s)
{
    stbi__jpeg *z;
    stbi_uc *coutput[4] = { NULL, NULL, NULL, NULL };
    stbi_uc *out;
    stbi_uc *y;
    uint32_t i;
    int k;

    if (!s || !s->ready || !s->jpeg || !s->row_rgba ||
        s->source_y >= s->source_height)
        return 0;

    z = s->jpeg;
    out = s->row_rgba;

    for (k = 0; k < s->decode_n; ++k) {
        stbi__resample *r = &s->res_comp[k];
        int y_bot = r->ystep >= (r->vs >> 1);
        coutput[k] = r->resample(z->img_comp[k].linebuf,
                                 y_bot ? r->line1 : r->line0,
                                 y_bot ? r->line0 : r->line1,
                                 r->w_lores, r->hs);
        if (++r->ystep >= r->vs) {
            r->ystep = 0;
            r->line0 = r->line1;
            if (++r->ypos < z->img_comp[k].y)
                r->line1 += z->img_comp[k].w2;
        }
    }

    y = coutput[0];
    if (z->s->img_n == 3) {
        if (s->is_rgb) {
            for (i = 0u; i < s->source_width; ++i) {
                out[0] = y[i]; out[1] = coutput[1][i];
                out[2] = coutput[2][i]; out[3] = 255u;
                out += 4;
            }
        } else {
            z->YCbCr_to_RGB_kernel(out, y, coutput[1], coutput[2],
                                    (int)s->source_width, 4);
        }
    } else if (z->s->img_n == 4) {
        if (z->app14_color_transform == 0) {
            for (i = 0u; i < s->source_width; ++i) {
                stbi_uc m = coutput[3][i];
                out[0] = stbi__blinn_8x8(coutput[0][i], m);
                out[1] = stbi__blinn_8x8(coutput[1][i], m);
                out[2] = stbi__blinn_8x8(coutput[2][i], m);
                out[3] = 255u;
                out += 4;
            }
        } else if (z->app14_color_transform == 2) {
            z->YCbCr_to_RGB_kernel(out, y, coutput[1], coutput[2],
                                    (int)s->source_width, 4);
            out = s->row_rgba;
            for (i = 0u; i < s->source_width; ++i) {
                stbi_uc m = coutput[3][i];
                out[0] = stbi__blinn_8x8((stbi_uc)(255u - out[0]), m);
                out[1] = stbi__blinn_8x8((stbi_uc)(255u - out[1]), m);
                out[2] = stbi__blinn_8x8((stbi_uc)(255u - out[2]), m);
                out += 4;
            }
        } else {
            z->YCbCr_to_RGB_kernel(out, y, coutput[1], coutput[2],
                                    (int)s->source_width, 4);
        }
    } else {
        for (i = 0u; i < s->source_width; ++i) {
            out[0] = out[1] = out[2] = y[i]; out[3] = 255u; out += 4;
        }
    }

    s->source_y++;
    return 1;
}

static void zzimage_jpeg_write_scaled_row(uint8_t *dst,
                                          const uint8_t *src_rgba,
                                          uint32_t source_width,
                                          uint32_t output_width,
                                          uint32_t out_fmt)
{
    uint32_t x;
    for (x = 0u; x < output_width; ++x) {
        uint32_t sx = (uint32_t)(((uint64_t)x * source_width) / output_width);
        const uint8_t *sp = src_rgba + sx * 4u;
        if (out_fmt == ZZIMAGE_OUT_BGRA8) {
            dst[0] = sp[2]; dst[1] = sp[1]; dst[2] = sp[0]; dst[3] = sp[3];
        } else {
            dst[0] = sp[0]; dst[1] = sp[1]; dst[2] = sp[2]; dst[3] = sp[3];
        }
        dst += 4;
    }
}

static uint32_t zzimage_jpeg_emit_rows(ZZImageJPEGStream *s,
                                       uint8_t *dst, uint32_t dst_pitch,
                                       uint32_t max_rows, uint32_t out_fmt)
{
    uint32_t done = 0u;

    if (!s || !s->ready || !dst || max_rows == 0u ||
        (out_fmt != ZZIMAGE_OUT_RGBA8 && out_fmt != ZZIMAGE_OUT_BGRA8))
        return 0u;

    while (done < max_rows && s->output_y < s->output_height) {
        uint32_t target_sy = (uint32_t)(((uint64_t)s->output_y *
                                         s->source_height) /
                                        s->output_height);
        while (s->source_y <= target_sy) {
            if (!zzimage_jpeg_render_source_row(s)) return done;
        }
        zzimage_jpeg_write_scaled_row(dst + done * dst_pitch,
                                      s->row_rgba, s->source_width,
                                      s->output_width, out_fmt);
        s->output_y++;
        done++;
    }
    return done;
}

#endif /* ZZ_IMAGE_JPEG_STREAM_INC */
