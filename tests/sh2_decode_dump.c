/* Prints the decoder's verdict for every 16-bit word, one line per word:
 * the word as four hex digits, the form name, then n, m, imm and disp in decimal.
 * The decoder source is included textually through an angle-bracket path so that a
 * generated mutant directory can shadow it at build time. Usage: sh2_decode_dump --out PATH */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sh2_decode.c>

static FILE *open_output(const char *path) {
    int descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    FILE *stream;
    if (descriptor < 0) return NULL;
    stream = fdopen(descriptor, "w");
    if (stream == NULL) close(descriptor);
    return stream;
}

#define DUMP_FORM_NAME(name) #name,

static const char *const dump_form_names[] = {
    VS_SH2_FORM_LIST(DUMP_FORM_NAME)
};

int main(int argc, char **argv) {
    FILE *out;
    uint32_t word;
    if (argc != 3 || strcmp(argv[1], "--out") != 0) {
        fprintf(stderr, "usage: sh2_decode_dump --out PATH\n");
        return 2;
    }
    out = open_output(argv[2]);
    if (out == NULL) {
        return 3;
    }
    for (word = 0; word < 0x10000u; word++) {
        vs_sh2_insn insn = vs_sh2_decode((uint16_t)word);
        if (fprintf(out, "%04x %s %u %u %d %d\n", (unsigned)word, dump_form_names[insn.form],
                    (unsigned)insn.n, (unsigned)insn.m, (int)insn.imm, (int)insn.disp) < 0) {
            fclose(out);
            return 4;
        }
    }
    return fclose(out) == 0 ? 0 : 5;
}
