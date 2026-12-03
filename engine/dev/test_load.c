#include "fw.h"
#include <sys/stat.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc(n); fread(d, 1, n, f); fclose(f);
    Game *g = fw_load(d, n);
    if (!g) { printf("load failed\n"); return 1; }
    fw_dump_summary(g);
    return 0;
}
